#include "VFCSWaveform.h"

void VFCSWaveform::refresh()
{
    const juce::ScopedLock lock (engine.resizeLock);
    const int len = engine.length();
    if (len != knownLength) // nueva toma o grabación en curso: ver todo
    {
        knownLength = len;
        viewStart = 0;
        viewLength = engine.isRecording() ? (int) (engine.maxSeconds.load() * engine.sampleRate()) : len;
        peaks.clear();
    }
    repaint();
}

int VFCSWaveform::sampleAt (float x) const
{
    const float p = juce::jlimit (0.0f, 1.0f, x / (float) getWidth());
    return viewStart + juce::roundToInt (p * (float) viewLength);
}

float VFCSWaveform::xFor (int sample) const
{
    return (float) (sample - viewStart) * (float) getWidth() / (float) juce::jmax (1, viewLength);
}

void VFCSWaveform::paint (juce::Graphics& g)
{
    const juce::ScopedLock lock (engine.resizeLock);
    const float mid = (float) getHeight() * 0.5f;
    g.setColour (vfcs::colours::cyan.withAlpha (0.4f));
    g.drawHorizontalLine ((int) mid, 0.0f, (float) getWidth());

    const int len = juce::jmin (engine.length(), juce::jmax (0, knownLength));
    if (len == 0 || viewLength <= 0)
    {
        g.setColour (vfcs::colours::text.withAlpha (0.6f));
        g.setFont (vfcs::font (19.0f, false));
        g.drawText (juce::String::fromUTF8 (engine.isRecording() ? "Grabando..." : "Pulsa CAPTURE y reproduce la voz en FL Studio"),
                    getLocalBounds().withTrimmedBottom (getHeight() / 3), juce::Justification::centred);
        return;
    }

    if (peaks.empty())
        for (int x = 0; x < getWidth(); ++x)
        {
            const int a = sampleAt ((float) x), b = juce::jmin (len, juce::jmax (a + 1, sampleAt ((float) x + 1.0f)));
            juce::Range<float> r;
            if (a < b)
                r = juce::FloatVectorOperations::findMinAndMax (engine.data (0) + a, b - a)
                        .getUnionWith (juce::FloatVectorOperations::findMinAndMax (engine.data (1) + a, b - a));
            peaks.push_back (r);
        }

    g.setColour (vfcs::colours::cyan);
    for (int x = 0; x < (int) peaks.size(); ++x)
    {
        const auto r = peaks[(size_t) x];
        g.drawVerticalLine (x, mid - juce::jlimit (-1.0f, 1.0f, r.getEnd()) * (mid - 4.0f),
                               mid - juce::jlimit (-1.0f, 1.0f, r.getStart()) * (mid - 4.0f) + 1.0f);
    }

    if (engine.isRecording())
        return;

    const float x1 = xFor (engine.selectionStart()), x2 = xFor (engine.selectionEnd());
    g.setColour (vfcs::colours::cyan.withAlpha (0.18f));
    g.fillRect (x1, 0.0f, x2 - x1, (float) getHeight());
    g.setColour (vfcs::colours::text);
    for (float x : { x1, x2 })
    {
        g.fillRect (x - 1.0f, 0.0f, 2.0f, (float) getHeight());
        g.fillRoundedRectangle (x - 5.0f, mid - 20.0f, 10.0f, 40.0f, 3.0f);
    }
    if (engine.isPlaying() && engine.playPosition() >= 0)
    {
        g.setColour (juce::Colours::orange);
        g.fillRect (xFor (engine.playPosition()), 0.0f, 2.0f, (float) getHeight());
    }
}

// Cerca de un marcador se arrastra ese marcador; en otro sitio, selección nueva.
void VFCSWaveform::mouseDown (const juce::MouseEvent& e)
{
    const float x = e.position.x;
    const float d1 = std::abs (x - xFor (engine.selectionStart())), d2 = std::abs (x - xFor (engine.selectionEnd()));
    if (juce::jmin (d1, d2) < 10.0f)
        anchor = d1 < d2 ? engine.selectionEnd() : engine.selectionStart();
    else
        anchor = sampleAt (x);
}

void VFCSWaveform::mouseDrag (const juce::MouseEvent& e)
{
    if (engine.isRecording() || e.getDistanceFromDragStart() < 2) return;
    engine.setSelection (anchor, sampleAt (e.position.x));
    repaint();
}

void VFCSWaveform::mouseDoubleClick (const juce::MouseEvent&)
{
    viewStart = 0; viewLength = knownLength;
    engine.setSelection (0, knownLength);
    peaks.clear();
    repaint();
}

void VFCSWaveform::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (engine.isRecording() || knownLength <= 0 || juce::approximatelyEqual (w.deltaY, 0.0f)) return;
    const int focus = sampleAt (e.position.x);
    const float p = e.position.x / (float) getWidth();
    viewLength = juce::jlimit (juce::jmin (getWidth(), knownLength), knownLength,
                               (int) ((float) viewLength * (w.deltaY > 0 ? 0.8f : 1.25f)));
    viewStart = juce::jlimit (0, knownLength - viewLength, focus - (int) (p * (float) viewLength));
    peaks.clear();
    repaint();
}
