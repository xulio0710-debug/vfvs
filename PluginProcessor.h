#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "DSP/CaptureEngine.h"

class VFCSProcessor : public juce::AudioProcessor
{
public:
    VFCSProcessor();

    void prepareToPlay (double sampleRate, int) override { capture.prepare (sampleRate); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "VFCS"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    CaptureEngine capture;

    juce::AudioBuffer<float> render(); // selección + efectos
    void playWord();
    void preview();
    juce::File exportToFile (juce::File target = {}); // vacío: Documentos/VFCS/Exports
    void applyPreset (int index);
    static juce::StringArray presetNames();
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<int> sigNum { 4 }, sigDen { 4 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VFCSProcessor)
};
