#!/usr/bin/env python3
"""Independent verifier for Dub Pocket 1800 s + bounded-tail WAV recordings.

Usage: python verify_set.py RECORDING.wav EXPECTED_SHA256

The expected digest is the SHA-256 of the raw PCM bytes for the first
1800 seconds (headerless, little-endian, 32728 Hz, 16-bit stereo).
"""

import array
import hashlib
import hmac
import math
import os
import struct
import sys

SAMPLE_RATE = 32728
CHANNELS = 2
BITS_PER_SAMPLE = 16
BLOCK_ALIGN = CHANNELS * (BITS_PER_SAMPLE // 8)  # 4 bytes per frame
BYTE_RATE = SAMPLE_RATE * BLOCK_ALIGN            # 130912 bytes/second

BODY_SECONDS = 1800
TAIL_MIN_SECONDS = 2
TAIL_MAX_SECONDS = 12

BODY_BYTES = BODY_SECONDS * BYTE_RATE
MIN_TOTAL_FRAMES = (BODY_SECONDS + TAIL_MIN_SECONDS) * SAMPLE_RATE
MAX_TOTAL_FRAMES = (BODY_SECONDS + TAIL_MAX_SECONDS) * SAMPLE_RATE
READ_SIZE = 4 * 1024 * 1024  # multiple of BLOCK_ALIGN


class WavError(Exception):
    pass


def normalize_digest(value):
    digest = value.strip().lower()
    if digest.startswith("sha256:"):
        digest = digest[len("sha256:"):]
    if len(digest) != 64 or any(ch not in "0123456789abcdef" for ch in digest):
        raise ValueError("expected SHA-256 must be 64 hexadecimal characters")
    return digest


def parse_wav(fd):
    fd.seek(0, os.SEEK_END)
    file_size = fd.tell()
    if file_size < 12:
        raise WavError(f"file too short for RIFF/WAVE header ({file_size} bytes)")

    fd.seek(0)
    header = fd.read(12)
    if header[:4] != b"RIFF":
        raise WavError(f"missing RIFF signature (found {header[:4]!r})")
    if header[8:12] != b"WAVE":
        raise WavError(f"missing WAVE signature (found {header[8:12]!r})")

    riff_size = struct.unpack_from("<I", header, 4)[0]
    declared_file_size = riff_size + 8
    if declared_file_size != file_size:
        raise WavError(
            "RIFF length mismatch: header declares "
            f"{declared_file_size} bytes, file has {file_size} bytes"
        )

    fmt = None
    data = None
    pos = 12
    while pos < file_size:
        if pos + 8 > file_size:
            raise WavError(f"truncated chunk header at offset {pos}")
        fd.seek(pos)
        chunk_header = fd.read(8)
        chunk_id = chunk_header[:4]
        chunk_size = struct.unpack_from("<I", chunk_header, 4)[0]
        body_start = pos + 8
        body_end = body_start + chunk_size
        if body_end > file_size:
            raise WavError(
                f"chunk {chunk_id!r} at offset {pos} runs past end of file"
            )

        if chunk_id == b"fmt ":
            if fmt is not None:
                raise WavError("duplicate fmt chunk")
            if chunk_size < 16:
                raise WavError(f"fmt chunk too short ({chunk_size} bytes)")
            fd.seek(body_start)
            fmt_bytes = fd.read(16)
            (audio_format, channels, sample_rate, byte_rate,
             block_align, bits) = struct.unpack("<HHIIHH", fmt_bytes)
            fmt = {
                "audio_format": audio_format,
                "channels": channels,
                "sample_rate": sample_rate,
                "byte_rate": byte_rate,
                "block_align": block_align,
                "bits": bits,
            }
        elif chunk_id == b"data":
            if data is not None:
                raise WavError("duplicate data chunk")
            data = (body_start, chunk_size)

        # RIFF chunks are word-aligned; an odd-sized chunk has one pad byte.
        next_pos = body_end + (chunk_size & 1)
        if next_pos > file_size:
            raise WavError(f"missing RIFF pad byte after chunk at offset {pos}")
        pos = next_pos

    if fmt is None:
        raise WavError("missing fmt chunk")
    if data is None:
        raise WavError("missing data chunk")

    format_errors = []
    if fmt["audio_format"] != 1:
        format_errors.append(
            f"audio format is {fmt['audio_format']}, expected PCM (1)"
        )
    if fmt["channels"] != CHANNELS:
        format_errors.append(
            f"channel count is {fmt['channels']}, expected {CHANNELS}"
        )
    if fmt["sample_rate"] != SAMPLE_RATE:
        format_errors.append(
            f"sample rate is {fmt['sample_rate']}, expected {SAMPLE_RATE}"
        )
    if fmt["bits"] != BITS_PER_SAMPLE:
        format_errors.append(
            f"bit depth is {fmt['bits']}, expected {BITS_PER_SAMPLE}"
        )
    if fmt["block_align"] != BLOCK_ALIGN:
        format_errors.append(
            f"block align is {fmt['block_align']}, expected {BLOCK_ALIGN}"
        )
    if fmt["byte_rate"] != BYTE_RATE:
        format_errors.append(
            f"byte rate is {fmt['byte_rate']}, expected {BYTE_RATE}"
        )
    if format_errors:
        raise WavError("; ".join(format_errors))

    data_start, data_size = data
    if data_size % BLOCK_ALIGN != 0:
        raise WavError(
            f"data chunk size {data_size} is not a multiple of {BLOCK_ALIGN} bytes"
        )
    total_frames = data_size // BLOCK_ALIGN
    if total_frames < MIN_TOTAL_FRAMES or total_frames > MAX_TOTAL_FRAMES:
        duration = total_frames / SAMPLE_RATE
        raise WavError(
            f"duration {duration:.6f} s is outside allowed "
            f"{BODY_SECONDS + TAIL_MIN_SECONDS}.."
            f"{BODY_SECONDS + TAIL_MAX_SECONDS} s"
        )

    return {
        "file_size": file_size,
        "riff_size": riff_size,
        "data_start": data_start,
        "data_size": data_size,
        "total_frames": total_frames,
        "format": fmt,
    }


def analyze_body(fd, data_start, data_size):
    hasher = hashlib.sha256()
    bytes_left = data_size
    hash_bytes_left = BODY_BYTES

    peak = 0
    full_scale_samples = 0
    longest_silence = 0
    current_silence = 0

    fd.seek(data_start)
    while bytes_left:
        want = min(READ_SIZE, bytes_left)
        raw = fd.read(want)
        if len(raw) != want:
            raise WavError(
                f"short read in data chunk: wanted {want} bytes, got {len(raw)}"
            )
        bytes_left -= want

        if hash_bytes_left:
            take = min(hash_bytes_left, want)
            hasher.update(memoryview(raw)[:take])
            hash_bytes_left -= take

        samples = array.array("h")
        samples.frombytes(raw)
        if sys.byteorder != "little":
            samples.byteswap()

        chunk_max = max(samples)
        chunk_min = min(samples)
        chunk_peak = chunk_max if chunk_max >= -chunk_min else -chunk_min
        if chunk_peak > peak:
            peak = chunk_peak
        full_scale_samples += samples.count(32767) + samples.count(-32768)

        # A frame of digital silence has both 16-bit samples equal to zero.
        if sys.byteorder == "little":
            frame_words = memoryview(raw).cast("I")
        else:
            frame_words = array.array("I")
            frame_words.frombytes(raw)
            frame_words.byteswap()
        for word in frame_words:
            if word == 0:
                current_silence += 1
                if current_silence > longest_silence:
                    longest_silence = current_silence
            else:
                current_silence = 0

    if hash_bytes_left:
        raise WavError(
            f"data chunk ended before {BODY_SECONDS} seconds of body audio"
        )

    return {
        "actual_sha256": hasher.hexdigest(),
        "peak": peak,
        "full_scale_samples": full_scale_samples,
        "longest_silence_frames": longest_silence,
    }


def main(argv):
    if len(argv) != 3:
        print(
            f"usage: {os.path.basename(argv[0])} RECORDING.wav EXPECTED_SHA256",
            file=sys.stderr,
        )
        return 2

    wav_path = argv[1]
    try:
        expected_sha256 = normalize_digest(argv[2])
    except ValueError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2

    try:
        with open(wav_path, "rb") as fd:
            info = parse_wav(fd)
            metrics = analyze_body(fd, info["data_start"], info["data_size"])
    except (OSError, WavError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        print("RESULT=FAIL")
        return 1

    total_frames = info["total_frames"]
    duration = total_frames / SAMPLE_RATE
    peak = metrics["peak"]
    peak_dbfs = (
        f"{20.0 * math.log10(peak / 32768.0):.6f}"
        if peak > 0
        else "-inf"
    )
    total_samples = total_frames * CHANNELS
    full_scale_percent = (
        100.0 * metrics["full_scale_samples"] / total_samples
        if total_samples
        else 0.0
    )
    silence_frames = metrics["longest_silence_frames"]
    hash_ok = hmac.compare_digest(
        metrics["actual_sha256"], expected_sha256
    )

    print(f"wav={wav_path}")
    print(f"riff_length=PASS ({info['file_size']} bytes, RIFF size {info['riff_size']})")
    print(f"wav_format=PASS ({SAMPLE_RATE} Hz, {BITS_PER_SAMPLE}-bit, stereo PCM)")
    print(f"body_bytes={info['data_size']}")
    print(f"body_frames={total_frames}")
    print(f"body_tail_seconds={duration - BODY_SECONDS:.6f}")
    print(f"duration_seconds={duration:.6f}")
    print(f"expected_sha256={expected_sha256}")
    print(f"actual_sha256_first_1800s={metrics['actual_sha256']}")
    print(f"first_1800s_sha256={'PASS' if hash_ok else 'FAIL'}")
    print(f"peak_abs={peak}")
    print(f"peak_dbfs={peak_dbfs}")
    print(f"full_scale_samples={metrics['full_scale_samples']}")
    print(f"full_scale_percent={full_scale_percent:.6f}")
    print(f"longest_silence_frames={silence_frames}")
    print(f"longest_silence_samples={silence_frames * CHANNELS}")
    print(f"longest_silence_seconds={silence_frames / SAMPLE_RATE:.6f}")
    print(f"RESULT={'PASS' if hash_ok else 'FAIL'}")
    return 0 if hash_ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
