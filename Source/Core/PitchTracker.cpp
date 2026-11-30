#include "PitchTracker.h"

namespace duplik8
{

void PitchTracker::prepare (double newSampleRate)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    reset();
}

void PitchTracker::reset()
{
    history.fill (0.0f);
    window.fill (0.0f);
    difference.fill (0.0);
    cumulative.fill (0.0);
    writePosition = 0;
    totalSamples = 0;
    frequency = 0.0f;
    rawFrequency = 0.0f;
    confidence = 0.0f;
    lowConfidenceFrames = 0;
}

void PitchTracker::pushBlock (const float* mono, int numSamples)
{
    if (mono == nullptr || numSamples <= 0)
        return;

    for (int i = 0; i < numSamples; ++i)
    {
        history[(size_t) writePosition] = mono[i];
        writePosition = (writePosition + 1) % historySize;
    }

    totalSamples = juce::jmin (totalSamples + numSamples, historySize);
}

float PitchTracker::sampleAt (int samplesFromNewest) const noexcept
{
    auto index = writePosition - 1 - samplesFromNewest;

    while (index < 0)
        index += historySize;

    return history[(size_t) (index % historySize)];
}

void PitchTracker::analyse (int rangeIndex)
{
    setRange (rangeIndex);

    const auto bass = range == 0;
    const auto windowSize = bass ? 2048 : 1024;

    if (totalSamples < windowSize)
        return;

    // Chronological window.
    for (int i = 0; i < windowSize; ++i)
        window[(size_t) i] = sampleAt (windowSize - 1 - i);

    // Remove DC and check for signal.
    double mean = 0.0;

    for (int i = 0; i < windowSize; ++i)
        mean += (double) window[(size_t) i];

    mean /= (double) windowSize;

    double energy = 0.0;

    for (int i = 0; i < windowSize; ++i)
    {
        const auto value = (double) window[(size_t) i] - mean;
        window[(size_t) i] = (float) value;
        energy += value * value;
    }

    const auto rms = std::sqrt (energy / (double) windowSize);

    if (rms < 2.0e-5)
    {
        confidence *= 0.7f;
        ++lowConfidenceFrames;

        if (lowConfidenceFrames > 8)
        {
            frequency = 0.0f;
            rawFrequency = 0.0f;
            confidence = 0.0f;
        }

        return;
    }

    const auto minimumHz = bass ? 30.0 : 65.0;
    const auto maximumHz = bass ? 420.0 : 1700.0;

    const auto lagMin = juce::jmax (2, (int) std::floor (sampleRate / maximumHz));
    const auto lagMax = juce::jmin (windowSize - 8, (int) std::ceil (sampleRate / minimumHz));
    const auto comparisonLength = windowSize - lagMax;

    if (comparisonLength < 64)
        return;

    difference[0] = 0.0;

    for (int lag = 1; lag <= lagMax; ++lag)
    {
        double sum = 0.0;

        for (int i = 0; i < comparisonLength; ++i)
        {
            const auto delta = (double) window[(size_t) i] - (double) window[(size_t) (i + lag)];
            sum += delta * delta;
        }

        difference[(size_t) lag] = sum;
    }

    // Cumulative mean normalised difference.
    cumulative[0] = 1.0;
    double running = 0.0;

    for (int lag = 1; lag <= lagMax; ++lag)
    {
        running += difference[(size_t) lag];
        cumulative[(size_t) lag] = running > 1.0e-12
                                       ? difference[(size_t) lag] * (double) lag / running
                                       : 1.0;
    }

    int bestLag = -1;
    double bestValue = 10.0;

    for (int lag = lagMin; lag <= lagMax; ++lag)
    {
        const auto value = cumulative[(size_t) lag];

        if (value < 0.18)
        {
            // Walk to the local minimum of this dip.
            auto localBest = lag;
            auto localValue = value;

            while (localBest + 1 <= lagMax
                   && cumulative[(size_t) (localBest + 1)] < localValue)
            {
                ++localBest;
                localValue = cumulative[(size_t) localBest];
            }

            bestLag = localBest;
            bestValue = localValue;
            break;
        }

        if (value < bestValue)
        {
            bestValue = value;
            bestLag = lag;
        }
    }

    if (bestLag <= 0 || bestValue > 0.55)
    {
        confidence *= 0.8f;
        ++lowConfidenceFrames;

        if (lowConfidenceFrames > 6)
        {
            frequency = 0.0f;
            rawFrequency = 0.0f;
            confidence = 0.0f;
        }

        return;
    }

    // Parabolic refinement around the chosen lag.
    double refinedLag = (double) bestLag;

    if (bestLag > 1 && bestLag < lagMax)
    {
        const auto previous = cumulative[(size_t) (bestLag - 1)];
        const auto current = cumulative[(size_t) bestLag];
        const auto next = cumulative[(size_t) (bestLag + 1)];
        const auto denominator = previous - 2.0 * current + next;

        if (std::abs (denominator) > 1.0e-12)
        {
            const auto offset = 0.5 * (previous - next) / denominator;
            refinedLag += juce::jlimit (-0.5, 0.5, offset);
        }
    }

    const auto detected = (float) (sampleRate / juce::jmax (1.0, refinedLag));
    const auto detectedConfidence = (float) juce::jlimit (0.0, 1.0, 1.0 - bestValue);

    rawFrequency = detected;

    if (detectedConfidence > 0.4f)
    {
        if (frequency <= 0.0f)
            frequency = detected;
        else
            frequency += (detected - frequency) * 0.35f;

        confidence = confidence <= 0.0f ? detectedConfidence
                                        : confidence + (detectedConfidence - confidence) * 0.45f;
        lowConfidenceFrames = 0;
    }
    else
    {
        confidence *= 0.85f;
        ++lowConfidenceFrames;
    }

    if (frequency > 0.0f && std::abs (frequency - detected) / frequency > 0.35f)
        frequency += (detected - frequency) * 0.12f;

    if (lowConfidenceFrames > 12)
    {
        frequency = 0.0f;
        confidence = 0.0f;
    }
}

} // namespace duplik8
