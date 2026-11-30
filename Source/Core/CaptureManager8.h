#pragma once

#include "AudioCaptureEngine.h"
#include "Plugin/Parameters.h"

#include <array>
#include <atomic>

namespace duplik8
{

/** Eight independently addressable sustain slots and their capture logic. */
class CaptureManager8
{
public:
    void prepare (double sampleRate);
    void reset();

    void process (const juce::AudioBuffer<float>& input,
                  const juce::AudioBuffer<float>& sidechain,
                  int numSamples,
                  const params::CaptureParams& captureParams);

    void requestCapture (int slotIndex, bool overdub = false);
    void requestClear (int slotIndex);
    void requestClearAll();

    AudioCaptureEngine& getSlot (int slotIndex) noexcept;
    const AudioCaptureEngine& getSlot (int slotIndex) const noexcept;

    int getReadyCount() const;
    int getLastTriggeredSlot() const noexcept { return lastTriggered.load (std::memory_order_relaxed); }
    bool consumeTriggerEvent (int& slotIndex);
    float getInputLevel() const noexcept { return inputLevel.load (std::memory_order_relaxed); }
    bool isFrozen() const noexcept { return frozen.load (std::memory_order_relaxed); }

private:
    std::array<AudioCaptureEngine, params::numSlots> slots;
    std::array<std::atomic<int>, params::numSlots> captureRequests {};
    std::array<std::atomic<bool>, params::numSlots> clearRequests {};
    std::atomic<bool> clearAllRequest { false };
    std::atomic<bool> frozen { false };
    std::atomic<float> inputLevel { 0.0f };
    std::atomic<int> lastTriggered { -1 };
    std::atomic<int> triggerSerial { 0 };
    int consumedSerial = 0;

    double sampleRate = 48000.0;
    bool armed = true;
    bool prepared = false;

    int chooseTargetSlot (int selected, bool autoAdvance) const;
};

} // namespace duplik8
