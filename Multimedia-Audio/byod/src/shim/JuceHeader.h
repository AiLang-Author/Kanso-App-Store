// What JUCE's build makes for a project: the modules that it uses.

#pragma once

#include "juce_audio_utils/juce_audio_utils.h"

#include <juce_dsp/juce_dsp.h>

#include <chowdsp_compressor/chowdsp_compressor.h>
#include <chowdsp_dsp_utils/chowdsp_dsp_utils.h>
#include <chowdsp_eq/chowdsp_eq.h>
#include <chowdsp_logging/chowdsp_logging.h>
#include <chowdsp_parameters/chowdsp_parameters.h>
#include <chowdsp_plugin_utils/chowdsp_plugin_utils.h>
#include <chowdsp_presets/chowdsp_presets.h>
#include <chowdsp_reverb/chowdsp_reverb.h>
#include <chowdsp_rhythm/chowdsp_rhythm.h>
#include <chowdsp_serialization/chowdsp_serialization.h>
#include <chowdsp_sources/chowdsp_sources.h>
#include <chowdsp_units/chowdsp_units.h>

#include "chowdsp_gui/chowdsp_gui.h"

#include <BinaryData.h>

#if ! DONT_SET_USING_JUCE_NAMESPACE
using namespace juce;
#endif
