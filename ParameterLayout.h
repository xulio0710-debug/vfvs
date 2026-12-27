#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace vfcs
{
// Los IDs son parte del formato de guardado: no renombrarlos nunca.
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
}
