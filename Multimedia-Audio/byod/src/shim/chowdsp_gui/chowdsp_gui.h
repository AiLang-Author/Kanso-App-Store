// The two window classes of chowdsp that the pedals name.

#pragma once

#include "../juce_audio_processors/juce_audio_processors.h"

#include <chowdsp_core/chowdsp_core.h>

namespace chowdsp
{
class HostContextProvider;

namespace compressor
{
// Keeps the peaks of the last blocks, for the curve in the Level Detective.
class LevelDetectorVisualizer
{
public:
    static constexpr int kPeaks = 256;

    double secondsToVisualize = 2.0;

    void setBufferSize (int blocks) { perPeak = std::max (1, blocks / kPeaks); }
    void setSamplesPerBlock (int) {}

    void pushChannel (int channel, nonstd::span<const float> samples)
    {
        Channel& to = channels[(size_t) channel];
        for (const float sample : samples)
            to.peak = std::max (to.peak, std::abs (sample));
        if (++to.count < perPeak)
            return;
        to.peaks[(size_t) (to.next.load() % kPeaks)] = to.peak;
        to.next++;
        to.peak = 0.0f;
        to.count = 0;
    }

    // The peak that many steps ago.
    float peakAt (int channel, int ago) const
    {
        const Channel& from = channels[(size_t) channel];
        return from.peaks[(size_t) ((from.next.load() + 2 * kPeaks - 1 - ago) % kPeaks)];
    }

private:
    struct Channel
    {
        std::array<std::atomic<float>, kPeaks> peaks {};
        std::atomic<int> next { 0 };
        float peak = 0.0f;
        int count = 0;
    };

    std::array<Channel, 2> channels;
    int perPeak = 1;
};
} // namespace compressor
} // namespace chowdsp
