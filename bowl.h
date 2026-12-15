#ifndef BOWL_H
#define BOWL_H

/*
 * Hand-rubbed singing bowl.
 *
 * Usage:
 *     Bowl bowl = {0};
 *     bowlMix(&bowl, bus, frames, midi, energy, gain);
 *
 * Zero-initialise Bowl once. bowlMix adds the stereo bowl signal to bus.
 * energy is stylus speed in 0..100; 0 releases the bowl into its natural
 * ring-down. gain is clamped to 0..1. Peak bowl contribution stays below 0.26.
 * SR must be the sample rate (32728 on 3DS). All libm calls are control-rate.
 */

#include <math.h>
#include <stdint.h>

#ifndef SR
#define SR 32728
#endif

typedef struct Bowl Bowl;
struct Bowl {
    float x[5][2];              /* oscillator states: cos, sin */
    float y[5][2];
    float c[5][2];              /* rotation coefficients */
    float s[5][2];
    float env[5];               /* per-doublet envelopes */
    float weight[5];            /* base weight, or 0 when above Nyquist */
    float attack[5];
    float decay[5];
    float drive;                /* smoothed, normalised stylus speed */
    float gate;                 /* stylus-speed smoothing coefficient */
    uint32_t renorm;            /* frames until next oscillator normalisation */
    int midi;
    int ready;
};

#define BOWL_LEVEL 0.235f       /* exact upper bound on modal sum */
#define BOWL_CEIL  0.250f       /* safety clamp, never reached in normal use */

static const float bowlRatio[5] = { 1.0f, 2.74f, 5.18f, 8.31f, 11.92f };
static const float bowlBeat[5] = { 1.15f, 1.85f, 2.55f, 3.35f, 4.20f };
static const float bowlWeight[5] = { 0.64f, 0.19f, 0.095f, 0.048f, 0.027f };
static const float bowlTauAttack[5] = { 0.160f, 0.110f, 0.085f, 0.065f, 0.050f };
static const float bowlTauDecay[5] = { 3.80f, 2.00f, 1.05f, 0.58f, 0.34f };

/* Per doublet: left lower, left upper, right lower, right upper. Sums are 1. */
static const float bowlPan[5][4] = {
    { 0.67f, 0.33f, 0.47f, 0.53f },
    { 0.64f, 0.36f, 0.48f, 0.52f },
    { 0.60f, 0.40f, 0.46f, 0.54f },
    { 0.59f, 0.41f, 0.45f, 0.55f },
    { 0.58f, 0.42f, 0.44f, 0.56f }
};

static inline void bowlTune(Bowl *b, int midi)
{
    const float twoPi = 6.28318530717958647692f;
    const float f0 = 440.0f * powf(2.0f, (float)(midi - 69) * (1.0f / 12.0f));
    const float maxF = 0.46f * (float)SR;
    const float topF = 0.49f * (float)SR;
    int k;

    for (k = 0; k < 5; ++k) {
        float fc = f0 * bowlRatio[k];
        if (fc >= maxF) {
            fc = maxF;
            b->weight[k] = 0.0f;
        } else {
            b->weight[k] = bowlWeight[k];
        }

        {
            float fa = fc - 0.5f * bowlBeat[k];
            float fb = fc + 0.5f * bowlBeat[k];
            float wa, wb;
            if (fa < 1.0f) fa = 1.0f;
            if (fb > topF) fb = topF;
            wa = twoPi * fa / (float)SR;
            wb = twoPi * fb / (float)SR;
            b->c[k][0] = cosf(wa);
            b->s[k][0] = sinf(wa);
            b->c[k][1] = cosf(wb);
            b->s[k][1] = sinf(wb);
        }
    }
    b->midi = midi;
}

static inline void bowlInit(Bowl *b, int midi)
{
    int k;

    b->gate = 1.0f - expf(-1.0f / (0.045f * (float)SR));
    for (k = 0; k < 5; ++k) {
        b->attack[k] = 1.0f - expf(-1.0f / (bowlTauAttack[k] * (float)SR));
        b->decay[k] = expf(-1.0f / (bowlTauDecay[k] * (float)SR));
        b->env[k] = 0.0f;
        b->x[k][0] = 1.0f;
        b->y[k][0] = 0.0f;
        b->x[k][1] = 0.0f;
        b->y[k][1] = 1.0f;
    }
    b->drive = 0.0f;
    b->renorm = 0u;
    bowlTune(b, midi);
    b->ready = 1;
}

static inline void bowlMix(Bowl *b, float (*bus)[2], int n, int midi, int energy, float gain)
{
    int note, speed, i;
    float g, push;

    if (!b || !bus || n <= 0) return;

    note = midi;
    if (note < 0) note = 0;
    else if (note > 127) note = 127;
    if (!b->ready) bowlInit(b, note);
    else if (b->midi != note) bowlTune(b, note);

    g = gain;
    if (!(g > 0.0f)) g = 0.0f;
    else if (g > 1.0f) g = 1.0f;

    speed = energy;
    if (speed < 0) speed = 0;
    else if (speed > 100) speed = 100;
    push = (float)speed * 0.01f;

    for (i = 0; i < n; ++i) {
        float d = b->drive;
        float d2, shape[5];
        float left = 0.0f, right = 0.0f;
        int k;

        /* Smooth stylus speed, then shape brightness with polynomials. */
        d += (push - d) * b->gate;
        if (d < 1.0e-6f) d = 0.0f;
        b->drive = d;

        d2 = d * d;
        shape[0] = d * (1.55f - 0.55f * d);
        shape[1] = d2 * (1.30f - 0.30f * d);
        shape[2] = d2 * d * (1.20f - 0.20f * d);
        shape[3] = d2 * d2 * (1.15f - 0.15f * d);
        shape[4] = d2 * d2 * d * (1.12f - 0.12f * d);

        for (k = 0; k < 5; ++k) {
            const float c0 = b->c[k][0], s0 = b->s[k][0];
            const float c1 = b->c[k][1], s1 = b->s[k][1];
            const float xa = b->x[k][0], ya = b->y[k][0];
            const float xb = b->x[k][1], yb = b->y[k][1];
            const float nxa = xa * c0 - ya * s0;
            const float nya = xa * s0 + ya * c0;
            const float nxb = xb * c1 - yb * s1;
            const float nyb = xb * s1 + yb * c1;
            const float target = BOWL_LEVEL * b->weight[k] * shape[k];
            float e = b->env[k];

            b->x[k][0] = nxa;
            b->y[k][0] = nya;
            b->x[k][1] = nxb;
            b->y[k][1] = nyb;

            if (target > e) {
                e += (target - e) * b->attack[k];
            } else {
                e *= b->decay[k];
                if (e < 1.0e-8f) e = 0.0f;
            }
            b->env[k] = e;

            left += e * (nxa * bowlPan[k][0] + nxb * bowlPan[k][1]);
            right += e * (nxa * bowlPan[k][2] + nxb * bowlPan[k][3]);
        }

        if (left > BOWL_CEIL) left = BOWL_CEIL;
        else if (left < -BOWL_CEIL) left = -BOWL_CEIL;
        if (right > BOWL_CEIL) right = BOWL_CEIL;
        else if (right < -BOWL_CEIL) right = -BOWL_CEIL;

        bus[i][0] += left * g;
        bus[i][1] += right * g;

        /* Keep coupled-form oscillators on the unit circle; no sqrt needed. */
        if (++b->renorm >= 512u) {
            b->renorm = 0u;
            for (k = 0; k < 5; ++k) {
                int p;
                for (p = 0; p < 2; ++p) {
                    const float ox = b->x[k][p];
                    const float oy = b->y[k][p];
                    const float fix = 1.5f - 0.5f * (ox * ox + oy * oy);
                    b->x[k][p] = ox * fix;
                    b->y[k][p] = oy * fix;
                }
            }
        }
    }
}

#endif
