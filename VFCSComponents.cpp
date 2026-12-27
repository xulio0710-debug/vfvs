#include "VFCSComponents.h"

namespace vfcs
{
Knob::Knob (APVTS& s, const juce::String& id, const juce::String& t, bool show) : title (t), showValue (show)
{
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setTextBoxStyle (show ? juce::Slider::TextBoxBelow : juce::Slider::NoTextBox, false, 100, 24);
    addAndMakeVisible (slider);
    attachment = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
    auto* p = s.getParameter (id);
    slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void Knob::paint (juce::Graphics& g)
{
    g.setColour (colours::text);
    g.setFont (font (17.0f));
    g.drawText (title, getLocalBounds().removeFromTop (22), juce::Justification::centred);
}

void Knob::resized() { slider.setBounds (getLocalBounds().withTrimmedTop (24).withTrimmedBottom (showValue ? 0 : 24)); }

Selector::Selector (APVTS& s, const juce::String& id)
{
    addItemList (s.getParameter (id)->getAllValueStrings(), 1);
    attachment = std::make_unique<APVTS::ComboBoxAttachment> (s, id, *this);
}

Toggle::Toggle (APVTS& s, const juce::String& id)
    : attachment (std::make_unique<APVTS::ButtonAttachment> (s, id, *this)) {}

AlgorithmBar::AlgorithmBar (APVTS& s, const juce::String& id)
{
    auto* p = s.getParameter (id);
    for (auto& name : p->getAllValueStrings())
    {
        auto* b = buttons.add (new juce::TextButton (name.toUpperCase()));
        const int index = buttons.size() - 1;
        b->onClick = [this, index] { attachment->setValueAsCompleteGesture ((float) index); };
        addAndMakeVisible (b);
    }
    attachment = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v)
    {
        for (int i = 0; i < buttons.size(); ++i)
            buttons[i]->setToggleState (i == juce::roundToInt (v), juce::dontSendNotification);
    });
    attachment->sendInitialUpdate();
}

void AlgorithmBar::resized()
{
    const int w = getWidth() / juce::jmax (1, buttons.size());
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setBounds (i * w, 0, w - 8, getHeight());
}
}
