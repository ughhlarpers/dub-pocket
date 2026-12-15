#ifndef WEATHER_H
#define WEATHER_H

#include <stdint.h>

#ifndef SR
#error "Define SR before including weather.h"
#endif

/* Zero-initialize with: Weather weather = {0}; */
typedef struct {
    uint32_t rng[3];
    uint32_t initialized;
    float low[3][2];
    float mix[3];
    float phase[2];
    float phaseStep[2];
    float level;
} Weather;

static inline float weatherNoise_(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return (float)((int32_t)(x >> 8) - 8388608) *
           1.1920928955078125e-7f;
}

static inline float weatherApproach_(float value, float target)
{
    const float step = 0.0009765625f; /* 1024 samples at SR 32728. */
    if(value < target) {
        value += step;
        if(value > target) value = target;
    } else if(value > target) {
        value -= step;
        if(value < target) value = target;
    }
    return value;
}

static inline float weatherWave_(float phase)
{
    float x = phase < 0.5f ? 2.0f * phase : 2.0f - 2.0f * phase;
    return x * x * (3.0f - 2.0f * x);
}

static inline float weatherCrest_(float wave)
{
    /* Narrow, smooth crest: wave is already bounded to [0, 1]. */
    return wave * wave * (1.5f - 0.5f * wave);
}

static inline void weatherRain_(Weather *w, float *left, float *right)
{
    float x = weatherNoise_(&w->rng[0]);
    w->low[0][0] += 0.12f * (x - w->low[0][0]);
    *left = 0.018f * w->low[0][0] + 0.092f * (x - w->low[0][0]);

    x = weatherNoise_(&w->rng[0]);
    w->low[0][1] += 0.12f * (x - w->low[0][1]);
    *right = 0.018f * w->low[0][1] + 0.092f * (x - w->low[0][1]);
}

static inline void weatherWind_(Weather *w, float *left, float *right)
{
    float wave = weatherWave_(w->phase[0]);
    float envelope = 0.42f + 0.58f * weatherCrest_(wave);
    float x = weatherNoise_(&w->rng[1]);
    w->low[1][0] += 0.018f * (x - w->low[1][0]);
    *left = 0.205f * envelope * (0.88f * w->low[1][0] + 0.12f * x);

    x = weatherNoise_(&w->rng[1]);
    w->low[1][1] += 0.018f * (x - w->low[1][1]);
    *right = 0.205f * envelope * (0.88f * w->low[1][1] + 0.12f * x);

    w->phase[0] += w->phaseStep[0];
    if(w->phase[0] >= 1.0f) w->phase[0] -= 1.0f;
}

static inline void weatherShore_(Weather *w, float *left, float *right)
{
    float wave = weatherWave_(w->phase[1]);
    float envelope = 0.08f + 0.92f * weatherCrest_(wave);
    float x = weatherNoise_(&w->rng[2]);
    w->low[2][0] += 0.075f * (x - w->low[2][0]);
    *left = 0.164f * envelope * (0.82f * w->low[2][0] + 0.18f * x);

    x = weatherNoise_(&w->rng[2]);
    w->low[2][1] += 0.075f * (x - w->low[2][1]);
    *right = 0.164f * envelope * (0.82f * w->low[2][1] + 0.18f * x);

    w->phase[1] += w->phaseStep[1];
    if(w->phase[1] >= 1.0f) w->phase[1] -= 1.0f;
}

/* Add weather to bus. Texture: 0 silence, 1 rain, 2 wind, 3 shore. */
static inline void weatherMix(Weather *w, float (*bus)[2], int n,
                              int texture, float gain)
{
    if(!w || !bus || n <= 0) return;

    if(!w->initialized) {
        w->rng[0] = 0x6d2b79f5u;
        w->rng[1] = 0xa511e9b3u;
        w->rng[2] = 0x63f4a7c9u;
        w->phase[0] = 0.25f;
        w->phase[1] = 0.25f;
        w->phaseStep[0] = 0.07f / (float)SR;
        w->phaseStep[1] = 0.11f / (float)SR;
        w->initialized = 1u;
    }

    if(texture < 0 || texture > 3) texture = 0;
    if(!(gain > 0.0f)) gain = 0.0f;
    if(gain > 1.0f) gain = 1.0f;

    for(int i = 0; i < n; ++i) {
        float left = 0.0f, right = 0.0f;
        float x, y;

        w->level = weatherApproach_(w->level, gain);
        w->mix[0] = weatherApproach_(w->mix[0], texture == 1 ? 1.0f : 0.0f);
        w->mix[1] = weatherApproach_(w->mix[1], texture == 2 ? 1.0f : 0.0f);
        w->mix[2] = weatherApproach_(w->mix[2], texture == 3 ? 1.0f : 0.0f);

        if(w->mix[0] != 0.0f) {
            weatherRain_(w, &x, &y);
            left += w->mix[0] * x;
            right += w->mix[0] * y;
        }
        if(w->mix[1] != 0.0f) {
            weatherWind_(w, &x, &y);
            left += w->mix[1] * x;
            right += w->mix[1] * y;
        }
        if(w->mix[2] != 0.0f) {
            weatherShore_(w, &x, &y);
            left += w->mix[2] * x;
            right += w->mix[2] * y;
        }

        bus[i][0] += w->level * left;
        bus[i][1] += w->level * right;
    }
}

#endif
