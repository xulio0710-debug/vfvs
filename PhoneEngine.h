#pragma once
#include "StutterEngine.h"

struct PhoneEngine
{
    static void process (Audio& b, double sr, float low, float high, float reso, float mix)
    {
        using Filter = juce::dsp::StateVariableTPTFilter<float>;
        using Type = juce::dsp::StateVariableTPTFilterType;
        Filter hp, hp2, lp, lp2, bp;
        const float top = (float) (0.45 * sr);
        auto setup = [&] (Filter& f, Type type, float freq, float q)
        {
            f.prepare ({ sr, (juce::uint32) b.getNumSamples(), 2 });
            f.setType (type);
            f.setCutoffFrequency (juce::jmin (top, freq));
            f.setResonance (q);
        };
        setup (hp, Type::highpass, low, 0.707f + reso * 2.0f); setup (hp2, Type::highpass, low, 0.707f);
        setup (lp, Type::lowpass, high, 0.707f + reso * 2.0f); setup (lp2, Type::lowpass, high, 0.707f);
        setup (bp, Type::bandpass, std::sqrt (juce::jmax (300.0f, low) * juce::jmin (3400.0f, high)), 1.0f + reso * 4.0f);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const float dry = b.getSample (c, i);
                float v = lp2.processSample (c, lp.processSample (c, hp2.processSample (c, hp.processSample (c, dry))));
                v += reso * bp.processSample (c, v);
                v = std::tanh (2.0f * v) * 0.6f; // saturación de auricular
                b.setSample (c, i, dry + (v - dry) * mix);
            }
    }
};
