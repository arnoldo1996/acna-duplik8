#pragma once

#include "DspUtils.h"
#include "PitchTracker.h"

#include <array>

namespace duplik8
{

struct SpectrumSnapshot
{
    static constexpr int numDisplayBins = 512;
    static constexpr int numWaveformPoints = 256;
    static constexpr int numHarmonicBins = 32;

    std::array<float, numDisplayBins> spectrum {};
    std::array<float, numWaveformPoints> waveform {};
    std::array<float, numHarmonicBins> harmonics {};
    float fundamental = 0.0f;
    float confidence = 0.0f;
    float rms = 0.0f;
    float peak = 0.0f;
    float centroid = 0.0f;
    int harmonicCount = 0;
    juce::String note;
    juce::uint64 frame = 0;
};

/** Real-time spectrum, waveform and harmonic snapshot for the interface. */
class SpectralAnalyzer
{
public:
    void prepare (double sampleRate);
    void reset();

    void processBlock (const float* mono, int numSamples, float pitchHz, float pitchConfidence);
    void getSnapshot (SpectrumSnapshot& destination) const;

    float getRms() const noexcept { return currentRms.load (std::memory_order_relaxed); }
    float getPeak() const noexcept { return currentPeak.load (std::memory_order_relaxed); }

private:
    void analyseFrame();

    static constexpr int waveformSize = SpectrumSnapshot::numWaveformPoints;

    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { fftSize, juce::dsp::WindowingFunction<float>::hann, true };

    std::array<float, fftSize> history {};
    std::array<float, fftSize * 2> fftData {};
    std::array<float, numBins> magnitudes {};
    std::array<float, numBins> smoothed {};

    int writePosition = 0;
    int samplesSinceAnalysis = hopSize;
    juce::uint64 frameCounter = 0;
    double sampleRate = 48000.0;

    float pitch = 0.0f;
    float confidence = 0.0f;

    std::atomic<float> currentRms { 0.0f };
    std::atomic<float> currentPeak { 0.0f };

    mutable juce::SpinLock snapshotLock;
    SpectrumSnapshot snapshot;
};

} // namespace duplik8
