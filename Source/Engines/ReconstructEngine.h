#pragma once

#include "Core/DspUtils.h"
#include "Plugin/Parameters.h"

#include <atomic>
#include <vector>

namespace duplik8
{

/**
    ENGINE A - RECONSTRUCT

    A YIN-tracked fundamental drives a 64-partial additive bank. Every partial
    takes its amplitude from the live spectrum at the (optionally formant
    shifted) frequency, then the harmonic lab shapes the result: emphasis,
    odd/even balance, density, spectral compression, fundamental boost, root
    isolation and waveshaping.
*/
class ReconstructEngine
{
public:
    void prepare (double sampleRate, int maximumBlockSize);
    void reset();

    /** Writes the fully reconstructed additive signal. The dry/reconstruct
        morph is applied by the processor so the matrix can tap either side. */
    void process (const juce::AudioBuffer<float>& input,
                  juce::AudioBuffer<float>& additiveOutput,
                  int numSamples,
                  const params::ReconstructParams& reconstructParams,
                  float pitchHz,
                  float pitchConfidence);

    float getCurrentFrequency() const noexcept { return currentFrequency.load (std::memory_order_relaxed); }
    void getHarmonicDisplay (std::array<float, 32>& destination) const;

private:
    struct ChannelState
    {
        std::array<float, fftSize> history {};
        int writePosition = 0;
        int historyFilled = 0;
        std::array<float, maxHarmonics> phase {};
        std::array<float, maxHarmonics> amplitude {};
        std::array<float, maxHarmonics> target {};
    };

    void analyseChannel (int channel, const params::ReconstructParams& p, float fundamental);
    void renderSamples (juce::AudioBuffer<float>& output, int startSample, int numSamples,
                        float fundamental, const params::ReconstructParams& p);
    void updateOrbitPhase (const params::ReconstructParams& p);

    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { fftSize, juce::dsp::WindowingFunction<float>::hann, true };
    std::array<float, fftSize> frame {};
    std::array<float, fftSize * 2> fftData {};
    std::array<float, numBins> magnitudes {};

    std::vector<ChannelState> channels;
    std::vector<float> fundamentalRamp;
    double sampleRate = 48000.0;
    int samplesSinceAnalysis = 0;
    float smoothedFundamental = 0.0f;
    float ampSmoothing = 0.01f;
    double orbitPhase = 0.0;
    std::atomic<float> currentFrequency { 0.0f };
    mutable juce::SpinLock displayLock;
    std::array<float, 32> harmonicDisplay {};
    std::array<float, maxHarmonics> harmonicRatio {};
};

} // namespace duplik8
