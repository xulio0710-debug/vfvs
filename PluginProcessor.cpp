#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters/ParameterLayout.h"
#include "DSP/Renderer.h"
#include "Export/AudioExporter.h"

VFCSProcessor::VFCSProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VFCS", vfcs::createParameterLayout()) {}

bool VFCSProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (out == stereo && (in == stereo || in == mono)) || (out == mono && in == mono);
}

// La señal pasa intacta salvo durante PLAY WORD y PREVIEW. Los efectos procesan la selección.
void VFCSProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    if (getTotalNumInputChannels() == 1 && getTotalNumOutputChannels() == 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());

    capture.process (buffer);

    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto bpm = pos->getBpm()) hostBpm.store (*bpm);
            if (auto sig = pos->getTimeSignature()) { sigNum.store (sig->numerator); sigDen.store (sig->denominator); }
        }
}

juce::AudioBuffer<float> VFCSProcessor::render()
{
    auto word = capture.selection();
    if (word.getNumSamples() == 0) return word;
    return renderChain (word, capture.sampleRate(), hostBpm.load(), apvts);
}

void VFCSProcessor::playWord() { capture.play (capture.selection(), capture.selectionStart()); }
void VFCSProcessor::preview()  { capture.play (render(), -1); }

juce::File VFCSProcessor::exportToFile (juce::File target)
{
    if (target == juce::File())
        target = AudioExporter::folder().getNonexistentChildFile (
            "VFCS_" + juce::Time::getCurrentTime().formatted ("%Y%m%d_%H%M%S"), ".wav", false);
    const int bits = (int) apvts.state.getProperty ("bits", 24);
    return AudioExporter::write (render(), capture.sampleRate(), bits, target) ? target : juce::File();
}

juce::StringArray VFCSProcessor::presetNames()
{
    return { "Default", "Clean Vocal", "Hard Stutter", "Tape Vocal", "Analog Crush",
             "Telephone Vocal", "Wide Doubler", "Flangus Motion", "Dark Glitch" };
}

void VFCSProcessor::applyPreset (int index)
{
    auto set = [this] (const char* id, float value)
    { auto* p = apvts.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (value)); };

    for (auto* p : getParameters()) p->setValueNotifyingHost (p->getDefaultValue());
    if (index == 0) return;
    for (auto id : { "stutterOn", "tapeOn", "distOn", "phoneOn", "modOn", "verbOn" }) set (id, 0);

    switch (index)
    {
        case 2: set ("stutterOn", 1); set ("stutterRepeats", 8); set ("stutterRate", 3); break;
        case 3: set ("tapeOn", 1); set ("tapeCurve", 1); set ("tapeTime", 800); break;
        case 4: set ("distOn", 1); set ("distDrive", 70); break;
        case 5: set ("phoneOn", 1); set ("phoneLowCut", 400); set ("phoneHighCut", 3400); break;
        case 6: set ("modOn", 1); set ("modAlgo", 3); break;
        case 7: set ("modOn", 1); set ("modAlgo", 1); set ("modDepth", 80); break;
        case 8: set ("stutterOn", 1); set ("tapeOn", 1); set ("distOn", 1); set ("distTone", 25);
                set ("verbOn", 1); set ("verbMix", 60); break;
        default: break;
    }
}

// El proyecto de FL guarda parámetros, ajustes y la toma (FLAC 24 bits).
void VFCSProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.removeProperty ("take", nullptr);
    {
        const juce::ScopedLock lock (capture.resizeLock);
        const int n = capture.length();
        if (n > 0 && ! capture.isRecording())
        {
            juce::MemoryBlock flac;
            auto stream = std::make_unique<juce::MemoryOutputStream> (flac, false);
            std::unique_ptr<juce::AudioFormatWriter> writer (juce::FlacAudioFormat().createWriterFor (
                stream.get(), capture.sampleRate(), 2, 24, {}, 0));
            if (writer != nullptr)
            {
                stream.release();
                const float* channels[] = { capture.data (0), capture.data (1) };
                writer->writeFromFloatArrays (channels, 2, n);
                writer.reset();
                state.setProperty ("take", flac.toBase64Encoding(), nullptr);
                state.setProperty ("selStart", capture.selectionStart() / capture.sampleRate(), nullptr);
                state.setProperty ("selEnd", capture.selectionEnd() / capture.sampleRate(), nullptr);
            }
        }
    }
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void VFCSProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);
    const auto encoded = state.getProperty ("take").toString();
    state.removeProperty ("take", nullptr);
    apvts.replaceState (state);
    capture.maxSeconds = (double) state.getProperty ("maxSeconds", 12.0);

    juce::MemoryBlock flac;
    if (encoded.isEmpty() || ! flac.fromBase64Encoding (encoded)) return;
    std::unique_ptr<juce::AudioFormatReader> reader (
        juce::FlacAudioFormat().createReaderFor (new juce::MemoryInputStream (flac, false), true));
    if (reader == nullptr) return;
    juce::AudioBuffer<float> audio (2, (int) reader->lengthInSamples);
    reader->read (&audio, 0, audio.getNumSamples(), 0, true, true);
    capture.load (audio, reader->sampleRate);
    capture.setSelection (juce::roundToInt ((double) state.getProperty ("selStart") * capture.sampleRate()),
                          juce::roundToInt ((double) state.getProperty ("selEnd") * capture.sampleRate()));
}

juce::AudioProcessorEditor* VFCSProcessor::createEditor() { return new VFCSEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VFCSProcessor(); }
