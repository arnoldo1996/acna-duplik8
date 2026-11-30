#pragma once

#include "Plugin/Parameters.h"

#include <array>
#include <atomic>

namespace duplik8
{

/**
    Generates every modulation source at block rate and sums the active routes
    into normalised destination offsets. Engines apply those offsets with their
    own parameter ranges.
*/
class ModulationEngine
{
public:
    void prepare (double sampleRate);
    void reset();

    void processBlock (const params::ModParams& modParams,
                       float inputPeak,
                       double bpm,
                       int numSamples,
                       const std::array<float, params::numSlots>& slotEnvelopes);

    float getSourceValue (int sourceIndex) const noexcept;
    float getDestinationValue (int destIndex) const noexcept;
    float getLfoDisplay (int lfoIndex) const noexcept;
    int getSequencerStep (int seqIndex) const noexcept;

    juce::uint32 nextRandom() noexcept;

private:
    struct LfoState
    {
        double phase = 0.0;
        float sampleHold = 0.0f;
        float smoothTarget = 0.0f;
        float smoothValue = 0.0f;
        bool initialised = false;
    };

    struct JitterState
    {
        double phase = 0.0;
        float target = 0.0f;
        float value = 0.0f;
    };

    struct SeqState
    {
        double phase = 0.0;
        int step = 0;
        int patternSteps = 0;
        int patternMode = -1;
        float target = 0.0f;
        float value = 0.0f;
        std::array<float, 16> pattern {};
        bool patternReady = false;
    };

    static float shapeLfo (int shape, double phase) noexcept;
    void rebuildPattern (SeqState& state, const params::SeqParams& p, int index);

    double sampleRate = 48000.0;
    std::array<LfoState, 4> lfos {};
    std::array<JitterState, 2> jitters {};
    std::array<SeqState, 2> sequencers {};
    float envelope = 0.0f;
    float randomValue = 0.0f;
    double randomPhase = 0.0;
    juce::uint32 randomState = 0x51f15eedu;

    std::array<std::atomic<float>, params::numModSources> sourceValues {};
    std::array<std::atomic<float>, params::numModDests> destinationValues {};
    std::array<std::atomic<float>, 4> lfoDisplay {};
    std::array<std::atomic<int>, 2> seqStep {};
};

} // namespace duplik8
