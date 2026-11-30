#include "EffectsRack.h"

namespace duplik8
{

void EffectsRack::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    maximumBlock = juce::jmax (1, maximumBlockSize);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) maximumBlock;
    spec.numChannels = 2;
    filter.prepare (spec);
    filter.setResonance (0.7f);

    reverb.setSampleRate (sampleRate);

    dryBuffer.setSize (2, maximumBlock, false, true, false);
    wetBuffer.setSize (2, maximumBlock, false, true, false);
    feedbackDelay.setSize (2, (int) std::round (sampleRate * 1.2), false, true, false);

    reset();
}

void EffectsRack::reset()
{
    filter.reset();
    reverb.reset();
    dryBuffer.clear();
    wetBuffer.clear();
    feedbackDelay.clear();
    feedbackWritePosition = 0;
    feedbackTone[0] = 0.0f;
    feedbackTone[1] = 0.0f;
    compressorEnvelope[0] = 0.0f;
    compressorEnvelope[1] = 0.0f;
    fastEnvelope[0] = 0.0f;
    fastEnvelope[1] = 0.0f;
    slowEnvelope[0] = 0.0f;
    slowEnvelope[1] = 0.0f;
    gainReduction.store (0.0f);
}

void EffectsRack::processFilter (juce::AudioBuffer<float>& buffer, int numSamples,
                                 float cutoff, float resonance, float drive, int type)
{
    switch (juce::jlimit (0, 3, type))
    {
        case 0: filter.setType (juce::dsp::StateVariableTPTFilter<float>::Type::lowpass); break;
        case 1: filter.setType (juce::dsp::StateVariableTPTFilter<float>::Type::highpass); break;
        case 2: filter.setType (juce::dsp::StateVariableTPTFilter<float>::Type::bandpass); break;
        default: filter.setType (juce::dsp::StateVariableTPTFilter<float>::Type::bandpass); break;
    }

    filter.setCutoffFrequency (juce::jlimit (20.0f, (float) (sampleRate * 0.47), cutoff));
    filter.setResonance (juce::jlimit (0.2f, 12.0f, resonance));

    const auto driveNorm = juce::jlimit (0.0f, 1.0f, drive / 100.0f);
    const auto driveGain = 1.0f + driveNorm * 5.0f;
    const auto driveComp = 1.0f / std::sqrt (driveGain);

    for (int channel = 0; channel < juce::jmin (2, buffer.getNumChannels()); ++channel)
    {
        auto* data = buffer.getWritePointer (channel);

        for (int i = 0; i < numSamples; ++i)
        {
            auto input = data[i];

            if (driveNorm > 0.001f)
                input = fastTanh (input * driveGain) * driveComp;

            auto output = filter.processSample (channel, input);

            if (type == 3)
                output = input - output; // notch

            data[i] = output;
        }
    }
}

void EffectsRack::processDrive (juce::AudioBuffer<float>& buffer, int numSamples, float amount, int type)
{
    const auto drive = juce::jlimit (0.0f, 1.0f, amount / 100.0f);
    const auto gain = 1.0f + drive * 8.0f;
    const auto compensation = 1.0f / (1.0f + drive * 2.4f);

    for (int channel = 0; channel < juce::jmin (2, buffer.getNumChannels()); ++channel)
    {
        auto* data = buffer.getWritePointer (channel);

        for (int i = 0; i < numSamples; ++i)
        {
            const auto input = data[i];
            auto shaped = input;

            switch (juce::jlimit (0, 2, type))
            {
                case 0:
                    shaped = fastTanh (input * gain);
                    break;
                case 1:
                {
                    auto value = input * gain;

                    while (value > 1.0f || value < -1.0f)
                        value = value > 1.0f ? 2.0f - value : -2.0f - value;

                    shaped = value;
                    break;
                }
                default:
                    shaped = juce::jlimit (-1.0f / gain, 1.0f / gain, input) * gain;
                    break;
            }

            shaped *= compensation;
            data[i] = input + (shaped - input) * drive;
        }
    }
}

void EffectsRack::processFeedback (juce::AudioBuffer<float>& buffer, int numSamples,
                                   float amount, float delayMs, float damp)
{
    const auto feedback = juce::jlimit (0.0f, 0.92f, amount / 100.0f * 0.92f);
    const auto delaySamples = juce::jlimit (1, feedbackDelay.getNumSamples() - 1,
                                            (int) std::round (delayMs * 0.001f * sampleRate));
    const auto damping = juce::jlimit (0.0f, 1.0f, damp / 100.0f);
    const auto cutoff = 500.0f + (1.0f - damping) * 10000.0f;
    const auto coeff = 1.0f - std::exp (-twoPi * (double) cutoff / sampleRate);

    for (int i = 0; i < numSamples; ++i)
    {
        auto readPosition = feedbackWritePosition - delaySamples;

        while (readPosition < 0)
            readPosition += feedbackDelay.getNumSamples();

        for (int channel = 0; channel < 2; ++channel)
        {
            const auto delayed = feedbackDelay.getSample (channel, readPosition);
            feedbackTone[channel] += (delayed - feedbackTone[channel]) * (float) coeff;

            const auto input = buffer.getSample (juce::jmin (channel, buffer.getNumChannels() - 1), i);
            auto write = input + feedbackTone[channel] * feedback;
            write = softLimit (write, 1.6f);

            feedbackDelay.setSample (channel, feedbackWritePosition, write);
            buffer.setSample (juce::jmin (channel, buffer.getNumChannels() - 1), i, write);
        }

        feedbackWritePosition = (feedbackWritePosition + 1) % feedbackDelay.getNumSamples();
    }
}

void EffectsRack::processSpace (juce::AudioBuffer<float>& buffer, int numSamples,
                                float size, float damp, bool freeze, float mix, float modulationAmount)
{
    wetBuffer.clear (0, numSamples);

    for (int channel = 0; channel < juce::jmin (2, buffer.getNumChannels()); ++channel)
        wetBuffer.copyFrom (channel, 0, buffer, channel, 0, numSamples);

    const auto modulation = (float) std::sin (reverbModPhase) * (0.02f + modulationAmount * 0.16f);
    reverbModPhase += twoPi * 0.11 * (double) numSamples / sampleRate;
    reverbModPhase -= std::floor (reverbModPhase / twoPi) * twoPi;

    juce::Reverb::Parameters parameters;
    parameters.roomSize = juce::jlimit (0.05f, 0.98f, size / 100.0f * (1.0f + modulation));
    parameters.damping = juce::jlimit (0.0f, 1.0f, damp / 100.0f);
    parameters.wetLevel = 1.0f;
    parameters.dryLevel = 0.0f;
    parameters.width = 1.0f;
    parameters.freezeMode = freeze ? 1.0f : 0.0f;
    reverb.setParameters (parameters);

    reverb.processStereo (wetBuffer.getWritePointer (0),
                          wetBuffer.getWritePointer (1),
                          numSamples);

    const auto mixNorm = juce::jlimit (0.0f, 1.0f, mix / 100.0f);

    for (int channel = 0; channel < juce::jmin (2, buffer.getNumChannels()); ++channel)
    {
        auto* dry = buffer.getWritePointer (channel);
        const auto* wet = wetBuffer.getReadPointer (channel);

        for (int i = 0; i < numSamples; ++i)
            dry[i] += (wet[i] - dry[i]) * mixNorm;
    }
}

void EffectsRack::processWidth (juce::AudioBuffer<float>& buffer, int numSamples,
                                float width, float midSide)
{
    if (buffer.getNumChannels() < 2)
        return;

    const auto widthGain = juce::jlimit (0.0f, 2.0f, width / 100.0f);
    const auto balance = juce::jlimit (-1.0f, 1.0f, midSide / 100.0f);

    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getWritePointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto mid = 0.5f * (left[i] + right[i]);
        const auto side = 0.5f * (left[i] - right[i]);
        const auto midOut = mid * (1.0f + balance * 0.6f);
        const auto sideOut = side * widthGain * (1.0f - balance * 0.45f);
        left[i] = midOut + sideOut;
        right[i] = midOut - sideOut;
    }
}

void EffectsRack::processDynamics (juce::AudioBuffer<float>& buffer, int numSamples,
                                   float amount, float transient)
{
    const auto amountNorm = juce::jlimit (0.0f, 1.0f, amount / 100.0f);
    const auto transientNorm = juce::jlimit (-1.0f, 1.0f, transient / 100.0f);
    const auto attackCoeff = 1.0f - std::exp (-1.0f / (float) (sampleRate * 0.004));
    const auto releaseCoeff = 1.0f - std::exp (-1.0f / (float) (sampleRate * 0.16));
    const auto fastCoeff = 1.0f - std::exp (-1.0f / (float) (sampleRate * 0.001));
    const auto slowCoeff = 1.0f - std::exp (-1.0f / (float) (sampleRate * 0.06));

    const auto thresholdDb = -10.0f - amountNorm * 24.0f;
    const auto ratio = 1.0f + amountNorm * 5.0f;
    const auto channels = juce::jmin (2, buffer.getNumChannels());

    for (int i = 0; i < numSamples; ++i)
    {
        auto detector = 0.0f;

        for (int channel = 0; channel < channels; ++channel)
            detector = juce::jmax (detector, std::abs (buffer.getSample (channel, i)));

        const auto detectorDb = gainToDecibels (juce::jmax (1.0e-6f, detector));
        const auto targetReduction = detectorDb > thresholdDb
                                       ? (detectorDb - thresholdDb) * (1.0f - 1.0f / ratio)
                                       : 0.0f;

        auto& envelope = compressorEnvelope[0];
        const auto coeff = targetReduction > envelope ? attackCoeff : releaseCoeff;
        envelope += (targetReduction - envelope) * coeff;

        const auto gain = amountNorm > 0.001f
                            ? decibelsToGain (-envelope)
                            : 1.0f;

        gainReduction.store (envelope, std::memory_order_relaxed);

        for (int channel = 0; channel < channels; ++channel)
        {
            auto* data = buffer.getWritePointer (channel);
            auto value = data[i] * gain;

            if (std::abs (transientNorm) > 0.001f)
            {
                auto& fast = fastEnvelope[channel];
                auto& slow = slowEnvelope[channel];
                const auto absolute = std::abs (value);
                fast += (absolute - fast) * fastCoeff;
                slow += (absolute - slow) * slowCoeff;
                const auto difference = (fast - slow) / juce::jmax (1.0e-4f, slow);
                const auto transientGain = juce::jlimit (0.3f, 3.0f,
                                                         1.0f + difference * transientNorm * 1.4f);
                value *= transientGain;
            }

            data[i] = value;
        }
    }
}

void EffectsRack::process (juce::AudioBuffer<float>& buffer,
                           int numSamples,
                           const params::FxParams& p,
                           const std::array<float, params::numModDests>& modulation)
{
    if (numSamples <= 0)
        return;

    const auto modValue = [&modulation] (params::ModDest destination)
    {
        return modulation[(size_t) destination];
    };

    const auto channels = juce::jmin (2, buffer.getNumChannels());
    dryBuffer.clear (0, numSamples);

    for (int channel = 0; channel < channels; ++channel)
        dryBuffer.copyFrom (channel, 0, buffer, channel, 0, numSamples);

    if (p.filterOn)
    {
        auto cutoff = p.cutoff * std::pow (2.0f, modValue (params::ModDest::filterCutoff) * 4.0f);
        cutoff = juce::jlimit (20.0f, 20000.0f, cutoff);
        const auto resonance = juce::jlimit (0.0f, 100.0f,
                                             p.resonance + modValue (params::ModDest::filterResonance) * 100.0f);
        processFilter (buffer, numSamples, cutoff, 0.5f + resonance * 0.085f, p.filterDrive, p.filterType);
    }

    if (p.driveOn)
    {
        const auto drive = juce::jlimit (0.0f, 100.0f,
                                          p.drive + modValue (params::ModDest::drive) * 100.0f);
        processDrive (buffer, numSamples, drive, p.driveType);
    }

    if (p.feedback > 0.1f)
    {
        const auto feedback = juce::jlimit (0.0f, 100.0f,
                                             p.feedback + modValue (params::ModDest::feedback) * 100.0f);
        processFeedback (buffer, numSamples, feedback, p.fbDelayMs, p.fbDamp);
    }

    if (p.spaceOn)
    {
        auto size = juce::jlimit (0.0f, 100.0f,
                                  p.reverbSize + modValue (params::ModDest::reverbSize) * 100.0f);
        auto wet = juce::jlimit (0.0f, 100.0f,
                                 p.reverbMix + modValue (params::ModDest::reverbMix) * 100.0f);

        if (size > 0.0f || wet > 0.0f)
            processSpace (buffer, numSamples, size, p.reverbDamp, p.reverbFreeze, wet, p.reverbMod / 100.0f);
    }

    const auto width = juce::jlimit (0.0f, 200.0f,
                                       p.width + modValue (params::ModDest::width) * 200.0f);
    processWidth (buffer, numSamples, width, p.midSide);

    if (p.dynamics > 0.1f || std::abs (p.transient) > 0.1f)
        processDynamics (buffer, numSamples, p.dynamics, p.transient);

    if (p.limiter)
    {
        for (int channel = 0; channel < channels; ++channel)
        {
            auto* data = buffer.getWritePointer (channel);

            for (int i = 0; i < numSamples; ++i)
                data[i] = softLimit (data[i], 0.98f);
        }
    }

    const auto mixNorm = juce::jlimit (0.0f, 1.0f, p.mix / 100.0f);
    const auto outputGain = decibelsToGain (p.gainDb);

    for (int channel = 0; channel < channels; ++channel)
    {
        auto* data = buffer.getWritePointer (channel);
        const auto* dry = dryBuffer.getReadPointer (channel);

        for (int i = 0; i < numSamples; ++i)
            data[i] = (dry[i] + (data[i] - dry[i]) * mixNorm) * outputGain;
    }
}

} // namespace duplik8
