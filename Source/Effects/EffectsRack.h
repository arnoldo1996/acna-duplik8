#pragma once

#include "Core/DspUtils.h"
#include "Plugin/Parameters.h"

#include <array>
#include <atomic>

namespace duplik8
{

/** Character and space: filter, drive, feedback delay, reverb, width, dynamics. */
class EffectsRack
{
public:
    void prepare (double sampleRate, int maximumBlockSize);
    void reset();

    void process (juce::AudioBuffer<float>& buffer,
                  int numSamples,
                  const params::FxParams& fxParams,
                  const std::array<float, params::numModDests>& modulation);

    float getGainReductionDb() const noexcept { return gainReduction.load (std::memory_order_relaxed); }

private:
    void processFilter (juce::AudioBuffer<float>& buffer, int numSamples, float cutoff, float resonance,
                        float drive, int type);
    void processDrive (juce::AudioBuffer<float>& buffer, int numSamples, float amount, int type);
    void processFeedback (juce::AudioBuffer<float>& buffer, int numSamples, float amount, float delayMs, float damp);
    void processSpace (juce::AudioBuffer<float>& buffer, int numSamples, float size, float damp,
                       bool freeze, float mix, float modulationAmount);
    void processWidth (juce::AudioBuffer<float>& buffer, int numSamples, float width, float midSide);
    void processDynamics (juce::AudioBuffer<float>& buffer, int numSamples, float amount, float transient);

    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::Reverb reverb;

    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> wetBuffer;
    juce::AudioBuffer<float> feedbackDelay;
    int feedbackWritePosition = 0;
    float feedbackTone[2] { 0.0f, 0.0f };

    float compressorEnvelope[2] { 0.0f, 0.0f };
    float fastEnvelope[2] { 0.0f, 0.0f };
    float slowEnvelope[2] { 0.0f, 0.0f };

    double sampleRate = 48000.0;
    int maximumBlock = 512;
    double reverbModPhase = 0.0;
    std::atomic<float> gainReduction { 0.0f };
};

} // namespace duplik8
