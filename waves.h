#ifndef WAVES_H
#define WAVES_H

/*
 * waves.h - original band-limited wavetables for a New 3DS synth.
 *
 * Call makeWaves() once at startup. It fills table[family][color][0..256]:
 *   family 0: sine FM bell      family 1: hollow pulse
 *   family 2: integer-harmonic organ (detuned-feeling)
 *   family 3: brass saw
 * color 0..8 morphs smoothly dull -> bright within each family.
 *
 * Construction is pure additive synthesis, hard band-limited to 12
 * harmonics. Every table is peak-normalized to 0.9, DC-free, has 256
 * unique samples, and repeats sample 0 at index 256 so a linear reader
 * can interpolate across the wrap. No allocation, no pitch/envelope
 * logic; math.h double use here is startup-only.
 */

#include <math.h>

#define WAVES_TABLE_LEN 256
#define WAVES_HARMONICS 12
#define WAVES_PEAK      0.9
#define WAVES_PI        3.14159265358979323846

static void makeWaves(float table[4][9][257])
{
    /* Organ drawbar-style fixed harmonic stack (index 1..12). */
    static const double organ[13] = {
        0.0, 1.00, 0.55, 0.45, 0.60, 0.12, 0.25,
        0.08, 0.30, 0.06, 0.05, 0.04, 0.15
    };
    /* Per family: dull/bright tilt rates g0/g1 and morph exponent gamma.
     * g(b) = g0 + (g1 - g0) * pow(b, gamma) ramps the harmonic tilt. */
    static const double tilt[4][3] = {
        { -0.60, -0.02, 0.6 },  /* bell  */
        { -0.30, -0.02, 0.4 },   /* pulse */
        { -0.60, -0.02, 0.4 },   /* organ */
        { -0.75, -0.02, 0.6 }    /* saw   */
    };
    double c[13];              /* static shape coefficients, h = 1..12   */
    double amp[13], phs[13];   /* per-color harmonic amplitudes/phases   */
    double v[WAVES_TABLE_LEN];
    int fam, col, h, i;

    for (fam = 0; fam < 4; ++fam) {
        for (h = 1; h <= WAVES_HARMONICS; ++h) {
            double hn = (double)h;
            switch (fam) {
            case 0:
                /* Sine FM bell: sidebands of a 1:3-ratio carrier fold onto
                 * harmonics 1,2,4,5,7,8,10,11; the rest are faint. */
                c[h] = ((((h - 1) % 3 == 0) || (h % 3 == 2)) ? 1.0 : 0.38)
                     / pow(hn, 0.8);
                break;
            case 1:
                /* Hollow pulse: 1/3-duty additive pulse spectrum with a
                 * small floor where the duty notch would zero harmonics. */
                c[h] = (fabs(sin(WAVES_PI * hn / 3.0)) + 0.05) / hn;
                break;
            case 2:
                c[h] = organ[h];
                break;
            default:
                /* Brass saw: 1/h saw tilted by a formant around h = 5. */
                c[h] = (1.0 / hn)
                     * (1.0 + 1.8 * exp(-((hn - 5.0) * (hn - 5.0)) / 7.0));
                break;
            }
        }

        for (col = 0; col < 9; ++col) {
            double b = (double)col / 8.0;          /* 0 = dull, 1 = bright */
            double g = tilt[fam][0]
                     + (tilt[fam][1] - tilt[fam][0]) * pow(b, tilt[fam][2]);
            double peak = 0.0, scale;

            /* Smooth dull->bright morph: A_h = c_h * exp(g*(h-1)) with g
             * strictly increasing per color, so every harmonic >= 2 grows
             * relative to the fundamental. Phases are fixed per family, so
             * slope energy relative to the normalized peak rises monotonically
             * across colors (verified numerically against wave_test.c). */
            for (h = 1; h <= WAVES_HARMONICS; ++h) {
                amp[h] = c[h] * exp(g * (double)(h - 1));
                switch (fam) {
                case 1:
                    phs[h] = ((h % 2) == 0) ? WAVES_PI / 2.0
                                            : -WAVES_PI / 2.0; /* pulse spectrum */
                    break;
                case 2:
                    phs[h] = 0.7 * sin((double)h); /* fixed smear: detuned feel */
                    break;
                case 3:
                    phs[h] = ((h % 2) == 0) ? WAVES_PI : 0.0;  /* saw polarity  */
                    break;
                default:
                    phs[h] = 0.0;                              /* in sine phase  */
                    break;
                }
            }

            for (i = 0; i < WAVES_TABLE_LEN; ++i) {
                double t = (2.0 * WAVES_PI * (double)i) / (double)WAVES_TABLE_LEN;
                double s = 0.0;
                for (h = 1; h <= WAVES_HARMONICS; ++h)
                    s += amp[h] * sin((double)h * t + phs[h]);
                v[i] = s;
                if (fabs(s) > peak)
                    peak = fabs(s);
            }

            /* Integer harmonics summed over a full period are DC-free by
             * construction; just normalize the peak and duplicate sample 0. */
            if (peak < 1e-9)
                peak = 1e-9;
            scale = WAVES_PEAK / peak;
            for (i = 0; i < WAVES_TABLE_LEN; ++i)
                table[fam][col][i] = (float)(v[i] * scale);
            table[fam][col][WAVES_TABLE_LEN] = table[fam][col][0];
        }
    }
}

#endif /* WAVES_H */
