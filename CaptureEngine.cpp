#include "CaptureEngine.h"

static juce::AudioBuffer<float> resample (const juce::AudioBuffer<float>& in, double from, double to)
{
    const int n = (int) (in.getNumSamples() * to / from);
    juce::AudioBuffer<float> out (2, n);
    for (int c = 0; c < 2; ++c)
    {
        juce::LagrangeInterpolator interpolator;
        interpolator.process (from / to, in.getReadPointer (c), out.getWritePointer (c), n, in.getNumSamples(), 0);
    }
    return out;
}

void CaptureEngine::prepare (double newRate)
{
    const juce::ScopedLock lock (resizeLock);
    recording = false; playing = false; captureRequest = false; stopRequest = false; gain = 0.0f;

    if (juce::approximatelyEqual (newRate, rate))
    {
        if (selEnd.load() == 0) selEnd = recorded.load();
        return;
    }
    juce::AudioBuffer<float> old;
    const double oldRate = rate;
    if (recorded.load() > 0)
    {
        old.setSize (2, recorded.load());
        for (int c = 0; c < 2; ++c) old.copyFrom (c, 0, take, c, 0, old.getNumSamples());
    }
    rate = newRate;
    recorded = 0; selStart = 0; selEnd = 0;
    take.setSize (2, (int) std::ceil (capacitySeconds * rate), false, true, false);
    if (old.getNumSamples() > 0) load (old, oldRate);
}

void CaptureEngine::load (const juce::AudioBuffer<float>& source, double sourceRate)
{
    const juce::ScopedLock lock (resizeLock);
    if (rate <= 0.0) // proyecto cargado antes de prepare()
    {
        rate = sourceRate;
        take.setSize (2, (int) std::ceil (capacitySeconds * rate), false, true, false);
    }
    const auto audio = juce::approximatelyEqual (sourceRate, rate) ? source : resample (source, sourceRate, rate);
    const int n = juce::jmin (audio.getNumSamples(), take.getNumSamples());
    recorded = 0;
    for (int c = 0; c < 2; ++c) take.copyFrom (c, 0, audio, c, 0, n);
    recorded.store (n, std::memory_order_release);
    selStart = 0; selEnd = n;
}

juce::AudioBuffer<float> CaptureEngine::selection() const
{
    const juce::ScopedLock lock (resizeLock);
    const int start = selStart.load(), n = juce::jmax (0, juce::jmin (selEnd.load(), length()) - start);
    juce::AudioBuffer<float> out (2, n);
    for (int c = 0; c < 2 && n > 0; ++c) out.copyFrom (c, 0, take, c, start, n);
    return out;
}

void CaptureEngine::play (juce::AudioBuffer<float> audio, int waveformOffset)
{
    const juce::SpinLock::ScopedLockType lock (clipLock);
    std::swap (clip, audio); // el buffer anterior se libera fuera del hilo de audio
    offset = waveformOffset;
    playPos = 0; gain = 0.0f; stopping = false; position = 0;
    stopRequest = false;
    playing = clip.getNumSamples() > 0;
}

void CaptureEngine::setSelection (int start, int end) noexcept
{
    const int len = length();
    start = juce::jlimit (0, len, start);
    end = juce::jlimit (0, len, end);
    selStart = juce::jmin (start, end);
    selEnd = juce::jmax (start, end);
}

void CaptureEngine::finishRecording() noexcept
{
    recording = false;
    selStart = 0;
    selEnd = recorded.load();
}

void CaptureEngine::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int num = buffer.getNumSamples(), channels = buffer.getNumChannels();
    if (channels == 0 || take.getNumSamples() == 0) return;

    if (captureRequest.exchange (false))
    {
        if (recording.load()) finishRecording();
        else { playing = false; recorded = 0; selStart = 0; selEnd = 0; recording = true; }
    }

    if (recording.load())
    {
        const int done = recorded.load();
        const int limit = juce::jmin (take.getNumSamples(), (int) (maxSeconds.load() * rate));
        const int n = juce::jmax (0, juce::jmin (num, limit - done));
        for (int c = 0; c < 2; ++c)
            take.copyFrom (c, done, buffer, juce::jmin (c, channels - 1), 0, n);
        recorded.store (done + n, std::memory_order_release);
        if (done + n >= limit) finishRecording();
    }

    const juce::SpinLock::ScopedTryLockType lock (clipLock);
    if (! lock.isLocked() || ! playing.load()) return;
    if (stopRequest.exchange (false)) stopping = true;

    const int end = clip.getNumSamples();
    const int fade = juce::jmax (1, (int) (0.003 * rate));
    const float step = 1.0f / (float) fade;
    for (int i = 0; i < num; ++i)
    {
        const bool inside = playPos < end;
        const bool fadingOut = stopping || end - playPos <= fade;
        gain = juce::jlimit (0.0f, 1.0f, gain + (fadingOut ? -step : step));
        for (int c = 0; c < channels; ++c)
        {
            const float s = inside ? clip.getSample (juce::jmin (c, 1), playPos) : 0.0f;
            buffer.setSample (c, i, buffer.getSample (c, i) * (1.0f - gain) + s * gain);
        }
        ++playPos;
        if (fadingOut && gain <= 0.0f && (stopping || playPos >= end)) { playing = false; break; }
    }
    position = playPos;
}
