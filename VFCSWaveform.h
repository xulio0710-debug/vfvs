#pragma once
#include "../DSP/CaptureEngine.h"
#include "VFCSLookAndFeel.h"

class VFCSWaveform : public juce::Component
{
public:
    explicit VFCSWaveform (CaptureEngine& e) : engine (e) {}
    void refresh();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    int sampleAt (float x) const;
    float xFor (int sample) const;

    CaptureEngine& engine;
    std::vector<juce::Range<float>> peaks;
    int viewStart = 0, viewLength = 0, knownLength = -1, anchor = 0;
};
