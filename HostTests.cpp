#include "PluginProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>

static int failures = 0;
static void check (bool ok, const char* name)
{
    std::cout << (ok ? "PASS  " : "FAIL  ") << name << '\n';
    if (! ok) ++failures;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    VFCSProcessor a, b;

    check (a.getParameters().size() == 32, "32 parametros");

    auto* drive = a.apvts.getParameter ("distDrive");
    drive->setValueNotifyingHost (0.8f);
    a.apvts.getParameter ("modAlgo")->setValueNotifyingHost (1.0f);
    juce::MemoryBlock state;
    a.getStateInformation (state);
    b.setStateInformation (state.getData(), (int) state.getSize());
    check (std::abs (b.apvts.getParameter ("distDrive")->getValue() - 0.8f) < 0.001f, "estado: drive restaurado");
    check (b.apvts.getParameter ("modAlgo")->getCurrentValueAsText() == "Doubler", "estado: algoritmo restaurado");

    a.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buffer (2, 512), original;
    juce::Random r (1);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < 512; ++i)
            buffer.setSample (c, i, r.nextFloat() - 0.5f);
    original.makeCopyOf (buffer);
    juce::MidiBuffer midi;
    a.processBlock (buffer, midi);
    bool same = true;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < 512; ++i)
            same = same && juce::exactlyEqual (buffer.getSample (c, i), original.getSample (c, i));
    check (same, "audio intacto (passthrough)");

    // Captura y PLAY WORD
    auto fill = [] (juce::AudioBuffer<float>& buf, float l, float right)
    { juce::FloatVectorOperations::fill (buf.getWritePointer (0), l, buf.getNumSamples());
      juce::FloatVectorOperations::fill (buf.getWritePointer (1), right, buf.getNumSamples()); };
    auto& cap = a.capture;
    cap.toggleCapture();
    for (int i = 0; i < 10; ++i) { fill (buffer, 0.25f, -0.5f); a.processBlock (buffer, midi); }
    cap.toggleCapture();
    buffer.clear(); a.processBlock (buffer, midi);
    check (! cap.isRecording() && cap.length() == 5120, "captura: inicio, parada y duracion");
    check (juce::exactlyEqual (cap.data (0)[100], 0.25f) && juce::exactlyEqual (cap.data (1)[100], -0.5f), "captura: estereo conservado");
    a.prepareToPlay (48000.0, 512);
    check (cap.length() == 5120, "captura: se conserva al repreparar");
    cap.setSelection (1000, 3000);
    a.playWord();
    buffer.clear(); a.processBlock (buffer, midi);
    check (std::abs (buffer.getSample (0, 400) - 0.25f) < 0.001f, "play word: suena la seleccion");
    for (int i = 0; i < 5; ++i) { buffer.clear(); a.processBlock (buffer, midi); }
    check (! cap.isPlaying() && juce::exactlyEqual (buffer.getMagnitude (0, 512), 0.0f), "play word: termina solo");
    cap.toggleCapture();
    for (int i = 0; i < 1200; ++i) { buffer.clear(); a.processBlock (buffer, midi); }
    check (! cap.isRecording() && cap.length() == 576000, "captura: limite de 12 s");
    cap.toggleCapture();
    for (int i = 0; i < 40; ++i) { for (int n = 0; n < 512; ++n) { buffer.setSample (0, n, 0.6f * std::sin (0.05f * (float) n) * (float) (i % 7) / 7.0f); buffer.setSample (1, n, buffer.getSample (0, n)); } a.processBlock (buffer, midi); }
    cap.toggleCapture();
    buffer.clear(); a.processBlock (buffer, midi);
    cap.setSelection (4000, 9000);

    // Efectos, exportación y estado
    a.hostBpm = 120.0;
    a.applyPreset (1);
    const auto clean = a.render();
    check (clean.getNumSamples() == 5000, "preset limpio: solo la seleccion");
    auto differs = [] (const juce::AudioBuffer<float>& x, const juce::AudioBuffer<float>& y)
    { for (int i = 0; i < juce::jmin (x.getNumSamples(), y.getNumSamples()); ++i)
          if (std::abs (x.getSample (0, i) - y.getSample (0, i)) > 0.001f) return true;
      return x.getNumSamples() != y.getNumSamples(); };
    auto set = [&a] (const char* id, float v) { auto* p = a.apvts.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    auto finite = [] (const juce::AudioBuffer<float>& x)
    { for (int c = 0; c < 2; ++c) for (int i = 0; i < x.getNumSamples(); ++i) if (! std::isfinite (x.getSample (c, i))) return false;
      return x.getMagnitude (0, x.getNumSamples()) <= 1.0f; };
    for (auto id : { "stutterOn", "tapeOn", "distOn", "phoneOn", "modOn", "verbOn" })
    {
        a.applyPreset (1); set (id, 1);
        const auto out = a.render();
        check (finite (out) && differs (out, clean), id);
    }
    a.applyPreset (1); set ("stutterOn", 1);
    check (a.render().getNumSamples() == 4 * 3000 + 5000, "stutter: 4 repeticiones 1/32 a 120 BPM");
    a.applyPreset (1); set ("distOn", 1);
    std::vector<juce::AudioBuffer<float>> modes;
    for (int i = 0; i < 3; ++i) { set ("distMode", (float) i); modes.push_back (a.render()); }
    check (differs (modes[0], modes[1]) && differs (modes[1], modes[2]), "distorsion: 3 modos distintos");
    a.applyPreset (1); set ("modOn", 1); modes.clear();
    for (int i = 0; i < 4; ++i) { set ("modAlgo", (float) i); modes.push_back (a.render()); }
    check (differs (modes[0], modes[1]) && differs (modes[1], modes[2]) && differs (modes[2], modes[3]), "modulacion: 4 algoritmos distintos");
    a.applyPreset (1); set ("verbOn", 1);
    const auto verb = a.render();
    const int lead = verb.getNumSamples() - 5000;
    check (std::abs (lead - 57600) <= 2 && verb.getMagnitude (0, lead) > 0.01f
           && std::abs (verb.getSample (0, lead + 100) - clean.getSample (0, 100)) < 0.001f, "backverb: sube antes y la voz intacta");

    a.applyPreset (0);
    for (int bits : { 24, 32 })
    {
        a.apvts.state.setProperty ("bits", bits, nullptr);
        juce::TemporaryFile temp (".wav");
        const auto file = a.exportToFile (temp.getFile());
        std::unique_ptr<juce::AudioFormatReader> reader (juce::WavAudioFormat().createReaderFor (file.createInputStream().release(), true));
        check (reader != nullptr && (int) reader->bitsPerSample == bits && juce::exactlyEqual (reader->sampleRate, 48000.0)
               && reader->lengthInSamples == a.render().getNumSamples(), "export WAV valido");
    }
    juce::MemoryBlock saved;
    a.getStateInformation (saved);
    b.setStateInformation (saved.getData(), (int) saved.getSize());
    check (b.capture.length() == a.capture.length() && b.capture.selectionStart() == 4000, "proyecto: toma y seleccion restauradas");
    b.prepareToPlay (44100.0, 512);
    check (std::abs (b.capture.length() - a.capture.length() * 441 / 480) <= 2, "cambio de frecuencia: toma conservada");

    if (argc > 1) // captura de la interfaz a PNG
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (a.createEditor());
        drive->setValueNotifyingHost (0.5f);
        a.apvts.getParameter ("modAlgo")->setValueNotifyingHost (1.0f / 3.0f);
        ed->setSize (1274, 1234);
        auto image = ed->createComponentSnapshot (ed->getLocalBounds());
        juce::File file (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        file.deleteFile();
        juce::FileOutputStream out (file);
        check (out.openedOk() && juce::PNGImageFormat().writeImageToStream (image, out), "captura de interfaz");
    }
    return failures == 0 ? 0 : 1;
}
