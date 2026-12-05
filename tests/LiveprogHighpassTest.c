#include "../libjamesdsp/subtree/Main/libjamesdsp/jni/jamesdsp/jdsp/jdsp_header.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int failures = 0;

static void expect(int condition, const char *description)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", description);
        ++failures;
    }
}

static int load(JamesDSPLib *dsp, char *script)
{
    int result = LiveProgStringParser(dsp, script);
    if (result != 1) {
        fprintf(stderr, "High-pass compiler error: %s\n", checkErrorCode(result));
        return 0;
    }
    return 1;
}

static void check_channel(JamesDSPLib *dsp, char *script, int channel)
{
    float samples[2] = {0.0f, 0.0f};
    double tail = 0.0;
    if (!load(dsp, script)) {
        expect(0, "high-pass script must compile before processing");
        return;
    }
    dsp->tmpBuffer[0] = &samples[0];
    dsp->tmpBuffer[1] = &samples[1];
    for (int i = 0; i < 48000; ++i) {
        samples[channel] = 1.0f;
        samples[1 - channel] = 0.0f;
        LiveProgProcess(dsp, 1);
        if (!isfinite(samples[channel]) || samples[1 - channel] != 0.0f) {
            expect(0, "high-pass output must stay finite and never leak into a silent channel");
            return;
        }
        if (i == 0)
            expect(samples[channel] > 0.9f, "high-pass must preserve the initial step transient");
        if (i >= 47000)
            tail += fabs(samples[channel]);
    }
    expect(tail / 1000.0 < 1e-5, "high-pass must reject steady DC on either channel");
}

static double gain_at(JamesDSPLib *dsp, char *script, double frequency)
{
    float samples[2] = {0.0f, 0.0f};
    double input_energy = 0.0;
    double output_energy = 0.0;
    if (!load(dsp, script)) {
        expect(0, "high-pass script must compile for frequency-response measurement");
        return -1.0;
    }
    dsp->tmpBuffer[0] = &samples[0];
    dsp->tmpBuffer[1] = &samples[1];
    for (int i = 0; i < 96000; ++i) {
        double input = sin(6.283185307179586 * frequency * i / dsp->fs);
        samples[0] = (float)input;
        samples[1] = 0.0f;
        LiveProgProcess(dsp, 1);
        if (!isfinite(samples[0]) || samples[1] != 0.0f) {
            expect(0, "high-pass frequency response must be finite and channel-isolated");
            return -1.0;
        }
        if (i >= 48000) {
            input_energy += input * input;
            output_energy += (double)samples[0] * samples[0];
        }
    }
    return sqrt(output_energy / input_energy);
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "resources/assets/liveprog/highpass200Hz.eel";
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "Cannot open high-pass script: %s\n", path);
        return 1;
    }
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    rewind(file);
    if (length <= 0) {
        fclose(file);
        return 1;
    }
    char *script = (char *)malloc((size_t)length + 1);
    JamesDSPLib *dsp = (JamesDSPLib *)calloc(1, sizeof(*dsp));
    if (!script || !dsp) {
        fclose(file);
        free(script);
        free(dsp);
        return 1;
    }
    size_t read = fread(script, 1, (size_t)length, file);
    fclose(file);
    if (read != (size_t)length) {
        free(script);
        free(dsp);
        return 1;
    }
    script[read] = '\0';

    JamesDSPGlobalMemoryAllocation();
    dsp->fs = 48000.0f;
    LiveProgConstructor(dsp);
    if (!load(dsp, script)) {
        expect(0, "bundled high-pass must compile in JamesDSP's EEL engine");
    } else {
        check_channel(dsp, script, 0);
        check_channel(dsp, script, 1);
        double low_gain = gain_at(dsp, script, 5.0);
        double high_gain = gain_at(dsp, script, 1000.0);
        expect(low_gain >= 0.0 && low_gain < 0.01, "default high-pass must attenuate 5 Hz");
        expect(high_gain > 0.95 && high_gain < 1.05, "default high-pass must pass 1 kHz");
        printf("High-pass gain: 5 Hz = %.6f, 1 kHz = %.6f\n", low_gain, high_gain);
    }
    LiveProgDestructor(dsp);
    JamesDSPGlobalMemoryDeallocation();
    free(dsp);
    free(script);
    return failures == 0 ? 0 : 1;
}
