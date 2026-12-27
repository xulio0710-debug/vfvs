#pragma once
#include "StutterEngine.h"

// Reverb al revés: sube ANTES de que entre la frase. La voz queda intacta.
struct BackverbEngine
{
    static Audio process (const Audio& word, double sr, float size, float decay, float tone, float mix)
    {
        const int len = word.getNumSamples(), tail = (int) (decay * sr);
        Audio wet (2, len + tail);
        wet.clear();
        for (int c = 0; c < 2; ++c)
        {
            wet.copyFrom (c, 0, word, c, 0, len);
            wet.reverse (c, 0, len);
        }
        juce::Reverb reverb;
        reverb.setSampleRate (sr);
        reverb.setParameters ({ 0.3f + 0.69f * size, 1.0f - tone, 1.0f, 0.0f, 1.0f, 0.0f });
        reverb.processStereo (wet.getWritePointer (0), wet.getWritePointer (1), wet.getNumSamples());

        // Solo la cola: lo que, invertido, cae justo antes de la voz
        const int from = juce::jmin (len, (int) (0.08 * sr));
        Audio swell (2, tail);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < tail; ++i)
                swell.setSample (c, tail - 1 - i, wet.getSample (c, from + i)
                                  * std::pow (10.0f, -2.0f * (float) i / (float) tail));
        const float peak = swell.getMagnitude (0, tail);
        if (peak > 1.0e-6f) swell.applyGain (word.getMagnitude (0, len) * 0.8f * mix / peak);
        const int edge = juce::jmin (tail, (int) (0.005 * sr));
        swell.applyGainRamp (0, edge, 0.0f, 1.0f);
        swell.applyGainRamp (tail - edge, edge, 1.0f, 0.0f);

        Audio out (2, tail + len);
        for (int c = 0; c < 2; ++c)
        {
            out.copyFrom (c, 0, swell, c, 0, tail);
            out.copyFrom (c, tail, word, c, 0, len);
        }
        return out;
    }
};
