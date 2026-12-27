#include "ParameterLayout.h"

namespace vfcs
{
using APF = juce::AudioParameterFloat;
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
using Text = std::function<juce::String (float, int)>;

static void addFloat (Layout& l, const char* id, const char* name,
                      juce::NormalisableRange<float> range, float def, Text text)
{
    l.add (std::make_unique<APF> (juce::ParameterID { id, 1 }, name, range, def,
                                  juce::AudioParameterFloatAttributes().withStringFromValueFunction (text)));
}

static juce::NormalisableRange<float> skewed (float lo, float hi, float centre)
{
    juce::NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

Layout createParameterLayout()
{
    Layout l;
    const Text pct = [] (float v, int) { return juce::String (juce::roundToInt (v)) + "%"; };
    const Text ms  = [] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; };
    const Text hz  = [] (float v, int) { return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz"
                                                             : juce::String (v / 1000.0f, 1) + " kHz"; };

    auto toggle = [&l] (const char* id, const char* name)
    { l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, true)); };

    auto choice = [&l] (const char* id, const char* name, juce::StringArray items, int def)
    { l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def)); };

    auto percent = [&] (const char* id, const char* name, float def)
    { addFloat (l, id, name, { 0.0f, 100.0f }, def, pct); };

    toggle ("stutterOn", "Stutter On");
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "stutterRepeats", 1 }, "Stutter Repeats", 1, 32, 4));
    choice ("stutterRate", "Stutter Rate", { "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" }, 4);
    addFloat (l, "stutterFade", "Stutter Fade In", { 0.0f, 100.0f }, 0.0f, ms);
    addFloat (l, "stutterPan", "Stutter Pan", { -100.0f, 100.0f }, 0.0f, pct);
    addFloat (l, "stutterOutput", "Stutter Output", { 0.0f, 100.0f }, 100.0f, pct);

    toggle ("tapeOn", "Tape Stop On");
    addFloat (l, "tapeTime", "Tape Stop Time", skewed (50.0f, 4000.0f, 500.0f), 500.0f, ms);
    percent ("tapeSpeed", "Tape Stop Speed", 100.0f);
    choice ("tapeCurve", "Tape Stop Curve", { "Smooth", "Tape", "Vinyl" }, 0);
    percent ("tapeMix", "Tape Stop Mix", 100.0f);

    toggle ("distOn", "Distortion On");
    percent ("distDrive", "Distortion Drive", 50.0f);
    percent ("distTone", "Distortion Tone", 50.0f);
    percent ("distMix", "Distortion Mix", 100.0f);
    choice ("distMode", "Distortion Mode", { "Soft", "Analog", "Hard" }, 1);

    toggle ("phoneOn", "Phone On");
    addFloat (l, "phoneLowCut", "Phone Low Cut", skewed (20.0f, 2000.0f, 300.0f), 100.0f, hz);
    addFloat (l, "phoneHighCut", "Phone High Cut", skewed (1000.0f, 20000.0f, 5000.0f), 8000.0f, hz);
    percent ("phoneReso", "Phone Resonance", 50.0f);
    percent ("phoneMix", "Phone Mix", 100.0f);

    toggle ("modOn", "Modulation On");
    choice ("modAlgo", "Modulation Algorithm", { "Flanger", "Flangus", "Chorus", "Doubler" }, 1);
    addFloat (l, "modRate", "Modulation Rate", skewed (0.05f, 10.0f, 1.0f), 0.5f,
              [] (float v, int) { return juce::String (v, 2) + " Hz"; });
    percent ("modDepth", "Modulation Depth", 60.0f);
    percent ("modWidth", "Modulation Width", 100.0f);
    percent ("modMix", "Modulation Mix", 100.0f);

    toggle ("verbOn", "Backverb On");
    percent ("verbSize", "Backverb Size", 50.0f);
    addFloat (l, "verbDecay", "Backverb Decay", skewed (0.1f, 10.0f, 1.2f), 1.2f,
              [] (float v, int) { return juce::String (v, 1) + " s"; });
    percent ("verbTone", "Backverb Tone", 50.0f);
    percent ("verbMix", "Backverb Mix", 100.0f);
    return l;
}
}
