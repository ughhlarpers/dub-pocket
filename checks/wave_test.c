/*
 * wave_test.c - sanity checks for waves.h.
 * Build: gcc -std=c11 -O2 wave_test.c -o wave_test -lm   (then run; silent = pass)
 */
#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "waves.h"

static float g_table[4][9][257];

int main(void)
{
    static const char *names[4] = { "bell", "pulse", "organ", "saw" };
    int fam, col, i;

    makeWaves(g_table);

    for (fam = 0; fam < 4; ++fam) {
        double prevE = -1.0;
        for (col = 0; col < 9; ++col) {
            const float *t = &g_table[fam][col][0];
            double mean = 0.0, peak = 0.0, e = 0.0;

            /* index 256 repeats index 0 (safe linear wrap) */
            assert(t[256] == t[0]);

            /* DC-free over the 256 unique samples */
            for (i = 0; i < 256; ++i)
                mean += (double)t[i];
            assert(fabs(mean / 256.0) < 1e-4);

            /* peak normalized to 0.9 */
            for (i = 0; i < 256; ++i) {
                double a = fabs((double)t[i]);
                if (a > peak)
                    peak = a;
            }
            assert(fabs(peak - 0.9) < 1e-4);

            /* brightness proxy: energy of the first difference (wraps via t[256]) */
            for (i = 0; i < 256; ++i) {
                double d = (double)t[i + 1] - (double)t[i];
                e += d * d;
            }
            assert(e > 0.0);
            assert(e > prevE + 1e-9);   /* strictly dull -> bright */
            prevE = e;
        }
        printf("ok: %-5s 9 colors\n", names[fam]);
    }

    printf("waves: all 36 tables pass\n");
    return 0;
}
