#pragma once
#include <juce_dsp/juce_dsp.h>
using Audio = juce::AudioBuffer<float>;

// N cortes del inicio de la palabra al tempo del host y después la palabra entera.
struct StutterEngine
{
    static Audio process (const Audio& in, double sr, double bpm, int repeats, int rate, float fadeMs, float pan, float output)
    {
        const int divisions[] = { 2, 4, 8, 16, 32, 64 };
        const int slice = juce::jmax (16, juce::roundToInt (sr * 240.0 / juce::jmax (20.0, bpm) / divisions[rate]));
        const int len = in.getNumSamples(), edge = juce::jmin (slice / 4, (int) (0.002 * sr) + 1);
        const int fadeIn = juce::jlimit (edge, slice / 2, (int) (fadeMs * 0.001 * sr));
        Audio out (2, slice * repeats + len);
        out.clear();
        for (int c = 0; c < 2; ++c)
        {
            for (int r = 0; r < repeats; ++r)
            {
                const int n = juce::jmin (slice, len), at = r * slice;
                out.copyFrom (c, at, in, c, 0, n);
                out.applyGainRamp (c, at, juce::jmin (fadeIn, n), 0.0f, 1.0f);
                const int tail = juce::jmin (edge, n);
                out.applyGainRamp (c, at + n - tail, tail, 1.0f, 0.0f);
            }
            out.copyFrom (c, slice * repeats, in, c, 0, len);
            const float balance = c == 0 ? juce::jmin (1.0f, 1.0f - pan) : juce::jmin (1.0f, 1.0f + pan);
            out.applyGain (c, 0, out.getNumSamples(), output * balance);
        }
        return out;
    }
};
