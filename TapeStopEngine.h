#pragma once
#include "StutterEngine.h"

// La velocidad de lectura cae de verdad. TIME = duración del frenado al final de la selección.
struct TapeStopEngine
{
    static void process (Audio& b, double sr, float timeMs, float depth, int curve, float mix)
    {
        const Audio dry (b);
        const int len = b.getNumSamples(), brake = juce::jmin (len, (int) (timeMs * 0.001 * sr));
        const int start = len - brake;
        double pos = start;
        for (int i = start; i < len; ++i)
        {
            const double p = (double) (i - start) / juce::jmax (1, brake - 1);
            const double shape = curve == 0 ? p * p * (3.0 - 2.0 * p) : curve == 1 ? p : std::sqrt (p);
            const int i0 = (int) pos;
            const float f = (float) (pos - i0);
            const float fadeOut = depth * juce::jlimit (0.0f, 1.0f, (float) (len - 1 - i) / (float) (0.005 * sr))
                                  + (1.0f - depth);
            for (int c = 0; c < 2; ++c)
            {
                auto s = [&] (int k) { return dry.getSample (c, juce::jlimit (0, len - 1, k)); };
                const float a = s (i0 - 1), x0 = s (i0), x1 = s (i0 + 1), x2 = s (i0 + 2); // Hermite
                const float v = x0 + 0.5f * f * (x1 - a + f * (2.0f * a - 5.0f * x0 + 4.0f * x1 - x2
                                + f * (3.0f * (x0 - x1) + x2 - a)));
                b.setSample (c, i, dry.getSample (c, i) * (1.0f - mix) + v * fadeOut * mix);
            }
            pos += 1.0 - depth * shape;
        }
    }
};
