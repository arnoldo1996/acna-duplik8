#include "AudioCaptureEngine.h"

namespace duplik8
{

void AudioCaptureEngine::prepare (double newSampleRate, double maximumSeconds)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    capacity = juce::jmax (1024, (int) std::round (sampleRate * maximumSeconds));
    buffer.setSize (2, capacity, false, true, false);
    buffer.clear();
    reset();
}

void AudioCaptureEngine::reset()
{
    state.store ((int) State::empty, std::memory_order_relaxed);
    length.store (0, std::memory_order_relaxed);
    writePosition = 0;
    targetLength = 0;
    overdubMode = false;
    buffer.clear();

    const juce::SpinLock::ScopedLockType lock (mapLock);
    peaks.fill (0.0f);
    transients.fill (0.0f);
}

void AudioCaptureEngine::startCapture (double seconds, bool overdub)
{
    if (capacity <= 0)
        return;

    overdubMode = overdub && isReady();
    const auto requested = (int) std::round (juce::jmax (0.05, seconds) * sampleRate);

    if (overdubMode)
    {
        targetLength = juce::jlimit (256, length.load (std::memory_order_relaxed), requested);
        // Overdub records across the existing loop from the beginning.
        writePosition = 0;
    }
    else
    {
        targetLength = juce::jlimit (256, capacity, requested);
        length.store (0, std::memory_order_relaxed);
        writePosition = 0;
        buffer.clear();
    }

    state.store ((int) State::recording, std::memory_order_relaxed);
}

void AudioCaptureEngine::stopCapture()
{
    if (isRecording())
        finishCapture();
}

void AudioCaptureEngine::processInput (const juce::AudioBuffer<float>& input, int numSamples)
{
    if (! isRecording() || numSamples <= 0)
        return;

    const auto inputChannels = input.getNumChannels();

    if (inputChannels <= 0)
        return;

    for (int i = 0; i < numSamples; ++i)
    {
        for (int channel = 0; channel < 2; ++channel)
        {
            const auto sourceChannel = juce::jmin (channel, inputChannels - 1);
            const auto sample = input.getSample (sourceChannel, i);

            if (overdubMode)
                buffer.setSample (channel, writePosition, buffer.getSample (channel, writePosition) + sample * 0.75f);
            else
                buffer.setSample (channel, writePosition, sample);
        }

        ++writePosition;

        if (writePosition >= targetLength)
        {
            finishCapture();
            return;
        }
    }
}

void AudioCaptureEngine::finishCapture()
{
    writePosition = juce::jlimit (0, capacity, targetLength);

    if (! overdubMode)
        length.store (writePosition, std::memory_order_relaxed);

    if (length.load (std::memory_order_relaxed) <= 0)
    {
        state.store ((int) State::empty, std::memory_order_relaxed);
        return;
    }

    // Soft loop-boundary protection: 3 ms fades top and tail.
    const auto fadeSamples = juce::jmin (length.load() / 4, (int) (sampleRate * 0.003));

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        for (int i = 0; i < fadeSamples; ++i)
        {
            const auto gain = (float) i / (float) juce::jmax (1, fadeSamples);
            buffer.setSample (channel, i, buffer.getSample (channel, i) * gain);
            buffer.setSample (channel, length.load() - 1 - i,
                              buffer.getSample (channel, length.load() - 1 - i) * gain);
        }
    }

    rebuildDisplayMaps();
    state.store ((int) State::ready, std::memory_order_relaxed);
    overdubMode = false;
}

void AudioCaptureEngine::rebuildDisplayMaps()
{
    const auto total = length.load (std::memory_order_relaxed);

    if (total <= 0)
        return;

    std::array<float, numDisplayPeaks> newPeaks {};
    std::array<float, numDisplayPeaks> newTransients {};
    std::array<float, numDisplayPeaks> energies {};

    const auto bucketSize = juce::jmax (1, total / numDisplayPeaks);

    for (int bucket = 0; bucket < numDisplayPeaks; ++bucket)
    {
        const auto start = bucket * bucketSize;
        const auto end = juce::jmin (total, start + bucketSize);
        auto peak = 0.0f;
        double energy = 0.0;
        int count = 0;

        for (int i = start; i < end; ++i)
        {
            const auto left = buffer.getSample (0, i);
            const auto right = buffer.getSample (1, i);
            const auto mono = 0.5f * (left + right);
            peak = juce::jmax (peak, std::abs (mono));
            energy += (double) mono * (double) mono;
            ++count;
        }

        newPeaks[(size_t) bucket] = peak;
        energies[(size_t) bucket] = count > 0 ? (float) std::sqrt (energy / (double) count) : 0.0f;
    }

    // Positive energy derivatives mark attacks. Grains starting there are
    // lengthened and softened by the sustain engine.
    for (int bucket = 1; bucket < numDisplayPeaks; ++bucket)
    {
        const auto rise = energies[(size_t) bucket] - energies[(size_t) (bucket - 1)];
        newTransients[(size_t) bucket] = juce::jlimit (0.0f, 1.0f, rise * 5.0f);
    }

    const juce::SpinLock::ScopedLockType lock (mapLock);
    peaks = newPeaks;
    transients = newTransients;
}

void AudioCaptureEngine::clear()
{
    reset();
}

double AudioCaptureEngine::getLengthSeconds() const noexcept
{
    return sampleRate > 0.0 ? (double) getLengthSamples() / sampleRate : 0.0;
}

float AudioCaptureEngine::getProgress() const noexcept
{
    if (! isRecording() || targetLength <= 0)
        return isReady() ? 1.0f : 0.0f;

    return juce::jlimit (0.0f, 1.0f, (float) writePosition / (float) targetLength);
}

std::array<float, AudioCaptureEngine::numDisplayPeaks> AudioCaptureEngine::getPeaks() const
{
    const juce::SpinLock::ScopedLockType lock (mapLock);
    return peaks;
}

std::array<float, AudioCaptureEngine::numDisplayPeaks> AudioCaptureEngine::getTransientMap() const
{
    const juce::SpinLock::ScopedLockType lock (mapLock);
    return transients;
}

juce::String AudioCaptureEngine::getStateText() const
{
    switch ((State) state.load (std::memory_order_relaxed))
    {
        case State::recording: return isRecording() ? "REC" : "READY";
        case State::ready:     return "HELD";
        default:               return "EMPTY";
    }
}

} // namespace duplik8
