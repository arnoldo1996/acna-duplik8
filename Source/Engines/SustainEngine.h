#pragma once

#include "Core/CaptureManager8.h"
#include "Core/DspUtils.h"
#include "Plugin/Parameters.h"

#include <atomic>
#include <vector>

namespace duplik8
{

/**
    ENGINE B - SUSTAIN

    Eight capture slots, each with a granular reader and a harmonic additive
    layer. The additive layer analyses the captured loop (fundamental plus
    Goertzel partials) so a held fragment can be rebuilt as an evolving
    harmonic drone rather than a looping sample.
*/
class SustainEngine
{
public:
    void prepare (double sampleRate, int maximumBlockSize);
    void reset();

    void process (CaptureManager8& captures,
                  juce::AudioBuffer<float>& output,
                  int numSamples,
                  const params::SustainParams& sustainParams,
                  bool freeze,
                  const juce::AudioBuffer<float>* liveInput = nullptr,
                  bool liveInputActive = false,
                  float liveInputLevel = 0.0f);

    void getSlotEnvelopes (std::array<float, params::numSlots>& destination) const;
    float getSlotEnvelope (int slot) const noexcept;
    int getActiveGrainCount() const noexcept { return activeGrains.load (std::memory_order_relaxed); }
    float getSlotFrequency (int slot) const noexcept;

private:
    static constexpr int maxGrainsPerSlot = 16;
    static constexpr int additivePartials = 24;

    struct Grain
    {
        bool active = false;
        double position = 0.0;
        double rate = 1.0;
        int length = 0;
        int age = 0;
        float panL = 0.7071f;
        float panR = 0.7071f;
        float amplitude = 0.0f;
    };

    struct SlotVoice
    {
        std::array<Grain, maxGrainsPerSlot> grains {};
        double spawnAccumulator = 0.0;
        double motionPhase = 0.0;
        double sequencePhase = 0.0;
        float envelope = 0.0f;
        int lastLength = 0;
        bool wasReady = false;
        bool profileValid = false;
        float profileFrequency = 0.0f;
        std::array<float, additivePartials> profileAmplitudes {};
        std::array<float, additivePartials> smoothedAmplitudes {};
        std::array<float, additivePartials> phases {};
        std::array<float, 96> transientMap {};
        double profileTimer = 0.0;
        float pan = 0.0f;
    };

    void analyseSlot (int slotIndex, const AudioCaptureEngine& capture,
                      const params::SustainParams& p, const params::SlotParams& slot);
    void spawnGrain (SlotVoice& voice, const AudioCaptureEngine& capture,
                     const params::SustainParams& p, const params::SlotParams& slot,
                     int slotIndex);
    void resetVoice (SlotVoice& voice);

    juce::uint32 nextRandom() noexcept;
    float randomBipolar() noexcept;

    std::array<SlotVoice, params::numSlots> voices {};
    std::array<std::atomic<float>, params::numSlots> slotEnvelopes {};
    std::array<std::atomic<float>, params::numSlots> slotFrequencies {};
    std::atomic<int> activeGrains { 0 };

    std::array<Grain, 8> liveGrains {};
    juce::AudioBuffer<float> liveHistory;
    int liveWritePosition = 0;
    double liveSpawnAccumulator = 0.0;
    double liveMotionPhase = 0.0;

    std::array<float, 4096> analysisWindow {};
    std::array<float, 4096> analysisScratch {};
    std::array<double, 4096> difference {};
    std::array<double, 4096> cumulative {};

    double sampleRate = 48000.0;
    juce::uint32 randomState = 0x9e3779b9u;
    int maximumBlock = 512;
};

} // namespace duplik8
