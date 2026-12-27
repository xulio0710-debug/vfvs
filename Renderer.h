#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "TapeStopEngine.h"
#include "DistortionEngine.h"
#include "PhoneEngine.h"
#include "ModulationEngine.h"
#include "BackverbEngine.h"

// PREVIEW y exportación usan esta misma función: suenan idénticos.
// Orden: Stutter > Tape Stop > Distortion > Phone > Modulation > Backverb
inline Audio renderChain (const Audio& word, double sr, double bpm, juce::AudioProcessorValueTreeState& s)
{
    auto v   = [&s] (const char* id) { return s.getRawParameterValue (id)->load(); };
    auto pc  = [&v] (const char* id) { return v (id) / 100.0f; };
    auto idx = [&v] (const char* id) { return juce::roundToInt (v (id)); };
    auto on  = [&v] (const char* id) { return v (id) > 0.5f; };

    Audio b (word);
    if (on ("stutterOn"))
        b = StutterEngine::process (b, sr, bpm, idx ("stutterRepeats"), idx ("stutterRate"),
                                    v ("stutterFade"), pc ("stutterPan"), pc ("stutterOutput"));
    if (on ("tapeOn"))
        TapeStopEngine::process (b, sr, v ("tapeTime"), pc ("tapeSpeed"), idx ("tapeCurve"), pc ("tapeMix"));

    Audio padded (2, b.getNumSamples() + (on ("modOn") ? (int) (0.06 * sr) : 0));
    padded.clear();
    for (int c = 0; c < 2; ++c) padded.copyFrom (c, 0, b, c, 0, b.getNumSamples());

    if (on ("distOn"))
        DistortionEngine::process (padded, sr, pc ("distDrive"), pc ("distTone"), pc ("distMix"), idx ("distMode"),
                                   juce::jlimit (1, 3, (int) s.state.getProperty ("oversampling", 2)));
    if (on ("phoneOn"))
        PhoneEngine::process (padded, sr, v ("phoneLowCut"), v ("phoneHighCut"), pc ("phoneReso"), pc ("phoneMix"));
    if (on ("modOn"))
        ModulationEngine::process (padded, sr, idx ("modAlgo"), v ("modRate"), pc ("modDepth"), pc ("modWidth"), pc ("modMix"));
    if (on ("verbOn"))
        padded = BackverbEngine::process (padded, sr, pc ("verbSize"), v ("verbDecay"), pc ("verbTone"), pc ("verbMix"));

    const float peak = padded.getMagnitude (0, padded.getNumSamples());
    if (peak > 0.99f) padded.applyGain (0.99f / peak); // protección contra recorte
    return padded;
}
