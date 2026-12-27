#pragma once
#include "StutterEngine.h"

struct ModulationEngine
{
    static void process (Audio& b, double sr, int algo, float rate, float depth, float width, float mix)
    {
        struct Voice { float baseMs, swingMs, phase, rateScale, side; };
        const std::vector<Voice> voices =
            algo == 0 ? std::vector<Voice> { { 2.5f, 2.2f, 0.0f, 1.0f, 0 } }
          : algo == 1 ? std::vector<Voice> { { 2.0f, 1.6f, 0.0f, 1.0f, 0 }, { 8.0f, 3.0f, 2.1f, 0.71f, -1 }, { 14.0f, 4.0f, 4.2f, 1.37f, 1 } }
          : algo == 2 ? std::vector<Voice> { { 12.0f, 3.0f, 0.0f, 1.0f, -1 }, { 18.0f, 3.5f, 2.1f, 0.83f, 0 }, { 25.0f, 4.0f, 4.2f, 1.19f, 1 } }
                      : std::vector<Voice> { { 23.0f, 2.0f, 0.0f, 0.37f, -1 }, { 37.0f, 2.6f, 2.4f, 0.53f, 1 } };
        const float feedback = algo == 0 ? 0.65f : algo == 1 ? 0.3f : 0.0f;
        const int len = b.getNumSamples();
        for (int c = 0; c < 2; ++c)
        {
            std::vector<float> line ((size_t) len, 0.0f);
            const float channelPhase = c == 1 ? width * juce::MathConstants<float>::halfPi : 0.0f;
            float fed = 0.0f;
            for (int i = 0; i < len; ++i)
            {
                const float dry = b.getSample (c, i);
                line[(size_t) i] = dry + fed * feedback;
                float wet = 0.0f, total = 0.0f, first = 0.0f;
                for (auto& v : voices)
                {
                    const float lfo = std::sin ((float) (juce::MathConstants<double>::twoPi * rate * v.rateScale * i / sr)
                                                + v.phase + channelPhase);
                    const double at = i - (v.baseMs + v.swingMs * depth * lfo) * 0.001 * sr;
                    float s = 0.0f;
                    if (at >= 0.0)
                    {
                        const int k = (int) at;
                        const float f = (float) (at - k);
                        s = line[(size_t) k] * (1.0f - f) + line[(size_t) juce::jmin (i, k + 1)] * f;
                    }
                    if (total <= 0.0f) first = s;
                    const float gain = 1.0f + (c == 0 ? -v.side : v.side) * width * 0.8f;
                    wet += s * gain; total += 1.0f;
                }
                fed = first;
                wet /= total;
                const float effected = (dry + wet) * (algo >= 2 ? 0.65f : 0.55f);
                b.setSample (c, i, dry + (effected - dry) * mix);
            }
        }
    }
};
