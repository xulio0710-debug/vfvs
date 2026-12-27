#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "VFCSLookAndFeel.h"

namespace vfcs
{
using APVTS = juce::AudioProcessorValueTreeState;

class Knob : public juce::Component
{
public:
    Knob (APVTS&, const juce::String& id, const juce::String& title, bool showValue = true);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    juce::String title;
    bool showValue;
    juce::Slider slider { juce::Slider::RotaryVerticalDrag, juce::Slider::TextBoxBelow };
    std::unique_ptr<APVTS::SliderAttachment> attachment;
};

class Selector : public juce::ComboBox
{
public:
    Selector (APVTS&, const juce::String& id);
private:
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
};

class Toggle : public juce::ToggleButton
{
public:
    Toggle (APVTS&, const juce::String& id);
private:
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

class AlgorithmBar : public juce::Component
{
public:
    AlgorithmBar (APVTS&, const juce::String& id);
    void resized() override;
private:
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};
}
