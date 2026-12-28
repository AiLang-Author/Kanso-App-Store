// The parts of JUCE's juce_graphics that are only numbers: points, rectangles, colours.

#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

namespace juce
{
class Image;
class Graphics;
class PathStrokeType;
}

#include <juce_graphics/geometry/juce_AffineTransform.h>
#include <juce_graphics/geometry/juce_Point.h>
#include <juce_graphics/geometry/juce_Line.h>
#include <juce_graphics/geometry/juce_Rectangle.h>
#include <juce_graphics/placement/juce_Justification.h>
#include <juce_graphics/geometry/juce_Path.h>
#include <juce_graphics/geometry/juce_PathIterator.h>
#include <juce_graphics/geometry/juce_PathStrokeType.h>
#include <juce_graphics/colour/juce_PixelFormats.h>
#include <juce_graphics/colour/juce_Colour.h>
#include <juce_graphics/colour/juce_Colours.h>
