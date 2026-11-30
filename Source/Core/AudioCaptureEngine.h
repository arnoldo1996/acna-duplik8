#pragma once

#include "DspUtils.h"

#include <array>
#include <atomic>

namespace duplik8
{

/**
    One captured sustain layer. Audio is recorded on the audio thread and then
    looped by the sustain engine. The UI only reads the peak/transient maps.
*/
class AudioCaptureEngine
{
public:
    enum class State : int { empty = 0, recording = 1, ready = 2 };

    static constexpr int numDisplayPeaks = 96;

    void prepare (double sampleRate, double maximumSeconds = 8.0);
    void reset();

    void startCapture (double seconds, bool overdub = false);
    void stopCapture();
    void processInput (const juce::AudioBuffer<float>& input, int numSamples);
    void clear();

    bool isReady() const noexcept { return state.load (std::memory_order_relaxed) == (int) State::ready; }
    bool isRecording() const noexcept { return state.load (std::memory_order_relaxed) == (int) State::recording; }
    int getStateCode() const noexcept { return state.load (std::memory_order_relaxed); }

    int getLengthSamples() const noexcept { return length.load (std::memory_order_relaxed); }
    int getCapacitySamples() const noexcept { return capacity; }
    double getLengthSeconds() const noexcept;
    float getProgress() const noexcept;

    const juce::AudioBuffer<float>& getBuffer() const noexcept { return buffer; }

    std::array<float, numDisplayPeaks> getPeaks() const;
    std::array<float, numDisplayPeaks> getTransientMap() const;

    juce::String getStateText() const;

private:
    void finishCapture();
    void rebuildDisplayMaps();

    juce::AudioBuffer<float> buffer;
    int capacity = 0;
    std::atomic<int> length { 0 };
    int writePosition = 0;
    int targetLength = 0;
    bool overdubMode = false;
    std::atomic<int> state { (int) State::empty };
    double sampleRate = 48000.0;

    std::array<float, numDisplayPeaks> peaks {};
    std::array<float, numDisplayPeaks> transients {};
    mutable juce::SpinLock mapLock;
};

} // namespace duplik8
