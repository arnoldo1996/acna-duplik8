#include "SpectralAnalyzer.h"

namespace duplik8
{

void SpectralAnalyzer::prepare (double newSampleRate)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    reset();
}

void SpectralAnalyzer::reset()
{
    history.fill (0.0f);
    fftData.fill (0.0f);
    magnitudes.fill (0.0f);
    smoothed.fill (0.0f);
    writePosition = 0;
    samplesSinceAnalysis = hopSize;
    frameCounter = 0;
    pitch = 0.0f;
    confidence = 0.0f;

    const juce::SpinLock::ScopedLockType lock (snapshotLock);
    snapshot = {};
}

void SpectralAnalyzer::processBlock (const float* mono, int numSamples, float pitchHz, float pitchConfidence)
{
    if (mono == nullptr || numSamples <= 0)
        return;

    pitch = pitchHz;
    confidence = pitchConfidence;

    const auto rms = computeRms (mono, numSamples);
    const auto peak = computePeak (mono, numSamples);
    currentRms.store (rms, std::memory_order_relaxed);
    currentPeak.store (peak, std::memory_order_relaxed);

    // Oscilloscope snapshot: peak-decimated block.
    std::array<float, waveformSize> wave {};

    for (int i = 0; i < waveformSize; ++i)
    {
        const auto start = (int) ((int64_t) i * numSamples / waveformSize);
        const auto end = juce::jmax (start + 1, (int) ((int64_t) (i + 1) * numSamples / waveformSize));
        auto value = 0.0f;

        for (int j = start; j < end && j < numSamples; ++j)
            if (std::abs (mono[j]) > std::abs (value))
                value = mono[j];

        wave[(size_t) i] = value;
    }

    for (int i = 0; i < numSamples; ++i)
    {
        history[(size_t) writePosition] = mono[i];
        writePosition = (writePosition + 1) % fftSize;
        ++samplesSinceAnalysis;
    }

    if (samplesSinceAnalysis >= hopSize)
    {
        samplesSinceAnalysis = 0;
        analyseFrame();
    }

    const juce::SpinLock::ScopedTryLockType waveLock (snapshotLock);

    if (waveLock.isLocked())
    {
        snapshot.waveform = wave;
        snapshot.rms = rms;
        snapshot.peak = peak;
        snapshot.fundamental = pitch;
        snapshot.confidence = confidence;
        snapshot.note = noteNameForHz (pitch);
        snapshot.frame = frameCounter;
    }
}

void SpectralAnalyzer::analyseFrame()
{
    auto chronological = std::array<float, fftSize> {};

    for (int i = 0; i < fftSize; ++i)
        chronological[(size_t) i] = history[(size_t) ((writePosition + i) % fftSize)];

    std::copy (chronological.begin(), chronological.end(), fftData.begin());
    std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);

    window.multiplyWithWindowingTable (fftData.data(), fftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const auto binHz = sampleRate / (double) fftSize;
    double weighted = 0.0;
    double magnitudeSum = 0.0;

    for (int bin = 0; bin < numBins; ++bin)
    {
        const auto magnitude = fftData[(size_t) bin] * (4.0f / (float) fftSize);
        magnitudes[(size_t) bin] = magnitude;
        smoothed[(size_t) bin] = smoothed[(size_t) bin] * 0.72f + magnitude * 0.28f;
        weighted += (double) magnitude * (double) bin * binHz;
        magnitudeSum += (double) magnitude;
    }

    const auto centroid = magnitudeSum > 1.0e-9 ? weighted / magnitudeSum : 0.0;

    ++frameCounter;

    const juce::SpinLock::ScopedTryLockType specLock (snapshotLock);

    if (specLock.isLocked())
    {
        const auto displayMax = 22050.0;

        for (int i = 0; i < SpectrumSnapshot::numDisplayBins; ++i)
        {
            // Log frequency mapping from 20 Hz to Nyquist.
            const auto proportion = (double) i / (double) (SpectrumSnapshot::numDisplayBins - 1);
            const auto frequency = 20.0 * std::pow (displayMax / 20.0, proportion);
            const auto binPosition = frequency / binHz;
            const auto bin = juce::jlimit (0, numBins - 1, (int) std::round (binPosition));
            const auto linear = smoothed[(size_t) bin];
            const auto db = gainToDecibels (linear);
            snapshot.spectrum[(size_t) i] = juce::jlimit (0.0f, 1.0f, (db + 90.0f) / 90.0f);
        }

        snapshot.centroid = (float) centroid;
        snapshot.harmonicCount = 0;
        snapshot.harmonics.fill (0.0f);

        if (pitch > 20.0f && confidence > 0.2f)
        {
            for (int harmonic = 1; harmonic <= SpectrumSnapshot::numHarmonicBins; ++harmonic)
            {
                const auto frequency = pitch * (float) harmonic;

                if (frequency >= sampleRate * 0.48)
                    break;

                const auto position = frequency / (float) binHz;
                const auto bin = juce::jlimit (1, numBins - 2, (int) std::round (position));
                auto localMax = 0.0f;

                for (int offset = -2; offset <= 2; ++offset)
                    localMax = juce::jmax (localMax, smoothed[(size_t) (bin + offset)]);

                snapshot.harmonics[(size_t) (harmonic - 1)] = localMax;
                ++snapshot.harmonicCount;
            }
        }
    }
}

void SpectralAnalyzer::getSnapshot (SpectrumSnapshot& destination) const
{
    const juce::SpinLock::ScopedLockType lock (snapshotLock);
    destination = snapshot;
}

} // namespace duplik8
