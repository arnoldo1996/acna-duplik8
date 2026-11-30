#include "ReconstructEngine.h"

namespace duplik8
{

void ReconstructEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    channels.assign (2, ChannelState {});
    fundamentalRamp.assign ((size_t) juce::jmax (1, maximumBlockSize), 0.0f);
    ampSmoothing = 1.0f - std::exp (-1.0f / (float) (sampleRate * 0.004));
    reset();
}

void ReconstructEngine::reset()
{
    for (auto& channel : channels)
        channel = ChannelState {};

    frame.fill (0.0f);
    fftData.fill (0.0f);
    magnitudes.fill (0.0f);
    samplesSinceAnalysis = 0;
    smoothedFundamental = 0.0f;
    orbitPhase = 0.0;
    harmonicRatio.fill (1.0f);
    currentFrequency.store (0.0f, std::memory_order_relaxed);

    const juce::SpinLock::ScopedLockType lock (displayLock);
    harmonicDisplay.fill (0.0f);
}

void ReconstructEngine::updateOrbitPhase (const params::ReconstructParams& p)
{
    const auto rate = juce::jlimit (0.01f, 12.0f, p.orbitRate);
    orbitPhase += twoPi * (double) rate * (double) hopSize / juce::jmax (8000.0, sampleRate);
    orbitPhase -= std::floor (orbitPhase / twoPi) * twoPi;
}

void ReconstructEngine::analyseChannel (int channelIndex,
                                        const params::ReconstructParams& p,
                                        float fundamental)
{
    auto& channel = channels[(size_t) channelIndex];

    if (channel.historyFilled < fftSize - hopSize)
        return;

    for (int i = 0; i < fftSize; ++i)
        frame[(size_t) i] = channel.history[(size_t) ((channel.writePosition + i) % fftSize)];

    std::copy (frame.begin(), frame.end(), fftData.begin());
    std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);
    window.multiplyWithWindowingTable (fftData.data(), fftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const auto scale = 4.0f / (float) fftSize;

    for (int bin = 0; bin < numBins; ++bin)
        magnitudes[(size_t) bin] = fftData[(size_t) bin] * scale;

    if (fundamental <= 20.0f || p.orbitFreeze)
        return;

    const auto nyquist = (float) (sampleRate * 0.48);
    const auto binHz = (float) (sampleRate / (double) fftSize);

    const auto densityNorm = juce::jlimit (0.0f, 1.0f, p.density / 100.0f);
    const auto maxPartials = juce::jlimit (1, maxHarmonics, 2 + (int) std::round (densityNorm * 62.0f));
    const auto partialFade = (float) juce::jmax (1, maxPartials / 8);

    const auto split = juce::jlimit (0.0f, 1.0f, p.split / 100.0f);
    const auto oddGain = std::cos (split * juce::MathConstants<float>::halfPi) * juce::MathConstants<float>::sqrt2;
    const auto evenGain = std::sin (split * juce::MathConstants<float>::halfPi) * juce::MathConstants<float>::sqrt2;

    const auto formantRatio = std::pow (2.0f, -p.formant / 12.0f);
    const auto rootAmount = juce::jlimit (0.0f, 1.0f, p.root / 100.0f);
    const auto compAmount = juce::jlimit (0.0f, 1.0f, p.comp / 100.0f);
    const auto shapeAmount = juce::jlimit (0.0f, 1.0f, p.shape / 100.0f);
    const auto animate = juce::jlimit (0.0f, 1.0f, p.orbitAnimate / 100.0f);
    const auto tilt = juce::jlimit (-1.0f, 1.0f, p.orbitTilt / 100.0f);
    const auto fundGain = decibelsToGain (juce::jlimit (0.0f, 12.0f, p.fundBoostDb));

    std::array<float, maxHarmonics> raw {};

    for (int harmonic = 1; harmonic <= maxPartials; ++harmonic)
    {
        const auto frequency = fundamental * (float) harmonic;

        if (frequency >= nyquist)
            break;

        const auto sourceFrequency = frequency * formantRatio;
        const auto binPosition = sourceFrequency / binHz;
        const auto bin = juce::jlimit (1, numBins - 2, (int) std::round (binPosition));
        auto amplitude = 0.0f;

        for (int offset = -3; offset <= 3; ++offset)
            amplitude = juce::jmax (amplitude, magnitudes[(size_t) juce::jlimit (0, numBins - 1, bin + offset)]);

        // Slight high-frequency lift so waveshaping has material to work on.
        amplitude *= 1.0f + shapeAmount * 0.3f * (std::log2 ((float) harmonic + 1.0f) / 6.0f);
        raw[(size_t) (harmonic - 1)] = amplitude;
    }

    // Spectral compression: flatten partial amplitudes towards their mean.
    if (compAmount > 0.001f)
    {
        double sum = 0.0;
        int count = 0;

        for (int harmonic = 1; harmonic <= maxPartials; ++harmonic)
        {
            if (fundamental * (float) harmonic >= nyquist)
                break;

            sum += (double) raw[(size_t) (harmonic - 1)];
            ++count;
        }

        const auto mean = count > 0 ? (float) (sum / (double) count) : 0.0f;

        if (mean > 1.0e-7f)
        {
            const auto exponent = 1.0f - compAmount * 0.85f;

            for (int harmonic = 1; harmonic <= maxPartials; ++harmonic)
            {
                if (fundamental * (float) harmonic >= nyquist)
                    break;

                auto& amplitude = raw[(size_t) (harmonic - 1)];
                amplitude = mean * std::pow (juce::jmax (0.0f, amplitude) / mean, exponent);
            }
        }
    }

    std::array<float, maxHarmonics> nextTarget {};

    for (int harmonic = 1; harmonic <= maxPartials; ++harmonic)
    {
        const auto frequency = fundamental * (float) harmonic;

        if (frequency >= nyquist)
            break;

        auto amplitude = raw[(size_t) (harmonic - 1)];

        // Emphasis profile.
        switch (juce::jlimit (0, params::emphasisCount - 1, p.emphasis))
        {
            case 0: amplitude *= 1.0f / (1.0f + 0.06f * (float) harmonic); break;
            case 1: amplitude *= std::pow ((float) harmonic, -0.32f); break;
            case 2: break;
            case 3: amplitude *= std::pow ((float) harmonic, 0.24f); break;
            case 4:
                amplitude *= std::pow ((float) harmonic, 0.38f)
                           * (harmonic % 2 == 1 ? 1.18f : 0.82f);
                break;
            default: break;
        }

        amplitude *= (harmonic % 2 == 1) ? oddGain : evenGain;

        // Density window.
        if (harmonic > maxPartials)
            amplitude = 0.0f;
        else if ((float) harmonic > (float) maxPartials - partialFade)
            amplitude *= juce::jlimit (0.0f, 1.0f,
                                      ((float) maxPartials - (float) harmonic) / partialFade);

        // Harmonic Orbit gains.
        const auto band = juce::jlimit (0, params::numOrbitBands - 1,
                                        ((harmonic - 1) * params::numOrbitBands) / maxHarmonics);
        auto bandGain = p.orbitGain[(size_t) band];

        if (animate > 0.0f)
            bandGain *= 1.0f + animate * 0.65f
                        * std::sin ((float) orbitPhase + (float) band * 0.71f);

        const auto bandPosition = ((float) band + 0.5f) / (float) params::numOrbitBands;
        bandGain *= std::pow (2.0f, tilt * (bandPosition * 2.0f - 1.0f) * 1.2f);

        amplitude *= juce::jmax (0.0f, bandGain);

        if (harmonic == 1)
            amplitude *= fundGain;
        else
            amplitude *= (1.0f - rootAmount);

        nextTarget[(size_t) (harmonic - 1)] = juce::jlimit (0.0f, 4.0f, amplitude);
    }

    if (! p.orbitFreeze)
    {
        for (int harmonic = 0; harmonic < maxHarmonics; ++harmonic)
            channel.target[(size_t) harmonic] = nextTarget[(size_t) harmonic];
    }

    if (channelIndex == 0)
    {
        const juce::SpinLock::ScopedTryLockType lock (displayLock);

        if (lock.isLocked())
        {
            auto maximum = 1.0e-7f;

            for (int harmonic = 0; harmonic < 32; ++harmonic)
                maximum = juce::jmax (maximum, nextTarget[(size_t) harmonic]);

            for (int harmonic = 0; harmonic < 32; ++harmonic)
                harmonicDisplay[(size_t) harmonic] = nextTarget[(size_t) harmonic] / maximum;
        }
    }
}

void ReconstructEngine::renderSamples (juce::AudioBuffer<float>& output,
                                       int startSample,
                                       int numSamples,
                                       float fundamental,
                                       const params::ReconstructParams& p)
{
    const auto f0Coeff = 1.0f - std::exp (-1.0f / (float) (sampleRate * 0.025));

    for (int i = 0; i < numSamples; ++i)
    {
        if (fundamental > 0.0f)
            smoothedFundamental += (fundamental - smoothedFundamental) * f0Coeff;
        else
            smoothedFundamental *= 0.9995f;

        fundamentalRamp[(size_t) i] = smoothedFundamental;
    }

    const auto shape = juce::jlimit (0.0f, 1.0f, p.shape / 100.0f);
    const auto shapeGain = 1.0f / (1.0f + shape * 2.0f);
    const auto nyquist = (float) (sampleRate * 0.48);

    for (int channelIndex = 0; channelIndex < juce::jmin (2, output.getNumChannels()); ++channelIndex)
    {
        auto& channel = channels[(size_t) channelIndex];
        auto* out = output.getWritePointer (channelIndex, startSample);

        for (int i = 0; i < numSamples; ++i)
        {
            const auto f0 = fundamentalRamp[(size_t) i];
            auto sum = 0.0f;

            if (f0 > 1.0f)
            {
                for (int harmonic = 1; harmonic <= maxHarmonics; ++harmonic)
                {
                    const auto frequency = f0 * (float) harmonic
                                         * harmonicRatio[(size_t) (harmonic - 1)];

                    if (frequency >= nyquist)
                        break;

                    const auto index = (size_t) (harmonic - 1);
                    channel.phase[index] += (float) (frequency / sampleRate);

                    if (channel.phase[index] >= 1.0f)
                        channel.phase[index] -= std::floor (channel.phase[index]);

                    channel.amplitude[index] += (channel.target[index] - channel.amplitude[index])
                                                * ampSmoothing;

                    if (channel.amplitude[index] > 1.0e-5f)
                        sum += channel.amplitude[index] * sineLookup (channel.phase[index]);
                }
            }
            else
            {
                for (auto& amplitude : channel.amplitude)
                    amplitude *= 0.999f;
            }

            if (shape > 0.001f)
                sum = fastTanh (sum * (1.0f + shape * 5.0f)) * shapeGain;

            out[i] = softLimit (sum, 1.8f);
        }
    }
}

void ReconstructEngine::process (const juce::AudioBuffer<float>& input,
                                 juce::AudioBuffer<float>& additiveOutput,
                                 int numSamples,
                                 const params::ReconstructParams& p,
                                 float pitchHz,
                                 float pitchConfidence)
{
    if (numSamples <= 0 || ! p.on || channels.empty())
        return;

    if (fundamentalRamp.size() < (size_t) numSamples)
        fundamentalRamp.resize ((size_t) numSamples, 0.0f);

    float target = 0.0f;

    if (pitchConfidence > 0.18f && pitchHz > 20.0f)
        target = snapToScale (pitchHz, p.scaleRoot, p.scale, juce::jlimit (0.0f, 1.0f, p.color / 100.0f));

    currentFrequency.store (target, std::memory_order_relaxed);

    // Orbit detune / spread: slight harmonic inharmonicity and detuning.
    const auto detuneCents = juce::jlimit (-50.0f, 50.0f, p.orbitDetune);
    const auto spread = juce::jlimit (0.0f, 1.0f, p.orbitSpread / 100.0f);

    for (int harmonic = 1; harmonic <= maxHarmonics; ++harmonic)
    {
        const auto pattern = std::sin ((float) harmonic * 1.37f + 0.6f);
        const auto cents = detuneCents * (0.35f + 0.65f * pattern);
        const auto spreadFactor = 1.0f + spread * 0.018f
                                * std::sin ((float) harmonic * 2.11f + (float) orbitPhase);
        harmonicRatio[(size_t) (harmonic - 1)] = juce::jlimit (0.9f, 1.1f,
                                                               std::pow (2.0f, cents / 1200.0f) * spreadFactor);
    }

    if (additiveOutput.getNumChannels() < 1)
        return;

    const auto channelCount = juce::jmin (2, additiveOutput.getNumChannels());

    for (int channel = 0; channel < channelCount; ++channel)
        additiveOutput.clear (channel, 0, numSamples);

    int processed = 0;

    while (processed < numSamples)
    {
        const auto untilBoundary = juce::jmax (1, hopSize - samplesSinceAnalysis);
        const auto count = juce::jmin (numSamples - processed, untilBoundary);

        renderSamples (additiveOutput, processed, count, target, p);

        // Push the input into each analysis history.
        for (int channel = 0; channel < channelCount; ++channel)
        {
            auto& state = channels[(size_t) channel];
            const auto* in = input.getReadPointer (juce::jmin (channel, input.getNumChannels() - 1),
                                                   processed);

            for (int i = 0; i < count; ++i)
            {
                state.history[(size_t) state.writePosition] = in[i];
                state.writePosition = (state.writePosition + 1) % fftSize;
                state.historyFilled = juce::jmin (fftSize, state.historyFilled + 1);
            }
        }

        samplesSinceAnalysis += count;
        processed += count;

        if (samplesSinceAnalysis >= hopSize)
        {
            samplesSinceAnalysis = 0;
            updateOrbitPhase (p);

            for (int channel = 0; channel < channelCount; ++channel)
                analyseChannel (channel, p, target);
        }
    }
}

void ReconstructEngine::getHarmonicDisplay (std::array<float, 32>& destination) const
{
    const juce::SpinLock::ScopedLockType lock (displayLock);
    destination = harmonicDisplay;
}

} // namespace duplik8
