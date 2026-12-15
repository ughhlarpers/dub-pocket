#ifndef MIDI_WRITER_H
#define MIDI_WRITER_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/*
 * Header-only Standard MIDI File writer: format 0, one track, 480 PPQN.
 * Open the file in binary mode (for example "wb" or "w+b"). Output begins
 * at byte 0; writing stops at the end of the track (old trailing bytes, if
 * any, are not truncated). No memory is allocated.
 */
typedef struct MidiWriter {
    FILE *fp;
    long length_pos;   /* file offset of the MTrk length field */
    long track_start;  /* file offset of the first track event */
    unsigned last_tick;
    int active;
    int failed;
} MidiWriter;

static int mw_write(FILE *fp, const unsigned char *data, size_t len)
{
    return fwrite(data, 1, len, fp) == len;
}

/* Mark the writer failed; all later calls return 0 until midiBegin. */
static int mw_fail(MidiWriter *m)
{
    if (m != NULL) {
        m->failed = 1;
        m->active = 0;
    }
    return 0;
}

/* Encode a delta time as a big-endian MIDI variable-length quantity. */
static size_t mw_vlq(unsigned char out[4], unsigned long value)
{
    unsigned char reversed[4];
    size_t n = 0;
    size_t i;

    reversed[n++] = (unsigned char)(value & 0x7FUL);
    while ((value >>= 7) != 0UL) {
        reversed[n++] = (unsigned char)((value & 0x7FUL) | 0x80UL);
    }
    for (i = 0; i < n; ++i) {
        out[i] = reversed[n - 1 - i];
    }
    return n;
}

/*
 * Start a file at position 0. The tempo is 60000000 / bpm microseconds per
 * quarter note, which must fit the 24-bit tempo field (roughly 4..60000000).
 */
static int midiBegin(MidiWriter *m, FILE *fp, unsigned bpm)
{
    static const unsigned char header[14] = {
        'M', 'T', 'h', 'd', 0x00, 0x00, 0x00, 0x06,
        0x00, 0x00,              /* format 0 */
        0x00, 0x01,              /* one track */
        0x01, 0xE0               /* 480 PPQN */
    };
    static const unsigned char track_id[4] = {'M', 'T', 'r', 'k'};
    static const unsigned char zero_length[4] = {0x00, 0x00, 0x00, 0x00};
    static const unsigned char timesig[8] = {
        0x00, 0xFF, 0x58, 0x04, 0x04, 0x02, 0x18, 0x08
    };
    unsigned char tempo_event[7];
    unsigned long tempo;
    long pos;

    if (m == NULL) {
        return 0;
    }
    *m = (MidiWriter){0};
    m->failed = 1;

    if (fp == NULL || bpm == 0u) {
        return 0;
    }
    tempo = 60000000UL / (unsigned long)bpm;
    if (tempo == 0UL || tempo > 0xFFFFFFUL) {
        return 0;
    }

    m->fp = fp;
    m->last_tick = 0u;

    if (fseek(fp, 0L, SEEK_SET) != 0) {
        return 0;
    }
    if (!mw_write(fp, header, sizeof header)) {
        return 0;
    }
    if (!mw_write(fp, track_id, sizeof track_id)) {
        return 0;
    }
    pos = ftell(fp);
    if (pos != 18L) { /* header (14) + "MTrk" (4) */
        return 0;
    }
    m->length_pos = pos;

    if (!mw_write(fp, zero_length, sizeof zero_length)) {
        return 0;
    }
    pos = ftell(fp);
    if (pos != 22L) {
        return 0;
    }
    m->track_start = pos;

    /* Delta 0: set tempo. */
    tempo_event[0] = 0x00;
    tempo_event[1] = 0xFF;
    tempo_event[2] = 0x51;
    tempo_event[3] = 0x03;
    tempo_event[4] = (unsigned char)((tempo >> 16) & 0xFFUL);
    tempo_event[5] = (unsigned char)((tempo >> 8) & 0xFFUL);
    tempo_event[6] = (unsigned char)(tempo & 0xFFUL);
    if (!mw_write(fp, tempo_event, sizeof tempo_event)) {
        return 0;
    }

    /* Delta 0: 4/4, 24 clocks per click, 8 32nd notes per quarter. */
    if (!mw_write(fp, timesig, sizeof timesig)) {
        return 0;
    }

    m->failed = 0;
    m->active = 1;
    return 1;
}

/* Emit a note at absolute tick; velocity 0 emits a note-off event. */
static int midiNote(MidiWriter *m, unsigned tick, unsigned channel,
                    unsigned note, unsigned velocity)
{
    unsigned char event[7];
    unsigned long delta;
    size_t delta_len;

    if (m == NULL) {
        return 0;
    }
    if (m->failed || !m->active || m->fp == NULL) {
        return mw_fail(m);
    }
    if (channel > 15u || note > 127u || velocity > 127u ||
        tick < m->last_tick) {
        return mw_fail(m);
    }
    delta = (unsigned long)(tick - m->last_tick);
    if (delta > 0x0FFFFFFFUL) { /* largest 4-byte MIDI delta */
        return mw_fail(m);
    }

    delta_len = mw_vlq(event, delta);
    event[delta_len] = (unsigned char)((velocity == 0u ? 0x80u : 0x90u) |
                                      channel);
    event[delta_len + 1] = (unsigned char)note;
    event[delta_len + 2] = (unsigned char)velocity;
    if (!mw_write(m->fp, event, delta_len + 3)) {
        return mw_fail(m);
    }

    m->last_tick = tick;
    return 1;
}

/* Emit End of Track at absolute tick, then back-patch the MTrk length. */
static int midiEnd(MidiWriter *m, unsigned tick)
{
    unsigned char event[7];
    unsigned char length_bytes[4];
    unsigned long delta;
    uintmax_t track_length;
    size_t delta_len;
    long end_pos;

    if (m == NULL) {
        return 0;
    }
    if (m->failed || !m->active || m->fp == NULL) {
        return mw_fail(m);
    }
    if (tick < m->last_tick) {
        return mw_fail(m);
    }
    delta = (unsigned long)(tick - m->last_tick);
    if (delta > 0x0FFFFFFFUL) {
        return mw_fail(m);
    }

    delta_len = mw_vlq(event, delta);
    event[delta_len] = 0xFF;
    event[delta_len + 1] = 0x2F;
    event[delta_len + 2] = 0x00;
    if (!mw_write(m->fp, event, delta_len + 3)) {
        return mw_fail(m);
    }
    m->last_tick = tick;

    end_pos = ftell(m->fp);
    if (end_pos < 0 || end_pos < m->track_start) {
        return mw_fail(m);
    }
    track_length = (uintmax_t)(end_pos - m->track_start);
    if (track_length > UINTMAX_C(0xFFFFFFFF)) {
        return mw_fail(m);
    }

    length_bytes[0] = (unsigned char)((track_length >> 24) & UINTMAX_C(0xFF));
    length_bytes[1] = (unsigned char)((track_length >> 16) & UINTMAX_C(0xFF));
    length_bytes[2] = (unsigned char)((track_length >> 8) & UINTMAX_C(0xFF));
    length_bytes[3] = (unsigned char)(track_length & UINTMAX_C(0xFF));

    if (fseek(m->fp, m->length_pos, SEEK_SET) != 0) {
        return mw_fail(m);
    }
    if (!mw_write(m->fp, length_bytes, sizeof length_bytes)) {
        return mw_fail(m);
    }
    if (fseek(m->fp, end_pos, SEEK_SET) != 0) {
        return mw_fail(m);
    }
    if (fflush(m->fp) != 0) {
        return mw_fail(m);
    }

    m->active = 0;
    return 1;
}

#endif /* MIDI_WRITER_H */
