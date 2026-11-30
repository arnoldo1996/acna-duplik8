#include "SustainEngine.h"

namespace duplik8
{

namespace
{
    const std::array<float, 2048>& grainWindow()
    {
        static const auto table = []
        {
            std::array<float, 2048> values {};

            for (size_t i = 0; i < values.size(); ++i)
            {
                const auto phase = juce::MathConstants<double>::pi * (double) i / (double) values.size();
                values[i] = (float) (std::sin (phase) * std::sin (phase));
            }

            return values;
        }();

        return table;
    }

    float deterministicStep (int step, int slot) noexcept
    {
        const auto value = std::sin ((double) (step + slot * 7 + 3) * 12.9898) * 43758.5453;
        return (float) ((value - std::floor (value)) * 2.0 - 1.0);
    }
}

void SustainEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    maximumBlock = juce::jmax (1, maximumBlockSize);

    for (auto& voice : voices)
        resetVoice (voice);

    analysisWindow.fill (0.0f);
    analysisScratch.fill (0.0f);
    difference.fill (0.0);
    cumulative.fill (0.0);

    liveHistory.setSize (2, (int) std::round (sampleRate * 2.0), false, true, false);
    liveHistory.clear();
    liveWritePosition = 0;
    liveSpawnAccumulator = 0.0;
    liveMotionPhase = 0.0;
    liveGrains.fill ({});

    for (auto& value : slotEnvelopes)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : slotFrequencies)
        value.store (0.0f, std::memory_order_relaxed);

    activeGrains.store (0, std::memory_order_relaxed);
}

void SustainEngine::reset()
{
    for (auto& voice : voices)
        resetVoice (voice);

    for (auto& value : slotEnvelopes)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : slotFrequencies)
        value.store (0.0f, std::memory_order_relaxed);

    activeGrains.store (0, std::memory_order_relaxed);

    liveGrains.fill ({});
    liveHistory.clear();
    liveWritePosition = 0;
    liveSpawnAccumulator = 0.0;
    liveMotionPhase = 0.0;
}

void SustainEngine::resetVoice (SlotVoice& voice)
{
    voice = SlotVoice {};

    for (int harmonic = 0; harmonic < additivePartials; ++harmonic)
        voice.phases[(size_t) harmonic] = (float) ((nextRandom() % 1000) / 1000.0);
}

juce::uint32 SustainEngine::nextRandom() noexcept
{
    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    randomState ^= randomState << 5;
    return randomState;
}

float SustainEngine::randomBipolar() noexcept
{
    return (float) ((nextRandom() % 20000) / 10000.0 - 1.0);
}

float SustainEngine::getSlotEnvelope (int slot) const noexcept
{
    return slotEnvelopes[(size_t) juce::jlimit (0, params::numSlots - 1, slot)]
        .load (std::memory_order_relaxed);
}

float SustainEngine::getSlotFrequency (int slot) const noexcept
{
    return slotFrequencies[(size_t) juce::jlimit (0, params::numSlots - 1, slot)]
        .load (std::memory_order_relaxed);
}

void SustainEngine::getSlotEnvelopes (std::array<float, params::numSlots>& destination) const
{
    for (int i = 0; i < params::numSlots; ++i)
        destination[(size_t) i] = getSlotEnvelope (i);
}

void SustainEngine::analyseSlot (int slotIndex,
                                 const AudioCaptureEngine& capture,
                                 const params::SustainParams& p,
                                 const params::SlotParams& slot)
{
    auto& voice = voices[(size_t) slotIndex];
    const auto length = capture.getLengthSamples();

    if (length < 1024)
    {
        voice.profileValid = false;
        return;
    }

    const auto windowSize = juce::jmin (4096, length);

    if (windowSize < 1024)
    {
        voice.profileValid = false;
        return;
    }

    const auto start = juce::jlimit (0, length - windowSize,
                                     (int) (juce::jlimit (0.0f, 1.0f, slot.position / 100.0f)
                                            * (float) (length - windowSize)));

    const auto& buffer = capture.getBuffer();
    double mean = 0.0;

    for (int i = 0; i < windowSize; ++i)
    {
        analysisScratch[(size_t) i] = 0.5f * (buffer.getSample (0, start + i)
                                              + buffer.getSample (1, start + i));
        mean += (double) analysisScratch[(size_t) i];
    }

    mean /= (double) windowSize;

    double windowSum = 0.0;

    for (int i = 0; i < windowSize; ++i)
    {
        const auto value = (double) analysisScratch[(size_t) i] - mean;
        const auto hann = 0.5 - 0.5 * std::cos (twoPi * (double) i / (double) juce::jmax (1, windowSize - 1));
        analysisWindow[(size_t) i] = (float) (value * hann);
        analysisScratch[(size_t) i] = (float) value;
        windowSum += hann;
    }

    const auto lagMin = juce::jmax (2, (int) (sampleRate / 1500.0));
    const auto lagMax = juce::jmin (windowSize - 64, (int) (sampleRate / 30.0));
    const auto comparison = windowSize - lagMax;

    if (comparison < 128)
    {
        voice.profileValid = false;
        return;
    }

    difference[0] = 0.0;

    for (int lag = 1; lag <= lagMax; ++lag)
    {
        double sum = 0.0;

        for (int i = 0; i < comparison; ++i)
        {
            const auto delta = (double) analysisScratch[(size_t) i]
                             - (double) analysisScratch[(size_t) (i + lag)];
            sum += delta * delta;
        }

        difference[(size_t) lag] = sum;
    }

    cumulative[0] = 1.0;
    double running = 0.0;
    int bestLag = -1;
    double bestValue = 10.0;

    for (int lag = 1; lag <= lagMax; ++lag)
    {
        running += difference[(size_t) lag];
        cumulative[(size_t) lag] = running > 1.0e-12
                                       ? difference[(size_t) lag] * (double) lag / running
                                       : 1.0;

        if (lag >= lagMin && cumulative[(size_t) lag] < bestValue)
        {
            bestValue = cumulative[(size_t) lag];
            bestLag = lag;
        }
    }

    if (bestLag <= 0 || bestValue > 0.5)
    {
        voice.profileValid = false;
        slotFrequencies[(size_t) slotIndex].store (0.0f, std::memory_order_relaxed);
        return;
    }

    auto refined = (double) bestLag;

    if (bestLag > 1 && bestLag < lagMax)
    {
        const auto previous = cumulative[(size_t) (bestLag - 1)];
        const auto current = cumulative[(size_t) bestLag];
        const auto next = cumulative[(size_t) (bestLag + 1)];
        const auto denominator = previous - 2.0 * current + next;

        if (std::abs (denominator) > 1.0e-12)
            refined += juce::jlimit (-0.5, 0.5, 0.5 * (previous - next) / denominator);
    }

    const auto fundamental = (float) (sampleRate / juce::jmax (1.0, refined));

    if (fundamental < 28.0f || fundamental > 1600.0f)
    {
        voice.profileValid = false;
        slotFrequencies[(size_t) slotIndex].store (0.0f, std::memory_order_relaxed);
        return;
    }

    std::array<float, additivePartials> amplitudes {};
    const auto nyquist = (float) (sampleRate * 0.46);
    auto sum = 0.0f;

    for (int harmonic = 1; harmonic <= additivePartials; ++harmonic)
    {
        const auto frequency = fundamental * (float) harmonic;

        if (frequency >= nyquist)
            break;

        const auto omega = twoPi * (double) frequency / sampleRate;
        const auto c = std::cos (omega);
        const auto s = std::sin (omega);
        double cw = 1.0;
        double sw = 0.0;
        double real = 0.0;
        double imaginary = 0.0;

        for (int i = 0; i < windowSize; ++i)
        {
            const auto value = (double) analysisWindow[(size_t) i];
            real += value * cw;
            imaginary -= value * sw;
            const auto nextCw = cw * c - sw * s;
            sw = sw * c + cw * s;
            cw = nextCw;
        }

        auto amplitude = (float) (2.0 * std::sqrt (real * real + imaginary * imaginary)
                                  / juce::jmax (1.0, windowSum));
        amplitude /= (1.0f + 0.015f * (float) harmonic);
        amplitudes[(size_t) (harmonic - 1)] = amplitude;
        sum += amplitude;
    }

    if (sum > 1.0e-5f)
    {
        const auto norm = juce::jmin (1.0f, 0.95f / sum);

        for (auto& amplitude : amplitudes)
            amplitude *= norm;
    }

    voice.profileAmplitudes = amplitudes;
    voice.profileFrequency = fundamental;
    voice.profileValid = true;
    voice.profileTimer = 1.35 + (double) slotIndex * 0.17;

    slotFrequencies[(size_t) slotIndex].store (fundamental, std::memory_order_relaxed);
}

void SustainEngine::spawnGrain (SlotVoice& voice,
                                const AudioCaptureEngine& capture,
                                const params::SustainParams& p,
                                const params::SlotParams& slot,
                                int slotIndex)
{
    const auto length = capture.getLengthSamples();

    if (length < 4)
        return;

    Grain* target = nullptr;

    for (auto& grain : voice.grains)
    {
        if (! grain.active)
        {
            target = &grain;
            break;
        }
    }

    if (target == nullptr)
        return;

    const auto motion = slot.motion == 0 ? p.motion : slot.motion - 1;
    const auto scan = juce::jlimit (0.0f, 1.0f, p.scan / 100.0f) * 0.45f;
    const auto base = juce::jlimit (0.0f, 1.0f, (p.position * 0.65f + slot.position * 0.35f) / 100.0f);

    auto offset = 0.0f;

    switch (juce::jlimit (0, 4, motion))
    {
        case 1: break; // static
        case 2: offset = scan * (float) std::sin (voice.motionPhase + (double) slotIndex * 0.9); break;
        case 3: offset = scan * randomBipolar(); break;
        case 4:
        {
            const auto step = ((int) voice.sequencePhase) % 16;
            offset = scan * deterministicStep (step, slotIndex);
            break;
        }
        default: offset = scan * (float) std::sin (voice.motionPhase); break;
    }

    auto position = juce::jlimit (0.0f, 0.999f, base + offset + randomBipolar() * 0.004f);

    const auto grainLengthMs = juce::jlimit (5.0f, 900.0f,
                                             p.grainSizeMs * (0.35f + slot.size / 100.0f * 1.65f));
    const auto grainLength = juce::jlimit (4, juce::jmin (length, (int) (sampleRate * 1.2)),
                                           (int) std::round (grainLengthMs * 0.001f * sampleRate));

    const auto transientAmount = juce::jlimit (0.0f, 1.0f, p.transient / 100.0f);
    const auto transientIndex = juce::jlimit (0, 95, (int) (position * 96.0f));
    const auto transient = voice.transientMap[(size_t) transientIndex];

    if (transient > 0.15f && (float) (nextRandom() % 1000) / 1000.0f < transientAmount)
    {
        // Nudge the read head past the attack instead of slicing a click.
        const auto nudge = (float) grainLength / (float) juce::jmax (1, length);
        position = std::fmod (position + nudge * 0.55f, 1.0f);
    }

    const auto density = juce::jlimit (0.0f, 1.0f, p.density / 100.0f);
    const auto grainsPerSecond = 1.5f + density * 78.5f;
    const auto overlap = juce::jmax (1.0f, grainsPerSecond * (float) grainLength / (float) sampleRate);
    auto amplitude = 0.85f / std::sqrt (overlap);
    amplitude *= 1.0f - transient * transientAmount * 0.45f;
    amplitude *= 0.75f + (float) (nextRandom() % 250) / 1000.0f;

    const auto spread = juce::jlimit (0.0f, 1.0f, p.spread / 100.0f);
    const auto pan = juce::jlimit (-1.0f, 1.0f, slot.pan / 100.0f + randomBipolar() * spread * 0.7f);

    target->active = true;
    target->position = (double) position * (double) juce::jmax (1, length - 1);
    target->rate = std::pow (2.0, (double) slot.pitch / 12.0)
                 * (1.0 + (double) randomBipolar() * 0.004);
    target->length = grainLength;
    target->age = 0;
    target->amplitude = amplitude;
    applyPan (pan, target->panL, target->panR);

    // A layered grain uses the same captured loop with a second, slower read
    // head when the sustain engine is asked for a wide cloud.
    if (spread > 0.5f)
    {
        for (auto& grain : voice.grains)
        {
            if (! grain.active)
            {
                grain.active = true;
                grain.position = (double) std::fmod ((double) position + 0.05, 0.999) * (double) juce::jmax (1, length - 1);
                grain.rate = target->rate * 0.997;
                grain.length = grainLength;
                grain.age = 0;
                grain.amplitude = amplitude * 0.55f;
                applyPan (-pan * 0.8f, grain.panL, grain.panR);
                break;
            }
        }
    }
}

void SustainEngine::process (CaptureManager8& captures,
                             juce::AudioBuffer<float>& output,
                             int numSamples,
                             const params::SustainParams& p,
                             bool freeze,
                             const juce::AudioBuffer<float>* liveInput,
                             bool liveInputActive,
                             float liveInputLevel)
{
    if (numSamples <= 0 || ! p.on || output.getNumChannels() < 1)
        return;

    const auto channels = juce::jmin (2, output.getNumChannels());
    const auto blockSeconds = (double) numSamples / sampleRate;

    auto anySolo = false;

    for (const auto& slot : p.slots)
        anySolo = anySolo || slot.solo;

    auto grainCount = 0;

    // ---- Live input capture for the matrix's A -> B route ----------------
    const auto liveHistoryLength = liveHistory.getNumSamples();
    const auto liveGrainLevel = liveInputActive && liveInput != nullptr
                                    ? juce::jlimit (0.0f, 1.0f, liveInputLevel * p.granular / 100.0f)
                                    : 0.0f;

    if (liveGrainLevel <= 0.001f)
        liveGrains.fill ({});

    if (liveGrainLevel > 0.001f && liveHistoryLength > 8 && liveInput->getNumChannels() > 0)
    {
        const auto n = juce::jmin (numSamples, maximumBlock);

        for (int channel = 0; channel < 2; ++channel)
        {
            const auto sourceChannel = juce::jmin (channel, liveInput->getNumChannels() - 1);
            const auto remaining = liveHistoryLength - liveWritePosition;
            const auto first = juce::jmin (n, remaining);
            liveHistory.copyFrom (channel, liveWritePosition, *liveInput, sourceChannel, 0, first);

            if (first < n)
                liveHistory.copyFrom (channel, 0, *liveInput, sourceChannel, first, n - first);
        }

        liveWritePosition = (liveWritePosition + n) % liveHistoryLength;
        liveMotionPhase += twoPi * (double) juce::jmax (0.01f, p.motionRate) * blockSeconds;
        liveMotionPhase -= std::floor (liveMotionPhase / twoPi) * twoPi;

        const auto density = juce::jlimit (0.0f, 1.0f, p.density / 100.0f);
        const auto grainsPerSecond = 2.0 + density * 76.0;
        liveSpawnAccumulator += grainsPerSecond * blockSeconds;

        while (liveSpawnAccumulator >= 1.0)
        {
            liveSpawnAccumulator -= 1.0;

            Grain* target = nullptr;

            for (auto& grain : liveGrains)
            {
                if (! grain.active)
                {
                    target = &grain;
                    break;
                }
            }

            if (target == nullptr)
                break;

            const auto grainLength = juce::jlimit (8, liveHistoryLength / 2,
                                                   (int) (p.grainSizeMs * 0.001f * sampleRate));
            const auto scan = juce::jlimit (0.0f, 1.0f, p.scan / 100.0f);
            const auto base = juce::jlimit (0.0f, 1.0f, p.position / 100.0f);
            const auto motion = juce::jlimit (0, 4, p.motion);
            auto offset = 0.0f;

            if (motion == 2)
                offset = scan * (float) std::sin (liveMotionPhase);
            else if (motion == 3)
                offset = scan * randomBipolar();
            else if (motion == 4)
                offset = scan * deterministicStep (((int) liveMotionPhase) % 16, 0);

            auto delay = (double) grainLength * 1.4
                       + (double) (1.0f - juce::jlimit (0.0f, 0.999f, base + offset * 0.5f))
                             * (double) (liveHistoryLength - grainLength);

            auto position = (double) liveWritePosition - delay;

            while (position < 0.0)
                position += (double) liveHistoryLength;

            const auto overlap = juce::jmax (1.0f, (float) grainsPerSecond * (float) grainLength / (float) sampleRate);
            const auto amplitude = 0.75f / std::sqrt (overlap);
            const auto pan = juce::jlimit (-1.0f, 1.0f,
                                           randomBipolar() * juce::jlimit (0.0f, 1.0f, p.spread / 100.0f) * 0.8f);

            target->active = true;
            target->position = std::fmod (position, (double) liveHistoryLength);
            target->rate = 1.0 + (double) randomBipolar() * 0.003;
            target->length = grainLength;
            target->age = 0;
            target->amplitude = amplitude;
            applyPan (pan, target->panL, target->panR);
        }
    }

    for (int slotIndex = 0; slotIndex < params::numSlots; ++slotIndex)
    {
        auto& voice = voices[(size_t) slotIndex];
        auto& capture = captures.getSlot (slotIndex);
        const auto& slot = p.slots[(size_t) slotIndex];
        const auto ready = capture.isReady();
        const auto length = capture.getLengthSamples();

        if (! ready)
        {
            if (voice.wasReady)
                resetVoice (voice);

            voice.envelope = 0.0f;
            slotEnvelopes[(size_t) slotIndex].store (0.0f, std::memory_order_relaxed);
            continue;
        }

        if (! voice.wasReady || length != voice.lastLength)
        {
            voice.wasReady = true;
            voice.lastLength = length;
            voice.envelope = 1.0f;
            voice.profileValid = false;
            voice.profileTimer = 0.0;
            voice.spawnAccumulator = 0.0;

            for (auto& grain : voice.grains)
                grain.active = false;

            for (int harmonic = 0; harmonic < additivePartials; ++harmonic)
                voice.phases[(size_t) harmonic] = (float) ((nextRandom() % 1000) / 1000.0);
        }

        // Time-based decay. Freeze holds every slot where it is.
        if (! freeze && p.duration < 99.5f)
        {
            const auto base = 0.5 + std::pow (juce::jlimit (0.0f, 1.0f, p.duration / 100.0f), 2.0f) * 59.5f;
            const auto scale = 0.25f + juce::jlimit (0.0f, 1.0f, slot.decay / 100.0f) * 1.75f;
            const auto decaySeconds = juce::jmax (0.15f, (float) base * scale);
            voice.envelope *= (float) std::exp (-blockSeconds / (double) decaySeconds);
        }

        if (voice.envelope < 1.0e-5f)
            voice.envelope = 0.0f;

        slotEnvelopes[(size_t) slotIndex].store (voice.envelope, std::memory_order_relaxed);

        const auto audible = ! slot.mute && (! anySolo || slot.solo) && voice.envelope > 1.0e-5f;

        if (! audible)
        {
            for (auto& grain : voice.grains)
                grain.active = false;

            continue;
        }

        voice.transientMap = capture.getTransientMap();
        voice.pan = slot.pan / 100.0f;

        voice.profileTimer -= blockSeconds;

        if (voice.profileTimer <= 0.0)
            analyseSlot (slotIndex, capture, p, slot);

        // Follow the analysed harmonic profile with a little inertia.
        for (int harmonic = 0; harmonic < additivePartials; ++harmonic)
        {
            const auto target = voice.profileValid ? voice.profileAmplitudes[(size_t) harmonic] : 0.0f;
            voice.smoothedAmplitudes[(size_t) harmonic] +=
                (target - voice.smoothedAmplitudes[(size_t) harmonic]) * 0.09f;
        }

        voice.motionPhase += twoPi * (double) juce::jmax (0.01f, p.motionRate) * blockSeconds;
        voice.motionPhase -= std::floor (voice.motionPhase / twoPi) * twoPi;

        voice.sequencePhase += juce::jmax (0.02f, p.motionRate) * blockSeconds * 2.0;
        voice.sequencePhase -= std::floor (voice.sequencePhase / 16.0) * 16.0;

        const auto density = juce::jlimit (0.0f, 1.0f, p.density / 100.0f);
        const auto grainsPerSecond = 1.5 + density * 78.5;
        const auto blend = juce::jlimit (0.0f, 1.0f, p.blend / 100.0f);
        const auto slotBlend = juce::jlimit (0.0f, 1.0f,
                                             (blend * 0.65f + juce::jlimit (0.0f, 1.0f, slot.blend / 100.0f) * 0.35f));
        const auto grainMix = (1.0f - slotBlend) * juce::jlimit (0.0f, 1.0f, p.granular / 100.0f);
        const auto additiveMix = slotBlend * juce::jlimit (0.0f, 1.0f, p.additive / 100.0f);
        const auto level = juce::jlimit (0.0f, 1.0f, slot.level / 100.0f) * voice.envelope;
        const auto spread = juce::jlimit (0.0f, 1.0f, p.spread / 100.0f);

        // Harmonic panning and slow amplitude evolution, computed per block.
        std::array<float, additivePartials> additiveAmplitude {};
        std::array<float, additivePartials> additiveIncrement {};
        std::array<float, additivePartials> additivePanL {};
        std::array<float, additivePartials> additivePanR {};

        for (int harmonic = 1; harmonic <= additivePartials; ++harmonic)
        {
            const auto index = (size_t) (harmonic - 1);
            auto amplitude = voice.smoothedAmplitudes[index]
                           * (0.72f + 0.28f * (float) std::sin (voice.motionPhase * (0.4 + (double) harmonic * 0.11)
                                                                 + (double) harmonic * 0.9));
            additiveAmplitude[index] = amplitude;

            const auto detune = 1.0 + 0.0015 * std::sin (voice.motionPhase * 0.7 + (double) harmonic);
            additiveIncrement[index] = (float) (voice.profileFrequency * (float) harmonic * detune
                                                * std::pow (2.0, (double) slot.pitch / 12.0)
                                                / sampleRate);

            const auto harmonicPan = juce::jlimit (-1.0f, 1.0f,
                                                   slot.pan / 100.0f
                                                   + (harmonic % 2 == 0 ? spread : -spread) * 0.55f);
            applyPan (harmonicPan, additivePanL[index], additivePanR[index]);
        }

        auto* left = output.getWritePointer (0, 0);
        auto* right = output.getWritePointer (channels > 1 ? 1 : 0, 0);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            // ---- Granular layer ------------------------------------------
            auto grainLeft = 0.0f;
            auto grainRight = 0.0f;

            voice.spawnAccumulator += (double) grainsPerSecond / sampleRate;

            if (voice.spawnAccumulator >= 1.0)
            {
                voice.spawnAccumulator -= 1.0;
                spawnGrain (voice, capture, p, slot, slotIndex);
            }

            const auto& window = grainWindow();

            for (auto& grain : voice.grains)
            {
                if (! grain.active)
                    continue;

                const auto wrapped = grain.position - std::floor (grain.position / (double) juce::jmax (1, length))
                                   * (double) juce::jmax (1, length);
                const auto index = (int) wrapped;
                const auto nextIndex = (index + 1) % juce::jmax (1, length);
                const auto fraction = (float) (wrapped - (double) index);

                const auto leftSample = capture.getBuffer().getSample (0, index) * (1.0f - fraction)
                                      + capture.getBuffer().getSample (0, nextIndex) * fraction;
                const auto rightSample = capture.getBuffer().getSample (1, index) * (1.0f - fraction)
                                       + capture.getBuffer().getSample (1, nextIndex) * fraction;

                const auto windowPosition = (float) grain.age / (float) juce::jmax (1, grain.length);
                const auto windowGain = window[(size_t) juce::jlimit (0, (int) window.size() - 1,
                                                                      (int) (windowPosition * (float) (window.size() - 1)))];
                const auto gain = grain.amplitude * windowGain * grainMix;

                grainLeft += leftSample * gain * grain.panL;
                grainRight += rightSample * gain * grain.panR;

                grain.position += grain.rate;

                if (++grain.age >= grain.length)
                    grain.active = false;
                else if (grain.position >= (double) length)
                    grain.position -= (double) length;
                else if (grain.position < 0.0)
                    grain.position += (double) length;
            }

            // ---- Additive layer ------------------------------------------
            auto additiveLeft = 0.0f;
            auto additiveRight = 0.0f;

            if (voice.profileValid && voice.profileFrequency > 20.0f)
            {
                for (int harmonic = 1; harmonic <= additivePartials; ++harmonic)
                {
                    const auto index = (size_t) (harmonic - 1);

                    if (voice.profileFrequency * (float) harmonic >= (float) (sampleRate * 0.46))
                        break;

                    voice.phases[index] += additiveIncrement[index];

                    if (voice.phases[index] >= 1.0f)
                        voice.phases[index] -= std::floor (voice.phases[index]);

                    const auto value = sineLookup (voice.phases[index]) * additiveAmplitude[index];
                    additiveLeft += value * additivePanL[index];
                    additiveRight += value * additivePanR[index];
                }
            }

            const auto leftOut = (grainLeft + additiveLeft * additiveMix * 1.35f) * level;
            const auto rightOut = (grainRight + additiveRight * additiveMix * 1.35f) * level;

            if (sample < numSamples)
            {
                left[sample] += leftOut;
                right[sample] += rightOut;
            }
        }

        for (const auto& grain : voice.grains)
            grainCount += grain.active ? 1 : 0;
    }

    // ---- Live grain cloud (matrix B input) ------------------------------
    if (liveGrainLevel > 0.001f)
    {
        auto* left = output.getWritePointer (0, 0);
        auto* right = output.getWritePointer (channels > 1 ? 1 : 0, 0);
        const auto& window = grainWindow();

        for (int sample = 0; sample < numSamples; ++sample)
        {
            auto liveLeft = 0.0f;
            auto liveRight = 0.0f;

            for (auto& grain : liveGrains)
            {
                if (! grain.active)
                    continue;

                const auto wrapped = grain.position - std::floor (grain.position / (double) liveHistoryLength)
                                   * (double) liveHistoryLength;
                const auto index = juce::jlimit (0, liveHistoryLength - 1, (int) wrapped);
                const auto nextIndex = (index + 1) % liveHistoryLength;
                const auto fraction = (float) (wrapped - (double) index);

                const auto a = liveHistory.getSample (0, index) * (1.0f - fraction)
                             + liveHistory.getSample (0, nextIndex) * fraction;
                const auto b = liveHistory.getSample (1, index) * (1.0f - fraction)
                             + liveHistory.getSample (1, nextIndex) * fraction;

                const auto windowPosition = (float) grain.age / (float) juce::jmax (1, grain.length);
                const auto windowGain = window[(size_t) juce::jlimit (0, (int) window.size() - 1,
                                                                      (int) (windowPosition * (float) (window.size() - 1)))];
                const auto gain = grain.amplitude * windowGain * liveGrainLevel;

                liveLeft += a * gain * grain.panL;
                liveRight += b * gain * grain.panR;

                grain.position += grain.rate;

                if (++grain.age >= grain.length)
                    grain.active = false;
                else if (grain.position >= (double) liveHistoryLength)
                    grain.position -= (double) liveHistoryLength;
            }

            left[sample] += liveLeft;
            right[sample] += liveRight;
        }
    }

    activeGrains.store (grainCount, std::memory_order_relaxed);

    // Capture the output pointers were taken at sample 0; `output` is the full
    // block buffer supplied by the processor.
    juce::ignoreUnused (maximumBlock);
}

} // namespace duplik8
