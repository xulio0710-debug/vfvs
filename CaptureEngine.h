#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

// Grabación y reproducción de clips. El hilo de audio no reserva memoria ni espera bloqueos.
class CaptureEngine
{
public:
    static constexpr double capacitySeconds = 60.0;

    void prepare (double sampleRate);
    void process (juce::AudioBuffer<float>&) noexcept;

    void toggleCapture() noexcept { captureRequest = true; }
    void play (juce::AudioBuffer<float> audio, int waveformOffset); // offset -1: sin cursor
    void stop() noexcept { stopRequest = true; }
    void load (const juce::AudioBuffer<float>&, double sourceRate);

    bool isRecording() const noexcept { return recording.load(); }
    bool isPlaying() const noexcept   { return playing.load(); }
    int playingKind() const noexcept  { return offset.load() < 0 ? 2 : 1; }
    int playPosition() const noexcept { return offset.load() < 0 ? -1 : offset.load() + position.load(); }
    int length() const noexcept       { return recorded.load (std::memory_order_acquire); }
    double sampleRate() const noexcept { return rate; }
    const float* data (int channel) const noexcept { return take.getReadPointer (channel); }
    juce::AudioBuffer<float> selection() const;

    void setSelection (int start, int end) noexcept;
    int selectionStart() const noexcept { return selStart.load(); }
    int selectionEnd() const noexcept   { return selEnd.load(); }

    std::atomic<double> maxSeconds { 12.0 };
    juce::CriticalSection resizeLock; // nunca se usa en process()

private:
    void finishRecording() noexcept;

    juce::AudioBuffer<float> take, clip;
    juce::SpinLock clipLock;
    double rate = 0.0;
    std::atomic<int> recorded { 0 }, selStart { 0 }, selEnd { 0 }, position { 0 }, offset { -1 };
    std::atomic<bool> captureRequest { false }, stopRequest { false }, recording { false }, playing { false };
    int playPos = 0;
    float gain = 0.0f;
    bool stopping = false;
};
