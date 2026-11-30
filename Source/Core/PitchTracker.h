#pragma once

#include "DspUtils.h"

#include <array>

namespace duplik8
{

/**
    YIN-style monophonic pitch tracker with a smoothed output.

    It is deliberately conservative: the reconstruct engine would rather keep a
    stable fundamental than chase every transient in a polyphonic signal.
*/
class PitchTracker
{
public:
    void prepare (double sampleRate);
    void reset();

    /** Append a mono block. Analysis is triggered separately so the caller can
        throttle it to its own control rate. */
    void pushBlock (const float* mono, int numSamples);

    /** Runs a YIN analysis over the most recent window. */
    void analyse (int rangeIndex);

    float getFrequency() const noexcept { return frequency; }
    float getRawFrequency() const noexcept { return rawFrequency; }
    float getConfidence() const noexcept { return confidence; }
    bool hasPitch() const noexcept { return frequency > 0.0f && confidence > 0.25f; }

    void setRange (int rangeIndex) noexcept { range = juce::jlimit (0, 1, rangeIndex); }

private:
    static constexpr int historySize = 4096;
    static constexpr int maxWindow = 2048;

    float sampleAt (int samplesFromNewest) const noexcept;

    std::array<float, historySize> history {};
    std::array<float, maxWindow> window {};
    std::array<double, maxWindow> difference {};
    std::array<double, maxWindow> cumulative {};
    int writePosition = 0;
    int totalSamples = 0;
    int range = 1;
    double sampleRate = 48000.0;

    float frequency = 0.0f;
    float rawFrequency = 0.0f;
    float confidence = 0.0f;
    int lowConfidenceFrames = 0;
};

} // namespace duplik8
