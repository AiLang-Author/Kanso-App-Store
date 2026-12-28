// JUCE's own classes for settings and saved state, without those that host plug-ins or
// show windows.

#pragma once

#include "../juce_gui_basics/juce_gui_basics.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <juce_audio_processors/utilities/juce_AAXClientExtensions.h>
#include <juce_audio_processors/utilities/juce_VST2ClientExtensions.h>
#include <juce_audio_processors/utilities/juce_VST3ClientExtensions.h>
#include <juce_audio_processors/format_types/juce_ARACommon.h>
#include <juce_audio_processors/utilities/juce_ExtensionsVisitor.h>
#include <juce_audio_processors/processors/juce_AudioProcessorParameter.h>
#include <juce_audio_processors/processors/juce_HostedAudioProcessorParameter.h>

namespace juce
{
class AudioProcessorEditor : public Component
{
};
struct HostProvidedContextMenu
{
};
} // namespace juce

#include <juce_audio_processors/processors/juce_AudioProcessorListener.h>
#include <juce_audio_processors/processors/juce_AudioProcessorParameterGroup.h>
#include <juce_audio_processors/processors/juce_AudioProcessor.h>
#include <juce_audio_processors/utilities/juce_AudioProcessorParameterWithID.h>
#include <juce_audio_processors/utilities/juce_RangedAudioParameter.h>
#include <juce_audio_processors/utilities/juce_AudioParameterFloat.h>
#include <juce_audio_processors/utilities/juce_AudioParameterInt.h>
#include <juce_audio_processors/utilities/juce_AudioParameterBool.h>
#include <juce_audio_processors/utilities/juce_AudioParameterChoice.h>
#include <juce_audio_processors/utilities/juce_ParameterAttachments.h>
#include <juce_audio_processors/utilities/juce_AudioProcessorValueTreeState.h>
