typedef struct { int calls, last, bad; } SplitProgress;

static int splitProgress(void *ctx, int done, int total) {
    SplitProgress *s = ctx;
    if (done < s->last) s->bad = 1;
    s->last = done;
    s->calls++;
    (void)total;
    return 1;
}

static int splitCancel(void *ctx, int done, int total) {
    (void)ctx;
    (void)done;
    (void)total;
    return 0;
}

static void checkSplit(void) {
    static const char *const files[10] = {
        "01-Kick-00001.wav", "02-Percussion-00001.wav",
        "03-Bass-00001.wav", "04-Chords-00001.wav", "05-Voice-00001.wav",
        "06-Air-00001.wav", "07-H1-Felt-00001.wav", "08-H2-Nylon-00001.wav",
        "09-H3-Marimba-00001.wav", "10-H4-Flute-00001.wav"
    };
    Project p;
    starter(&p);
    p.bpm = 120;
    p.bars = 1;
    p.swing = 50;
    p.activePattern = 0;
    p.sectionCount = 1;
    p.sections[0] = (Section){0, 1, 0, 0};
    memset(p.grid, 0, sizeof p.grid);
    memset(p.bass, 0, sizeof p.bass);
    memset(p.keys, 0, sizeof p.keys);
    memset(p.vocalGrid, 0, sizeof p.vocalGrid);
    p.air = (Air){0};
    p.drone = 0;
    p.phraseInk.on = 0;
    p.nature.texture = 0;
    p.nature.repeat = 0;
    startHeads(&p);
    for (int k = 0; k < 4; k++) {
        Playhead *h = &p.heads[k];
        h->on = k != 2;
        h->tone = 8 + k;
        h->speed = 0;
        h->length = 16;
        h->direction = 0;
        h->level = (uint8_t)(96 - 12 * k);
        for (int i = 0; i < 16; i++)
            h->notes[i] = (i % 4 == k) ? (uint8_t)(2 + k) : 0;
    }
    Sample own[5] = {0};
    char cancelled[48], name[48], path[360];
    assert(!exportSplitStems(".", p, own, cancelled, splitCancel, NULL));
    SplitProgress seen = {0};
    assert(exportSplitStems(".", p, own, name, splitProgress, &seen));
    assert(seen.calls > 0 && !seen.bad);
    int nonzero[10] = {0};
    for (int i = 0; i < 10; i++) {
        snprintf(path, sizeof path, "./%s/%s", name, files[i]);
        Sample s = {0};
        assert(loadWav(path, &s) && s.frames == 4 * SR);
        for (int j = 0; j < s.frames*s.channels; j++) {
            int v = s.pcm[j];
            if (v < 0) v = -v;
            if (v > 0) nonzero[i] = 1;
        }
        free((void *)s.pcm);
    }
    assert(!nonzero[0] && !nonzero[1] && !nonzero[2]);
    assert(!nonzero[3] && !nonzero[4] && !nonzero[5]);
    assert(nonzero[6] && nonzero[7] && !nonzero[8] && nonzero[9]);
    for (int i = 0; i < 10; i++) {
        snprintf(path, sizeof path, "./%s/%s", name, files[i]);
        remove(path);
    }
    snprintf(path, sizeof path, "./%s", name);
    assert(!dpRmdir(path));
    puts("PASS ten aligned WAV files, isolated Heads, muted parts and cancellation");
}
