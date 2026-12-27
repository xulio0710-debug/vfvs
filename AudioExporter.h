#pragma once
#include <juce_audio_formats/juce_audio_formats.h>

struct AudioExporter
{
    static juce::File folder()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("VFCS").getChildFile ("Exports");
    }
    // bits: 24 (PCM) o 32 (float). Se escribe a un temporal para no dejar archivos a medias.
    static bool write (const juce::AudioBuffer<float>& audio, double sr, int bits, const juce::File& target)
    {
        if (audio.getNumSamples() == 0 || ! target.getParentDirectory().createDirectory()) return false;
        juce::TemporaryFile temp (target);
        {
            std::unique_ptr<juce::FileOutputStream> stream (temp.getFile().createOutputStream());
            if (stream == nullptr) return false;
            std::unique_ptr<juce::AudioFormatWriter> writer (
                juce::WavAudioFormat().createWriterFor (stream.get(), sr, 2, bits, {}, 0));
            if (writer == nullptr) return false;
            stream.release();
            if (! writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples())) return false;
        }
        return temp.overwriteTargetFileWithTemporary();
    }
};
