#ifndef EXTRA_WAVES_H
#define EXTRA_WAVES_H

/*
 * extra_waves.h - four additional original band-limited wavetables for a
 * New 3DS synth. Companion to waves.h; safe to include in the same TU.
 *
 * Call extraWaves() once at startup. It fills table[family][color][0..256]:
 *   family 0: sub bass              family 1: resonant acid
 *   family 2: soft electric piano   family 3: breathy choir
 * color 0..8 morphs smoothly dull -> bright within each family.
 *
 * Construction is pure additive synthesis, hard band-limited to 12
 * harmonics. Every table is peak-normalized to 0.9, DC-free, has 256
 * unique samples, and repeats sample 0 at index 256 so a linear reader
 * can interpolate across the wrap. No allocation, no pitch/envelope
 * logic; math.h double use here is startup-only.
 */

#include <math.h>

#define EXTRA_WAVES_TABLE_LEN 256
#define EXTRA_WAVES_HARMONICS 12
#define EXTRA_WAVES_PEAK      0.9
#define EXTRA_WAVES_PI        3.14159265358979323846

static void extraWaves(float table[4][9][257])
{
    /* Sub: fundamental-heavy stack with a gently rolling odd/even top. */
    static const double sub[13] = {
        0.0, 1.00, 0.45, 0.26, 0.16, 0.10, 0.07,
        0.05, 0.036, 0.026, 0.019, 0.014, 0.010
    };
    /* Per family: dull/bright tilt rates g0/g1 and morph exponent gamma.
     * g(b) = g0 + (g1 - g0) * pow(b, gamma) ramps the harmonic tilt. */
    static const double tilt[4][3] = {
        { -1.70, 0.15, 0.70 },  /* sub      */
        { -0.85, 0.05, 0.70 },  /* acid     */
        { -1.05, 0.02, 0.75 },  /* e-piano  */
        { -0.75, 0.03, 0.80 }   /* choir    */
    };
    double c[13];              /* static shape coefficients, h = 1..12   */
    double amp[13], phs[13];   /* per-color harmonic amplitudes/phases   */
    double v[EXTRA_WAVES_TABLE_LEN];
    int fam, col, h, i;

    for (fam = 0; fam < 4; ++fam) {
        for (h = 1; h <= EXTRA_WAVES_HARMONICS; ++h) {
            double hn = (double)h;
            switch (fam) {
            case 0:
                c[h] = sub[h];
                break;
            case 1:
                /* Resonant acid: 1/h saw feeding a fixed two-pole-ish
                 * resonance near h = 4.6 with a small upper sparkle at 10.
                 * Closing or opening the exponential tilt sweeps the
                 * resonant peak's prominence, 303-style. */
                c[h] = (0.30
                        + 2.80 * exp(-((hn - 4.6) * (hn - 4.6)) / 4.0)
                        + 0.90 * exp(-((hn - 10.0) * (hn - 10.0)) / 3.0))
                     / hn;
                break;
            case 2:
                /* Soft electric piano: warm body around h = 2..3 with
                 * bell-like tine formants near h = 7 and h = 11. */
                c[h] = (1.00
                        + 0.80 * exp(-((hn - 2.5) * (hn - 2.5)) / 1.5)
                        + 1.50 * exp(-((hn - 7.0) * (hn - 7.0)) / 1.2)
                        + 0.80 * exp(-((hn - 11.0) * (hn - 11.0)) / 1.0))
                     / pow(hn, 1.1);
                break;
            default:
                /* Breathy choir: three vowel-ish formants near h = 2.8,
                 * 6.8 and 11.0, with a little floor between them for air. */
                c[h] = (0.22
                        + 2.00 * exp(-((hn - 2.8) * (hn - 2.8)) / 1.5)
                        + 1.20 * exp(-((hn - 6.8) * (hn - 6.8)) / 2.2)
                        + 0.80 * exp(-((hn - 11.0) * (hn - 11.0)) / 1.6))
                     / hn;
                break;
            }
        }

        for (col = 0; col < 9; ++col) {
            double b = (double)col / 8.0;          /* 0 = dull, 1 = bright */
            double g = tilt[fam][0]
                     + (tilt[fam][1] - tilt[fam][0]) * pow(b, tilt[fam][2]);
            double peak = 0.0, scale;

            /* Smooth dull->bright morph: A_h = c_h * exp(g*(h-1)) with g
             * strictly increasing per color and every c_h > 0, so each
             * color adds upper-harmonic weight relative to the previous
             * one. Phases are fixed per family, so timbre changes only
             * through the harmonic balance, not through phase cancellation. */
            for (h = 1; h <= EXTRA_WAVES_HARMONICS; ++h) {
                amp[h] = c[h] * exp(g * (double)(h - 1));
                switch (fam) {
                case 0:
                    phs[h] = 0.0;                       /* pure sine stack   */
                    break;
                case 1:
                    phs[h] = ((354u >> (h-1)) & 1u) ? EXTRA_WAVES_PI : 0.0;
                    break;                              /* partial polarities minimize crest factor across the sweep      */
                case 2:
                    /* Sine-phase body, quadrature-phase high tines. */
                    if (h < 5)
                        phs[h] = 0.0;
                    else
                        phs[h] = ((354u >> (h-1)) & 1u) ? EXTRA_WAVES_PI / 2.0
                                                : -EXTRA_WAVES_PI / 2.0;
                    break;
                default:
                    phs[h] = 0.9 * sin(2.1 * (double)h); /* scattered breath */
                    break;
                }
            }

            for (i = 0; i < EXTRA_WAVES_TABLE_LEN; ++i) {
                double t = (2.0 * EXTRA_WAVES_PI * (double)i)
                         / (double)EXTRA_WAVES_TABLE_LEN;
                double s = 0.0;
                for (h = 1; h <= EXTRA_WAVES_HARMONICS; ++h)
                    s += amp[h] * sin((double)h * t + phs[h]);
                v[i] = s;
                if (fabs(s) > peak)
                    peak = fabs(s);
            }

            /* Integer harmonics summed over a full period are DC-free by
             * construction; just normalize the peak and duplicate sample 0. */
            if (peak < 1e-9)
                peak = 1e-9;
            scale = EXTRA_WAVES_PEAK / peak;
            for (i = 0; i < EXTRA_WAVES_TABLE_LEN; ++i)
                table[fam][col][i] = (float)(v[i] * scale);
            table[fam][col][EXTRA_WAVES_TABLE_LEN] = table[fam][col][0];
        }
    }
}

#endif /* EXTRA_WAVES_H */
