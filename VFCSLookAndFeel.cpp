#include "VFCSLookAndFeel.h"

namespace vfcs
{
juce::Font font (float height, bool bold)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

void drawGlowPanel (juce::Graphics& g, juce::Rectangle<float> r, float corner, float glow)
{
    for (int i = 3; i > 0; --i)
    {
        g.setColour (colours::cyan.withAlpha (glow / (float) (i * 2)));
        g.drawRoundedRectangle (r.expanded ((float) i), corner + (float) i, 2.0f);
    }
    g.setGradientFill ({ colours::panel, r.getX(), r.getY(), colours::background, r.getX(), r.getBottom(), false });
    g.fillRoundedRectangle (r, corner);
    g.setColour (colours::border.withAlpha (0.8f));
    g.drawRoundedRectangle (r, corner, 1.6f);
}

LookAndFeel::LookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, colours::panel);
    setColour (juce::ComboBox::outlineColourId, colours::border.withAlpha (0.6f));
    setColour (juce::ComboBox::textColourId, colours::text);
    setColour (juce::ComboBox::arrowColourId, colours::text);
    setColour (juce::PopupMenu::backgroundColourId, colours::panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::border);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float start, float end, juce::Slider&)
{
    auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);

    auto arc = [&] (float to, juce::Colour col, float thickness)
    {
        juce::Path p;
        p.addCentredArc (c.x, c.y, radius - 2.0f, radius - 2.0f, 0.0f, start, to, true);
        g.setColour (col);
        g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    arc (end, juce::Colour (0xff5b7b82), 3.0f);
    arc (angle, colours::cyan.withAlpha (0.25f), 8.0f);
    arc (angle, colours::cyan, 3.5f);

    const float body = radius - 8.0f;
    g.setGradientFill ({ juce::Colour (0xff263c44), c.x, c.y - body, juce::Colour (0xff050c10), c.x, c.y + body, false });
    g.fillEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-2.0f, -body + 3.0f, 4.0f, body * 0.42f, 2.0f);
    g.setColour (colours::text);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

juce::Label* LookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = juce::LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (font (19.0f, false));
    return l;
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? colours::cyan : juce::Colour (0xff24424a));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    const float d = r.getHeight() - 5.0f;
    g.setColour (colours::text);
    g.fillEllipse (on ? r.getRight() - d - 2.5f : r.getX() + 2.5f, r.getY() + 2.5f, d, d);
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (3.0f);
    const bool lit = b.getToggleState() || (bool) b.getProperties()["primary"];
    drawGlowPanel (g, r, 9.0f, lit ? 0.6f : (over ? 0.3f : 0.08f));
    if (lit)
    {
        g.setColour (colours::cyan.withAlpha ((bool) b.getProperties()["primary"] ? 0.9f : 0.25f));
        g.fillRoundedRectangle (r, 9.0f);
    }
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (font (b.getHeight() > 40 ? 21.0f : 16.0f));
    g.setColour ((bool) b.getProperties()["primary"] ? colours::background : colours::text);
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}
}
