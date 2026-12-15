#!/usr/bin/env python3
"""Portable offline MIDI stress validator (stdlib only).

Parses a single .mid file (SMF type 0, PPQN 480, one track) and verifies:
  * bounds / framing, VLQ encoding, track length,
  * tempo meta (any valid tempo, required), 4/4 time signature,
    channel-9 (GM drums) usage reported but not required,
  * every Note On has a matching Note Off (or Note On with zero velocity),
  * no dangling/unmatched notes,
  * exact End-of-Track marker (no trailing garbage),
and reports per-channel note counts plus total musical duration.

CLI:
    python verify_midi.py FILE.mid
    python verify_midi.py --self-test
"""
import argparse
import io
import struct
import sys
from dataclasses import dataclass, field

PPQN_EXPECTED = 480
TEMPO_EXPECTED = 500000          # 120 BPM, used by the self-test good case
TEMPO_MIN = 1                    # any valid tempo accepted (us/quarter > 0)
TEMPO_MAX = 0xFFFFFF             # 3-byte meta limit
TS_EXPECTED = (4, 4)             # numerator, denominator (power of 2)
DRUM_CHANNEL = 9
MAX_CHANNELS = 16
VLQ_MAX_BYTES = 4


class MidiError(Exception):
    """Raised with a precise reason when validation fails."""


# --------------------------------------------------------------------------
# Low-level parsing
# --------------------------------------------------------------------------

def read_exact(buf: memoryview, pos: int, n: int, what: str):
    if pos < 0 or n < 0 or pos + n > len(buf):
        raise MidiError(
            f"out-of-bounds read for {what} at offset {pos} (need {n} bytes, "
            f"file is {len(buf)})"
        )
    return buf[pos:pos + n], pos + n


def read_vlq(buf: memoryview, pos: int, ctx: str):
    """Read a MIDI variable-length quantity; enforce the 4-byte cap."""
    value = 0
    count = 0
    while True:
        if count >= VLQ_MAX_BYTES:
            raise MidiError(
                f"VLQ too long (>{VLQ_MAX_BYTES} bytes) at offset {pos} ({ctx})"
            )
        chunk, pos = read_exact(buf, pos, 1, f"VLQ byte of {ctx}")
        b = chunk[0]
        value = (value << 7) | (b & 0x7F)
        count += 1
        if not b & 0x80:
            break
    return value, pos


def read_var_int_be(buf: memoryview, pos: int, n: int, what: str):
    """Read a big-endian fixed-width integer (chunk length etc.)."""
    raw, pos = read_exact(buf, pos, n, what)
    return int.from_bytes(raw, "big"), pos


# --------------------------------------------------------------------------
# File-level structure
# --------------------------------------------------------------------------

def parse_header(buf: memoryview, pos: int):
    """Return (format, ppqn, pos) after consuming MThd."""
    tag, pos = read_exact(buf, pos, 4, "MThd tag")
    if bytes(tag) != b"MThd":
        raise MidiError(f"bad header tag {tag!r} (expected b'MThd')")
    length, pos = read_var_int_be(buf, pos, 4, "MThd length")
    if length != 6:
        raise MidiError(f"MThd length is {length}, expected 6")
    fmt, pos = read_var_int_be(buf, pos, 2, "format")
    ntrks, pos = read_var_int_be(buf, pos, 2, "ntrks")
    division, pos = read_var_int_be(buf, pos, 2, "division")
    if fmt != 0:
        raise MidiError(f"format is {fmt}, expected type 0")
    if ntrks != 1:
        raise MidiError(f"ntrks is {ntrks}, type 0 requires exactly 1")
    if division & 0x8000:
        raise MidiError("SMPTE division used; PPQN required")
    ppqn = division & 0x7FFF
    if ppqn != PPQN_EXPECTED:
        raise MidiError(f"PPQN is {ppqn}, expected {PPQN_EXPECTED}")
    return fmt, ppqn, pos


def find_track(buf: memoryview, pos: int):
    """Locate MTrk and return (chunk_body_view, chunk_end)."""
    tag, pos = read_exact(buf, pos, 4, "MTrk tag")
    if bytes(tag) != b"MTrk":
        raise MidiError(f"bad track tag {tag!r} (expected b'MTrk')")
    length, pos = read_var_int_be(buf, pos, 4, "MTrk length")
    if length <= 0:
        raise MidiError(f"MTrk length is {length}, must be positive")
    body, pos = read_exact(buf, pos, length, "MTrk body")
    return body, pos


# --------------------------------------------------------------------------
# Track-level validation
# --------------------------------------------------------------------------

META_TEMPO = 0x51
META_TIME_SIG = 0x58
META_EOT = 0x2F


@dataclass
class TrackStats:
    tempo: int | None = None
    time_sig: tuple[int, int] | None = None
    note_counts: dict = field(default_factory=lambda: {c: 0 for c in range(MAX_CHANNELS)})
    note_on_events: int = 0
    note_off_events: int = 0
    start_tick: int | None = None
    end_tick: int = 0
    end_marker_tick: int | None = None


def parse_track(body: memoryview, stats: TrackStats):
    """Validate all events in the single track. Also record note pairing."""
    pos = 0
    tick = 0
    running_status: int | None = None
    open_notes: dict[tuple[int, int], int] = {}   # (channel, note) -> tick

    while True:
        if pos >= len(body):
            raise MidiError("track ended before End-of-Track marker")

        delta, pos = read_vlq(body, pos, "delta time")
        tick += delta

        if pos >= len(body):
            raise MidiError(f"event with delta {delta} has no data (dangling)")

        status = body[pos]

        if status & 0x80:                      # explicit status byte
            running_status = None              # recompute below
        else:                                  # running status (data byte)
            if running_status is None:
                raise MidiError(
                    f"running status used without prior status byte at "
                    f"offset {pos} tick {tick}"
                )
            status = running_status

        if status == 0xFF:                     # meta event
            running_status = None
            meta_type, pos = read_exact(body, pos + 1, 1, "meta type")
            length, pos = read_vlq(body, pos, "meta length")
            data, pos = read_exact(body, pos, length, "meta data")
            mt = meta_type[0]

            if mt == META_TEMPO:
                if length != 3:
                    raise MidiError(f"tempo meta length {length}, expected 3")
                stats.tempo = int.from_bytes(data, "big")
            elif mt == META_TIME_SIG:
                if length != 4:
                    raise MidiError(f"time-sig meta length {length}, expected 4")
                num, den_pow, _, _ = data
                stats.time_sig = (num, 2 ** den_pow)
            elif mt == META_EOT:
                if length != 0:
                    raise MidiError(f"End-of-Track length {length}, expected 0")
                stats.end_marker_tick = tick
                if pos != len(body):
                    raise MidiError(
                        f"data after End-of-Track: {len(body) - pos} trailing "
                        f"byte(s) at offset {pos}"
                    )
                stats.end_tick = tick
                break
            continue                            # other metas: ignore

        if status == 0xF0 or status == 0xF7:   # sysex - reject: stress spec
            raise MidiError("sysex events not permitted by validator spec")

        if status & 0xF0 in (0xF0,):           # any other F0-F7 system event
            raise MidiError(f"system event {status:#04x} not permitted")

        kind = status & 0xF0
        channel = status & 0x0F
        if kind == 0x80:                       # Note Off
            data, pos = read_exact(body, pos + 1, 2, "Note Off data")
            note, vel = data
            if note > 127 or vel > 127:
                raise MidiError(f"Note Off data out of range at tick {tick}")
            key = (channel, note)
            if key not in open_notes:
                raise MidiError(
                    f"unmatched Note Off ch{channel} note {note} at tick {tick}"
                )
            del open_notes[key]
            stats.note_off_events += 1
            running_status = status
        elif kind == 0x90:                     # Note On
            data, pos = read_exact(body, pos + 1, 2, "Note On data")
            note, vel = data
            if note > 127 or vel > 127:
                raise MidiError(f"Note On data out of range at tick {tick}")
            key = (channel, note)
            if vel == 0:                       # zero velocity == note off
                if key not in open_notes:
                    raise MidiError(
                        f"unmatched Note On vel=0 ch{channel} note {note} "
                        f"at tick {tick}"
                    )
                del open_notes[key]
                stats.note_off_events += 1
            else:
                if key in open_notes:
                    raise MidiError(
                        f"dangling/repeated Note On ch{channel} note {note} "
                        f"opened at tick {open_notes[key]}, re-opened at {tick}"
                    )
                open_notes[key] = tick
                stats.note_counts[channel] += 1
                stats.note_on_events += 1
                if stats.start_tick is None:
                    stats.start_tick = tick
            running_status = status
            stats.end_tick = max(stats.end_tick, tick)
        elif kind == 0xA0 or kind == 0xB0 or kind == 0xE0:   # 2-byte voice
            data, pos = read_exact(body, pos + 1, 2, "controller/poly data")
            if any(d > 127 for d in data):
                raise MidiError(f"data byte > 127 at tick {tick}")
            running_status = status
        elif kind == 0xC0 or kind == 0xD0:     # 1-byte voice
            data, pos = read_exact(body, pos + 1, 1, "program/channel data")
            if data[0] > 127:
                raise MidiError(f"data byte > 127 at tick {tick}")
            running_status = status
        else:
            raise MidiError(f"unexpected status {status:#04x} at tick {tick}")

    if open_notes:
        ch, note = next(iter(open_notes))
        raise MidiError(
            f"dangling Note On ch{ch} note {note} (opened at tick "
            f"{open_notes[(ch, note)]}) with no matching Off"
        )

    if stats.start_tick is None:
        stats.start_tick = 0


# --------------------------------------------------------------------------
# Full validation pipeline
# --------------------------------------------------------------------------

def validate(path: str | None, raw: bytes):
    """Validate one MIDI byte stream; return (stats, ppqn) on success."""
    buf = memoryview(raw)
    if len(buf) < 14:
        raise MidiError(f"file too short ({len(buf)} bytes) for a header")

    _, ppqn, pos = parse_header(buf, 0)
    body, chunk_end = find_track(buf, pos)

    stats = TrackStats()
    parse_track(body, stats)

    if chunk_end != len(buf):
        raise MidiError(
            f"{len(buf) - chunk_end} garbage byte(s) after track chunk"
        )

    if stats.tempo is None:
        raise MidiError("missing tempo meta event")
    if not TEMPO_MIN <= stats.tempo <= TEMPO_MAX:
        raise MidiError(f"tempo {stats.tempo}us outside valid range "
                        f"{TEMPO_MIN}..{TEMPO_MAX}")
    if stats.time_sig is None:
        raise MidiError("missing 4/4 time signature")
    if stats.time_sig != TS_EXPECTED:
        raise MidiError(f"time signature {stats.time_sig[0]}/{stats.time_sig[1]}, expected 4/4")
    if not any(stats.note_counts):
        raise MidiError("no note events on any channel")

    return stats, ppqn


def report(stats: TrackStats, ppqn: int):
    """Human-readable summary of a valid file."""
    sec_per_tick = (stats.tempo / 1_000_000) / ppqn
    duration = stats.end_tick * sec_per_tick
    lines = [f"  tempo          : {stats.tempo} us/quarter ({60e6/stats.tempo:.2f} BPM)",
             f"  time signature : {stats.time_sig[0]}/{stats.time_sig[1]}",
             f"  end tick       : {stats.end_tick} (marker at {stats.end_marker_tick})",
             f"  duration       : {duration:.3f} s",
             f"  note events    : {stats.note_on_events} on / {stats.note_off_events} off"]
    for ch in range(MAX_CHANNELS):
        if stats.note_counts[ch]:
            tag = " (drums)" if ch == DRUM_CHANNEL else ""
            lines.append(f"  channel {ch:2d}    : {stats.note_counts[ch]} notes{tag}")
    return lines


# --------------------------------------------------------------------------
# --self-test: build good + corrupt cases in memory and run the validator
# --------------------------------------------------------------------------

def vlq(value: int) -> bytes:
    out = [value & 0x7F]
    value >>= 7
    while value:
        out.insert(0, 0x80 | (value & 0x7F))
        value >>= 7
    return bytes(out)


def note_on(ch: int, note: int, vel: int = 100, delta: int = 0) -> bytes:
    return vlq(delta) + bytes([0x90 | ch, note, vel])


def note_off(ch: int, note: int, delta: int = 0) -> bytes:
    return vlq(delta) + bytes([0x80 | ch, note, 64])


def build_midi(events: bytes) -> bytes:
    return build_midi_header() + b"MTrk" + struct.pack(">I", len(events)) + events


def good_events() -> bytes:
    ev = (vlq(0) + bytes([0xFF, META_TEMPO]) + vlq(3) + TEMPO_EXPECTED.to_bytes(3, "big")
          + vlq(0) + bytes([0xFF, META_TIME_SIG]) + vlq(4) + bytes([4, 2, 24, 8]))
    ev += note_on(DRUM_CHANNEL, 38, delta=0)
    ev += note_off(DRUM_CHANNEL, 38, delta=120)
    for ch, note in ((0, 60), (0, 64), (1, 67), (2, 72)):
        ev += note_on(ch, note)
        ev += note_off(ch, note, delta=240)
    ev += vlq(480) + bytes([0xFF, META_EOT]) + vlq(0)
    return ev


def ambient_events() -> bytes:
    """138 BPM, 4/4, no drum channel notes (non-drum/ambient song)."""
    tempo_138 = round(60_000_000 / 138)          # 434783 us/quarter
    ev = (vlq(0) + bytes([0xFF, META_TEMPO]) + vlq(3) + tempo_138.to_bytes(3, "big")
          + vlq(0) + bytes([0xFF, META_TIME_SIG]) + vlq(4) + bytes([4, 2, 24, 8]))
    for ch, note in ((0, 60), (1, 64), (1, 67), (0, 72)):
        ev += note_on(ch, note)
        ev += note_off(ch, note, delta=240)
    ev += vlq(480) + bytes([0xFF, META_EOT]) + vlq(0)
    return ev


def corrupt_cases() -> list[tuple[str, bytes]]:
    good = good_events()
    full = build_midi(good)
    cases = [
        ("bad header tag", full.replace(b"MThd", b"MThX", 1)),
        ("bad PPQN", full[:12] + b"\x00\x60" + full[14:]),
        ("track length overflow", full[:18] + b"\x00\x00\xFF\xFF" + full[22:]),
        ("note on velocity 128", build_midi(good.replace(bytes([0x99, 38, 100]), bytes([0x99, 38, 128]), 1))),
    ]
    # unmatched note off: strip the drum note off event (delta + 3 bytes)
    idx = good.find(bytes([0x80 | DRUM_CHANNEL, 38, 64]))
    start = idx - 1                      # preceding single-byte delta VLQ
    cases.append(("unmatched note off", build_midi(good[:start] + good[idx + 3:])))
    # dangling note on: remove the last note off (delta + status/note/vel)
    idx = good.rfind(bytes([0x80 | 2, 72, 64]))
    start = idx - 2                      # preceding 2-byte delta VLQ (240)
    cases.append(("dangling note on", build_midi(good[:start] + good[idx + 3:])))
    # trailing garbage after end of track
    cases.append(("garbage after track", build_midi(good) + b"\x00\xFF"))
    # tempo of zero is invalid (division by zero / no musical meaning)
    cases.append(("tempo zero", build_midi(good.replace(
        TEMPO_EXPECTED.to_bytes(3, "big"), b"\x00\x00\x00", 1))))
    return [c for c in cases if c[1] != full]


def build_midi_header() -> bytes:
    return b"MThd" + struct.pack(">IHHH", 6, 0, 1, PPQN_EXPECTED)


def self_test() -> int:
    failures = 0

    # --- good case must pass ---
    good = build_midi(good_events())
    try:
        stats, ppqn = validate(None, good)
    except MidiError as exc:
        print(f"FAIL: good case rejected: {exc}")
        failures += 1
    else:
        print("PASS: good case (tempo, 4/4, 5 channels incl. drums)")
        for line in report(stats, ppqn):
            print("     " + line)

    # --- non-drum 138 BPM case must pass ---
    ambient = build_midi(ambient_events())
    try:
        stats, ppqn = validate(None, ambient)
    except MidiError as exc:
        print(f"FAIL: 138 BPM no-drums case rejected: {exc}")
        failures += 1
    else:
        print("PASS: 138 BPM no-drums case (any valid tempo, ambient)")
        for line in report(stats, ppqn):
            print("     " + line)

    # --- corrupt cases must fail with the right reason ---
    for name, blob in corrupt_cases():
        try:
            validate(None, blob)
        except MidiError as exc:
            print(f"PASS: {name!r} rejected -> {exc}")
        else:
            print(f"FAIL: {name!r} was accepted")
            failures += 1

    # --- file path round trip ---
    import os
    import tempfile
    fd, tmp = tempfile.mkstemp(suffix=".mid")
    try:
        with os.fdopen(fd, "wb") as fh:
            fh.write(build_midi(good_events()))
        with open(tmp, "rb") as fh:
            validate(tmp, fh.read())
        print(f"PASS: on-disk round trip via {os.path.basename(tmp)}")
    except MidiError as exc:
        print(f"FAIL: on-disk round trip: {exc}")
        failures += 1
    finally:
        os.unlink(tmp)

    print(f"\nself-test: {'OK' if failures == 0 else f'{failures} failure(s)'}")
    return 1 if failures else 0


# --------------------------------------------------------------------------
# CLI
# --------------------------------------------------------------------------

def main(argv=None) -> int:
    parser = argparse.ArgumentParser(
        description="Offline SMF type-0 PPQN 480 MIDI stress validator (stdlib only)."
    )
    parser.add_argument("file", nargs="?", help="one .mid file to validate")
    parser.add_argument("--self-test", action="store_true",
                        help="generate and test good + corrupt in-memory cases")
    args = parser.parse_args(argv)

    if args.self_test:
        return self_test()

    if not args.file:
        parser.error("provide a .mid file or --self-test")

    try:
        with open(args.file, "rb") as fh:
            raw = fh.read()
    except OSError as exc:
        print(f"error: cannot read {args.file}: {exc}", file=sys.stderr)
        return 1

    try:
        stats, ppqn = validate(args.file, raw)
    except MidiError as exc:
        print(f"INVALID: {args.file}\n  reason: {exc}", file=sys.stderr)
        return 1

    print(f"VALID: {args.file} (format 0, PPQN {ppqn})")
    for line in report(stats, ppqn):
        print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
