#pragma once
#include "StutterEngine.h"

struct DistortionEngine
{
    static void process (Audio& b, double sr, float drive, float tone, float mix, int mode, int factor)
    {
        const Audio dry (b);
        const int len = b.getNumSamples();
        juce::dsp::Oversampling<float> os (2, (size_t) factor,
            juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        os.initProcessing ((size_t) len + 4096);
        const int latency = juce::roundToInt (os.getLatencyInSamples());
        Audio work (2, len + latency);
        work.clear();
        for (int c = 0; c < 2; ++c) work.copyFrom (c, 0, b, c, 0, len);

        juce::dsp::AudioBlock<float> block (work);
        auto up = os.processSamplesUp (block);
        const float g = 1.0f + drive * (mode == 2 ? 30.0f : 14.0f);
        const float release = std::exp (-1.0f / (float) (0.05 * sr * (1 << factor)));
        for (size_t c = 0; c < up.getNumChannels(); ++c)
        {
            auto* d = up.getChannelPointer (c);
            float env = 0.0f;
            for (size_t i = 0; i < up.getNumSamples(); ++i)
            {
                const float x = d[i] * g;
                if (mode == 0)      d[i] = x / std::sqrt (1.0f + x * x);                 // Soft
                else if (mode == 1)                                                       // Analog: asimétrica + compresión
                {
                    env = juce::jmax (std::abs (x), env * release);
                    d[i] = (std::tanh (x / (1.0f + 0.15f * env) + 0.35f) - std::tanh (0.35f));
                }
                else                d[i] = juce::jlimit (-0.7f, 0.7f, x * 1.5f);          // Hard
            }
        }
        os.processSamplesDown (block);

        const float cutoff = (float) juce::jmin (0.45 * sr, 900.0 * std::pow (22.0, (double) tone));
        const float a = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * cutoff / (float) sr);
        float inPower = 0.0f, outPower = 0.0f;
        for (int c = 0; c < 2; ++c)
        {
            float lp = 0.0f, x1 = 0.0f, y1 = 0.0f;
            for (int i = 0; i < len; ++i)
            {
                lp += a * (work.getSample (c, i + latency) - lp);
                const float y = lp - x1 + 0.995f * y1; // quita la componente continua
                x1 = lp; y1 = y;
                b.setSample (c, i, y);
            }
            inPower += dry.getRMSLevel (c, 0, len);
            outPower += b.getRMSLevel (c, 0, len);
        }
        const float comp = outPower > 1.0e-6f ? juce::jmin (4.0f, inPower / outPower) : 1.0f;
        b.applyGain (comp * mix);
        for (int c = 0; c < 2; ++c) b.addFrom (c, 0, dry, c, 0, len, 1.0f - mix);
    }
};
