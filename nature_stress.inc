#include <assert.h>
#include <math.h>
#include <string.h>

static void natureStress(void)
{
    enum { BLOCK = 256, WEATHER_BLOCKS = 1024, BOWL_BLOCKS = 1024 };
    static float bus[BLOCK][2];
    static const float pressure[] = {
        0.0f, .1f, .25f, .5f, .8f, .9f, 1.0f
    };
    Weather weather = {0};
    Bowl bowl = {0};
    Bowl silentBowl = {0};
    float weatherPeak = 0.0f, bowlPeak = 0.0f;
    int weatherStereo = 0, bowlStereo = 0;

    memset(bus, 0, sizeof(bus));
    bowlMix(&silentBowl, bus, BLOCK, 69, 0, 1.0f);
    for(int i = 0; i < BLOCK; ++i)
        assert(bus[i][0] == 0.0f && bus[i][1] == 0.0f);

    for(int block = 0; block < WEATHER_BLOCKS; ++block) {
        int phase = block % 256;
        int texture = (block / 16) % 4;
        float gain = phase < 128 ? (float)phase / 127.0f
                                 : (float)(255 - phase) / 127.0f;
        if(block % 97 == 0) gain = pressure[(block / 97) % 7];

        memset(bus, 0, sizeof(bus));
        weatherMix(&weather, bus, BLOCK, texture, gain);
        assert(weather.level >= 0.0f && weather.level <= 1.0f);
        for(int i = 0; i < BLOCK; ++i) {
            float left = bus[i][0], right = bus[i][1];
            assert(isfinite(left) && isfinite(right));
            if(fabsf(left) > weatherPeak) weatherPeak = fabsf(left);
            if(fabsf(right) > weatherPeak) weatherPeak = fabsf(right);
            if(fabsf(left - right) > 1.0e-5f) weatherStereo = 1;
        }
    }
    assert(weatherPeak < 0.6f && weatherStereo);

    for(int block = 0; block < 8; ++block) {
        memset(bus, 0, sizeof(bus));
        weatherMix(&weather, bus, BLOCK, 0, 0.0f);
        for(int i = 0; i < BLOCK; ++i)
            assert(bus[i][0] == 0.0f && bus[i][1] == 0.0f);
    }

    for(int block = 0; block < BOWL_BLOCKS; ++block) {
        int midi = block % 128;
        int energy = block % 101;
        float gain = (float)(block % 129) / 128.0f;
        if(block % 127 == 0) {
            midi = block % 254 == 0 ? -1000 : 1000;
            energy = block % 254 == 0 ? -1000 : 1000;
            gain = pressure[(block / 127) % 7];
        }

        memset(bus, 0, sizeof(bus));
        bowlMix(&bowl, bus, BLOCK, midi, energy, gain);
        assert(bowl.midi >= 0 && bowl.midi <= 127);
        assert(bowl.drive >= 0.0f && bowl.drive <= 1.0f);
        for(int i = 0; i < BLOCK; ++i) {
            float left = bus[i][0], right = bus[i][1];
            assert(isfinite(left) && isfinite(right));
            assert(fabsf(left) <= BOWL_CEIL && fabsf(right) <= BOWL_CEIL);
            if(fabsf(left) > bowlPeak) bowlPeak = fabsf(left);
            if(fabsf(right) > bowlPeak) bowlPeak = fabsf(right);
            if(fabsf(left - right) > 1.0e-6f) bowlStereo = 1;
        }
    }

    memset(bus, 0, sizeof(bus));
    bowlMix(&bowl, bus, BLOCK, 69, 100, 1.0f);
    for(int i = 0; i < BLOCK; ++i) {
        if(fabsf(bus[i][0]) > bowlPeak) bowlPeak = fabsf(bus[i][0]);
        if(fabsf(bus[i][1]) > bowlPeak) bowlPeak = fabsf(bus[i][1]);
    }
    for(int block = 0; block < 8 * (SR / BLOCK); ++block) {
        memset(bus, 0, sizeof(bus));
        bowlMix(&bowl, bus, BLOCK, 69, 100, 1.0f);
        for(int i = 0; i < BLOCK; ++i) {
            float left = bus[i][0], right = bus[i][1];
            assert(isfinite(left) && isfinite(right));
            assert(fabsf(left) <= BOWL_CEIL && fabsf(right) <= BOWL_CEIL);
            if(fabsf(left) > bowlPeak) bowlPeak = fabsf(left);
            if(fabsf(right) > bowlPeak) bowlPeak = fabsf(right);
            if(fabsf(left - right) > 1.0e-6f) bowlStereo = 1;
        }
    }
    for(int block = 0; block < 20 * (SR / BLOCK); ++block) {
        memset(bus, 0, sizeof(bus));
        bowlMix(&bowl, bus, BLOCK, 69, 0, 1.0f);
        for(int i = 0; i < BLOCK; ++i) {
            float left = bus[i][0], right = bus[i][1];
            assert(isfinite(left) && isfinite(right));
            assert(fabsf(left) <= BOWL_CEIL && fabsf(right) <= BOWL_CEIL);
            if(fabsf(left) > bowlPeak) bowlPeak = fabsf(left);
            if(fabsf(right) > bowlPeak) bowlPeak = fabsf(right);
        }
    }

    assert(bowlPeak > 0.01f && bowlStereo);
    for(int i = 0; i < 5; ++i) assert(bowl.env[i] < 0.001f);
}
