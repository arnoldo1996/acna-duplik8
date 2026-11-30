#include "MutationMatrix.h"

#include <juce_audio_formats/juce_audio_formats.h>

namespace duplik8
{

void MutationMatrix::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    maximumBlock = juce::jmax (1, maximumBlockSize);

    previousA.setSize (2, maximumBlock, false, true, false);
    previousB.setSize (2, maximumBlock, false, true, false);
    feedbackBlock.setSize (2, maximumBlock, false, true, false);
    feedbackInjection.setSize (2, maximumBlock, false, true, false);
    sampleBlock.setSize (2, maximumBlock, false, true, false);
    feedbackDelay.setSize (2, (int) std::round (sampleRate * 2.0), false, true, false);

    reset();
}

void MutationMatrix::reset()
{
    previousA.clear();
    previousB.clear();
    feedbackBlock.clear();
    feedbackInjection.clear();
    sampleBlock.clear();
    feedbackDelay.clear();
    feedbackWritePosition = 0;
    feedbackReadPosition = 0;
    feedbackToneState[0] = 0.0f;
    feedbackToneState[1] = 0.0f;
    lastDelaySamples = -1;
    samplePosition = 0.0;

    for (auto& value : destinationControls)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : sourceLevels)
        value.store (0.0f, std::memory_order_relaxed);

    feedbackLevel.store (0.0f, std::memory_order_relaxed);
}

const juce::AudioBuffer<float>* MutationMatrix::selectSource (int sourceIndex,
                                                              const juce::AudioBuffer<float>& input,
                                                              const juce::AudioBuffer<float>* currentA) const
{
    switch ((params::MatrixSource) sourceIndex)
    {
        case params::MatrixSource::input:    return &input;
        case params::MatrixSource::engineA:  return currentA != nullptr ? currentA : &previousA;
        case params::MatrixSource::engineB:  return &previousB;
        case params::MatrixSource::sample:   return &sampleBlock;
        case params::MatrixSource::feedback: return &feedbackBlock;
        default: return nullptr;
    }
}

void MutationMatrix::addBuffer (juce::AudioBuffer<float>& destination,
                                const juce::AudioBuffer<float>& source,
                                float gain,
                                int numSamples)
{
    const auto channels = juce::jmin (destination.getNumChannels(), source.getNumChannels());

    for (int channel = 0; channel < channels; ++channel)
        destination.addFrom (channel, 0, source, channel, 0, numSamples, gain);
}

void MutationMatrix::limitBuffer (juce::AudioBuffer<float>& buffer, int numSamples, float ceiling)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* data = buffer.getWritePointer (channel);

        for (int i = 0; i < numSamples; ++i)
            data[i] = softLimit (data[i], ceiling);
    }
}

void MutationMatrix::beginBlock (int numSamples,
                                 const juce::AudioBuffer<float>& input,
                                 const params::MatrixParams& matrixParams)
{
    const auto n = juce::jmin (numSamples, maximumBlock);
    const auto depth = juce::jlimit (0.0f, 1.0f, matrixParams.depth / 100.0f);

    // ---- Feedback return -------------------------------------------------
    const auto delaySamples = juce::jlimit (1, feedbackDelay.getNumSamples() - 1,
                                            (int) std::round (matrixParams.fbDelayMs * 0.001f * sampleRate));

    if (delaySamples != lastDelaySamples)
    {
        lastDelaySamples = delaySamples;
        feedbackToneState[0] = 0.0f;
        feedbackToneState[1] = 0.0f;
    }

    feedbackReadPosition = feedbackWritePosition - delaySamples;

    while (feedbackReadPosition < 0)
        feedbackReadPosition += feedbackDelay.getNumSamples();

    for (int channel = 0; channel < 2; ++channel)
    {
        auto* destination = feedbackBlock.getWritePointer (channel);

        for (int i = 0; i < n; ++i)
        {
            const auto position = (feedbackReadPosition + i) % feedbackDelay.getNumSamples();
            destination[i] = feedbackDelay.getSample (channel, position);
        }
    }

    auto peak = 0.0f;

    for (int channel = 0; channel < 2; ++channel)
        peak = juce::jmax (peak, computePeak (feedbackBlock.getReadPointer (channel), n));

    feedbackLevel.store (peak, std::memory_order_relaxed);

    // ---- Injected sample -------------------------------------------------
    sampleBlock.clear (0, n);
    const auto sampleData = sample.load();

    if (sampleData != nullptr && sampleData->valid && sampleData->buffer.getNumSamples() > 1)
    {
        const auto length = sampleData->buffer.getNumSamples();
        const auto rate = sampleData->sampleRate / sampleRate;

        for (int i = 0; i < n; ++i)
        {
            const auto index = (int) samplePosition;
            const auto next = index + 1;
            const auto fraction = (float) (samplePosition - (double) index);

            for (int channel = 0; channel < 2; ++channel)
            {
                const auto a = sampleData->buffer.getSample (juce::jmin (channel, sampleData->buffer.getNumChannels() - 1),
                                                             juce::jlimit (0, length - 1, index));
                const auto b = sampleData->buffer.getSample (juce::jmin (channel, sampleData->buffer.getNumChannels() - 1),
                                                             juce::jlimit (0, length - 1, next));
                sampleBlock.setSample (channel, i, a + (b - a) * fraction);
            }

            samplePosition += rate;

            if (samplePosition >= (double) length)
            {
                if (matrixParams.sampleLoop)
                    samplePosition = std::fmod (samplePosition, (double) length);
                else
                    samplePosition = (double) length;
            }
        }

        if (! matrixParams.sampleLoop && samplePosition >= (double) length)
            sampleBlock.clear (0, n);
    }

    // ---- Source levels and non-audio destinations ------------------------
    const auto sourcePointer = [&] (int source) -> const juce::AudioBuffer<float>*
    {
        switch ((params::MatrixSource) source)
        {
            case params::MatrixSource::input:    return &input;
            case params::MatrixSource::engineA:  return &previousA;
            case params::MatrixSource::engineB:  return &previousB;
            case params::MatrixSource::sample:   return &sampleBlock;
            case params::MatrixSource::feedback: return &feedbackBlock;
            default: return nullptr;
        }
    };

    for (int source = 0; source < params::numMatrixSources; ++source)
    {
        auto level = 0.0f;

        if (source == (int) params::MatrixSource::aPlusB)
        {
            const auto a = computePeak (previousA.getReadPointer (0), n);
            const auto b = computePeak (previousB.getReadPointer (0), n);
            level = 0.5f * (a + b);
        }
        else if (const auto* buffer = sourcePointer (source))
        {
            level = computePeak (buffer->getReadPointer (0), n);
        }

        sourceLevels[(size_t) source].store (level, std::memory_order_relaxed);
    }

    for (auto& value : destinationControls)
        value.store (0.0f, std::memory_order_relaxed);

    for (const auto& route : matrixParams.routes)
    {
        if (route.source <= 0 || route.destination <= 0)
            continue;

        const auto destination = (params::MatrixDest) route.destination;
        const auto level = juce::jlimit (-1.0f, 1.0f, route.depth / 100.0f) * depth;

        if (destination != params::MatrixDest::filter && destination != params::MatrixDest::space)
            continue;

        const auto sourceLevel = sourceLevels[(size_t) juce::jlimit (0, params::numMatrixSources - 1, route.source)]
                                    .load (std::memory_order_relaxed);
        const auto index = (size_t) route.destination;
        destinationControls[index].store (destinationControls[index].load (std::memory_order_relaxed)
                                              + sourceLevel * level,
                                          std::memory_order_relaxed);
    }

    feedbackInjection.clear (0, n);
}

void MutationMatrix::makeAInput (const juce::AudioBuffer<float>& input,
                                 juce::AudioBuffer<float>& destination,
                                 const params::MatrixParams& matrixParams)
{
    const auto n = juce::jmin (input.getNumSamples(), maximumBlock);
    const auto depth = juce::jlimit (0.0f, 1.0f, matrixParams.depth / 100.0f);

    destination.clear (0, n);

    for (int channel = 0; channel < juce::jmin (2, destination.getNumChannels()); ++channel)
    {
        const auto sourceChannel = juce::jmin (channel, input.getNumChannels() - 1);
        destination.copyFrom (channel, 0, input, sourceChannel, 0, n);
    }

    auto routed = false;

    for (const auto& route : matrixParams.routes)
    {
        if (route.source <= 0 || route.destination <= 0)
            continue;

        const auto gain = juce::jlimit (-1.0f, 1.0f, route.depth / 100.0f) * depth;

        if ((params::MatrixDest) route.destination == params::MatrixDest::engineAIn)
        {
            if ((params::MatrixSource) route.source == params::MatrixSource::aPlusB)
            {
                addBuffer (destination, previousA, gain * 0.5f, n);
                addBuffer (destination, previousB, gain * 0.5f, n);
            }
            else if (const auto* source = selectSource (route.source, input, nullptr))
            {
                addBuffer (destination, *source, gain, n);
            }

            routed = true;
        }
        else if ((params::MatrixDest) route.destination == params::MatrixDest::feedback)
        {
            if ((params::MatrixSource) route.source == params::MatrixSource::aPlusB)
            {
                addBuffer (feedbackInjection, previousA, gain * 0.5f, n);
                addBuffer (feedbackInjection, previousB, gain * 0.5f, n);
            }
            else if (const auto* source = selectSource (route.source, input, nullptr))
            {
                addBuffer (feedbackInjection, *source, gain, n);
            }
        }
    }

    if (routed)
        limitBuffer (destination, n, 3.0f);
}

void MutationMatrix::makeBInput (const juce::AudioBuffer<float>& input,
                                 const juce::AudioBuffer<float>& aOutput,
                                 juce::AudioBuffer<float>& destination,
                                 const params::MatrixParams& matrixParams)
{
    const auto n = juce::jmin (input.getNumSamples(), maximumBlock);
    const auto depth = juce::jlimit (0.0f, 1.0f, matrixParams.depth / 100.0f);

    destination.clear (0, n);

    for (int channel = 0; channel < juce::jmin (2, destination.getNumChannels()); ++channel)
    {
        const auto sourceChannel = juce::jmin (channel, input.getNumChannels() - 1);
        destination.copyFrom (channel, 0, input, sourceChannel, 0, n);
    }

    auto routed = false;

    for (const auto& route : matrixParams.routes)
    {
        if (route.source <= 0 || route.destination <= 0)
            continue;

        if ((params::MatrixDest) route.destination != params::MatrixDest::engineBIn)
            continue;

        const auto gain = juce::jlimit (-1.0f, 1.0f, route.depth / 100.0f) * depth;

        if ((params::MatrixSource) route.source == params::MatrixSource::aPlusB)
        {
            addBuffer (destination, aOutput, gain * 0.5f, n);
            addBuffer (destination, previousB, gain * 0.5f, n);
        }
        else if ((params::MatrixSource) route.source == params::MatrixSource::engineA)
        {
            addBuffer (destination, aOutput, gain, n);
        }
        else if (const auto* source = selectSource (route.source, input, &aOutput))
        {
            addBuffer (destination, *source, gain, n);
        }

        routed = true;
    }

    if (routed)
        limitBuffer (destination, n, 3.0f);
}

void MutationMatrix::commitBlock (const juce::AudioBuffer<float>& aOutput,
                                  const juce::AudioBuffer<float>& bOutput,
                                  const juce::AudioBuffer<float>& finalOutput,
                                  int numSamples,
                                  const params::MatrixParams& matrixParams)
{
    const auto n = juce::jmin (numSamples, maximumBlock);

    for (int channel = 0; channel < 2; ++channel)
    {
        previousA.copyFrom (channel, 0, aOutput, juce::jmin (channel, aOutput.getNumChannels() - 1), 0,
                            juce::jmin (n, aOutput.getNumSamples()));
        previousB.copyFrom (channel, 0, bOutput, juce::jmin (channel, bOutput.getNumChannels() - 1), 0,
                            juce::jmin (n, bOutput.getNumSamples()));
    }

    const auto feedbackAmount = juce::jlimit (0.0f, 0.95f, matrixParams.feedback / 100.0f);
    const auto damping = juce::jlimit (0.0f, 1.0f, matrixParams.fbTone / 100.0f);
    const auto cutoff = 300.0f + (1.0f - damping) * 12000.0f;
    const auto coeff = 1.0f - std::exp (-twoPi * (double) cutoff / sampleRate);

    for (int i = 0; i < n; ++i)
    {
        for (int channel = 0; channel < 2; ++channel)
        {
            const auto delayed = feedbackBlock.getSample (channel, i);
            feedbackToneState[channel] += (delayed - feedbackToneState[channel]) * (float) coeff;

            auto value = finalOutput.getSample (juce::jmin (channel, finalOutput.getNumChannels() - 1), i)
                       + feedbackInjection.getSample (channel, i)
                       + feedbackToneState[channel] * feedbackAmount;

            value = softLimit (value, 2.0f);
            feedbackDelay.setSample (channel, feedbackWritePosition, value);
        }

        feedbackWritePosition = (feedbackWritePosition + 1) % feedbackDelay.getNumSamples();
    }
}

bool MutationMatrix::loadSample (const juce::File& file, juce::String& error)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    auto reader = std::unique_ptr<juce::AudioFormatReader> (formats.createReaderFor (file));

    if (reader == nullptr)
    {
        error = "Unsupported audio file: " + file.getFileName();
        return false;
    }

    const auto maximumSamples = (juce::int64) (reader->sampleRate * 60.0);
    const auto length = (int) juce::jmin (reader->lengthInSamples, maximumSamples);

    if (length <= 0)
    {
        error = "The sample is empty.";
        return false;
    }

    auto data = std::make_shared<SampleData>();
    data->buffer.setSize (2, length, false, true, false);
    data->buffer.clear();

    juce::AudioBuffer<float> temp ((int) juce::jmin (2, (int) reader->numChannels), length);
    temp.clear();

    if (! reader->read (&temp, 0, length, 0, true, true))
    {
        error = "Could not read the sample.";
        return false;
    }

    for (int channel = 0; channel < 2; ++channel)
    {
        const auto sourceChannel = juce::jmin (channel, temp.getNumChannels() - 1);
        data->buffer.copyFrom (channel, 0, temp, sourceChannel, 0, length);
    }

    data->sampleRate = reader->sampleRate;
    data->name = file.getFileNameWithoutExtension();
    data->valid = true;

    sample.store (data);
    samplePosition = 0.0;
    return true;
}

void MutationMatrix::clearSample()
{
    sample.store (nullptr);
    samplePosition = 0.0;
}

bool MutationMatrix::hasSample() const
{
    const auto data = sample.load();
    return data != nullptr && data->valid;
}

juce::String MutationMatrix::getSampleName() const
{
    const auto data = sample.load();
    return data != nullptr ? data->name : juce::String();
}

float MutationMatrix::getDestinationControl (int destinationIndex) const noexcept
{
    return destinationControls[(size_t) juce::jlimit (0, params::numMatrixDests - 1, destinationIndex)]
        .load (std::memory_order_relaxed);
}

float MutationMatrix::getSourceLevel (int sourceIndex) const noexcept
{
    return sourceLevels[(size_t) juce::jlimit (0, params::numMatrixSources - 1, sourceIndex)]
        .load (std::memory_order_relaxed);
}

} // namespace duplik8
