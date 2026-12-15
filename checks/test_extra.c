/*
 * test_extra.c - self-checking host test for extra_waves.h.
 *
 * Mirrors waves.h in the same translation unit to catch macro or symbol
 * clashes, then verifies every family/color table:
 *   - DC offset is ~0
 *   - peak absolute sample is 0.90
 *   - index 256 exactly repeats index 0
 *   - spectral centroid rises with every color step (darker -> brighter)
 *   - DFT bins 13..243 contain no alias harmonics; harmonics 1..12 are
 *     the only ones present.
 *
 * Build: cc -std=c11 -Wall -Wextra test_extra.c -lm
 */

#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "waves.h"
#include "extra_waves.h"

static float baseTable[4][9][257];
static float extraTable[4][9][257];

/* Single-bin DFT amplitude estimate (2/N scaling, so a unit sine at bin k
 * returns ~1.0). Direct evaluation; fine for a host-side startup test. */
static double testDftAmp(const float *x, int bin)
{
    double re = 0.0, im = 0.0;
    double angle;
    int n;

    for (n = 0; n < EXTRA_WAVES_TABLE_LEN; ++n) {
        angle = -2.0 * EXTRA_WAVES_PI * (double)bin * (double)n
              / (double)EXTRA_WAVES_TABLE_LEN;
        re += (double)x[n] * cos(angle);
        im += (double)x[n] * sin(angle);
    }
    return (2.0 / (double)EXTRA_WAVES_TABLE_LEN) * sqrt(re * re + im * im);
}

int main(void)
{
    int fam, col, i, k;
    const float *w;
    double dc, peak, energy, centroid, prevCentroid, firstCentroid;
    double mag, alias;

    /* Both headers live and run in this one TU without collisions. */
    makeWaves(baseTable);
    extraWaves(extraTable);

    for (fam = 0; fam < 4; ++fam) {
        firstCentroid = 0.0;
        prevCentroid = 0.0;

        for (col = 0; col < 9; ++col) {
            w = extraTable[fam][col];

            /* DC offset and normalized peak over the 256 unique samples. */
            dc = 0.0;
            peak = 0.0;
            for (i = 0; i < EXTRA_WAVES_TABLE_LEN; ++i) {
                dc += (double)w[i];
                if (fabs((double)w[i]) > peak)
                    peak = fabs((double)w[i]);
            }
            dc /= (double)EXTRA_WAVES_TABLE_LEN;
            assert(fabs(dc) < 1e-4);
            assert(fabs(peak - EXTRA_WAVES_PEAK) < 1e-5);

            /* Seamless wrap: index 256 is an exact copy of index 0. */
            assert(w[EXTRA_WAVES_TABLE_LEN] == w[0]);

            /* Allowed spectrum: harmonics 1..12 only. The centroid is
             * power-weighted harmonic number, insensitive to phase and
             * normalized amplitude. */
            energy = 0.0;
            centroid = 0.0;
            for (k = 1; k <= EXTRA_WAVES_HARMONICS; ++k) {
                mag = testDftAmp(w, k);
                energy += mag * mag;
                centroid += (double)k * mag * mag;
            }
            assert(energy > 0.25);             /* table is not silent */
            centroid /= energy;

            if (col == 0) {
                firstCentroid = centroid;
            } else {
                /* Strict, non-trivial brightening at every color step. */
                assert(centroid > prevCentroid + 1e-3);
            }
            prevCentroid = centroid;

            /* Alias check: every bin above harmonic 12 and below its
             * conjugate mirror (bins 13..243) must be essentially zero. */
            alias = 0.0;
            for (k = EXTRA_WAVES_HARMONICS + 1;
                 k < EXTRA_WAVES_TABLE_LEN - EXTRA_WAVES_HARMONICS; ++k) {
                mag = testDftAmp(w, k);
                if (mag > alias)
                    alias = mag;
            }
            assert(alias < 1e-4);

            /* At full brightness all 12 partials are actually present. */
            if (col == 8) {
                for (k = 1; k <= EXTRA_WAVES_HARMONICS; ++k)
                    assert(testDftAmp(w, k) > 1e-4);
            }
        }

        /* Overall dark-to-bright shift is clearly audible, not numerical. */
        assert(prevCentroid > firstCentroid + 0.1);
    }

    puts("test_extra: all checks passed");
    return 0;
}
