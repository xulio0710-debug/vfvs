#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace vfcs
{
namespace colours
{
    const juce::Colour background { 0xff020b10 }, panel { 0xff08202a }, cyan { 0xff2ff3ee },
                       border { 0xff3fbfc4 }, text { 0xffe6fbfc };
}

juce::Font font (float height, bool bold = true);
void drawGlowPanel (juce::Graphics&, juce::Rectangle<float>, float corner, float glow = 0.18f);

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (19.0f, false); }
};
}
