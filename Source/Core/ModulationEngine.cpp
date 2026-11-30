#include "ModulationEngine.h"

namespace duplik8
{

void ModulationEngine::prepare (double newSampleRate)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    reset();
}

void ModulationEngine::reset()
{
    lfos.fill ({});
    jitters.fill ({});
    sequencers.fill ({});
    envelope = 0.0f;
    randomValue = 0.0f;
    randomPhase = 0.0;
    randomState = 0x51f15eedu;

    for (auto& value : sourceValues)
        value.store (0.0f);

    for (auto& value : destinationValues)
        value.store (0.0f);

    for (auto& value : lfoDisplay)
        value.store (0.0f);

    for (auto& value : seqStep)
        value.store (0);
}

juce::uint32 ModulationEngine::nextRandom() noexcept
{
    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    randomState ^= randomState << 5;
    return randomState;
}

float ModulationEngine::shapeLfo (int shape, double phase) noexcept
{
    phase -= std::floor (phase);

    switch (juce::jlimit (0, params::lfoShapeCount - 1, shape))
    {
        case 0: return (float) std::sin (twoPi * phase);
        case 1: return (float) (1.0 - 4.0 * std::abs (phase - 0.5));
        case 2: return (float) (2.0 * phase - 1.0);
        case 3: return phase < 0.5 ? 1.0f : -1.0f;
        default: return 0.0f;
    }
}

void ModulationEngine::rebuildPattern (SeqState& state, const params::SeqParams& p, int index)
{
    const auto steps = juce::jlimit (2, 16, p.steps);

    for (int step = 0; step < 16; ++step)
    {
        const auto proportion = steps > 1 ? (double) step / (double) (steps - 1) : 0.0;
        auto value = 0.0f;

        switch (juce::jlimit (0, params::seqPatternCount - 1, p.pattern))
        {
            case 0: value = (float) (proportion * 2.0 - 1.0); break;
            case 1: value = (float) std::sin (twoPi * (double) step / (double) steps); break;
            case 2: value = (step % 2 == 0) ? 1.0f : -1.0f; break;
            case 3: value = (float) ((nextRandom() % 2000) / 1000.0 - 1.0); break;
            case 4: value = (step % juce::jmax (1, steps / 2) == 0) ? 1.0f : -0.65f; break;
            default: break;
        }

        state.pattern[(size_t) step] = value;
    }

    state.patternReady = true;
    state.patternSteps = steps;
    state.patternMode = juce::jlimit (0, params::seqPatternCount - 1, p.pattern);
    state.step = juce::jlimit (0, steps - 1, state.step);
}

void ModulationEngine::processBlock (const params::ModParams& p,
                                     float inputPeak,
                                     double bpm,
                                     int numSamples,
                                     const std::array<float, params::numSlots>& slotEnvelopes)
{
    if (numSamples <= 0)
        return;

    const auto dt = (double) numSamples / juce::jmax (8000.0, sampleRate);
    const auto safeBpm = juce::jlimit (20.0, 300.0, bpm);

    std::array<float, params::numModSources> sources {};
    sources[(size_t) params::ModSource::none] = 0.0f;

    // ---- LFOs ------------------------------------------------------------
    for (int index = 0; index < 4; ++index)
    {
        const auto& settings = p.lfo[(size_t) index];
        auto& state = lfos[(size_t) index];

        auto rate = settings.rate;

        if (settings.sync)
            rate = (float) ((safeBpm / 60.0) / juce::jmax (0.01, params::divisionBeats (settings.division)));

        state.phase += (double) rate * dt;
        state.phase -= std::floor (state.phase);

        const auto displayPhase = state.phase + (double) settings.phase / 360.0;
        auto value = 0.0f;

        if (settings.shape == 4 || settings.shape == 5)
        {
            if (! state.initialised || state.phase < (double) rate * dt)
            {
                state.sampleHold = (float) ((nextRandom() % 2000) / 1000.0 - 1.0);
                state.smoothTarget = state.sampleHold;
                state.initialised = true;
            }

            if (settings.shape == 4)
            {
                value = state.sampleHold;
            }
            else
            {
                const auto coeff = 1.0f - std::exp (-(float) dt / 0.18f);
                state.smoothValue += (state.smoothTarget - state.smoothValue) * coeff;
                value = state.smoothValue;
            }
        }
        else
        {
            value = shapeLfo (settings.shape, displayPhase);
        }

        sources[(size_t) params::ModSource::lfo1 + (size_t) index] = value;
        lfoDisplay[(size_t) index].store (value, std::memory_order_relaxed);
    }

    // ---- Jitter ----------------------------------------------------------
    for (int index = 0; index < 2; ++index)
    {
        const auto& settings = p.jitter[(size_t) index];
        auto& state = jitters[(size_t) index];

        state.phase += (double) juce::jmax (0.01f, settings.rate) * dt;

        if (state.phase >= 1.0)
        {
            state.phase -= std::floor (state.phase);
            state.target = (float) ((nextRandom() % 2000) / 1000.0 - 1.0);
        }

        if (settings.mode == 0)
        {
            const auto time = 0.002f + (1.0f - juce::jlimit (0.0f, 1.0f, settings.smooth / 100.0f)) * 0.25f;
            const auto coeff = 1.0f - std::exp (-(float) dt / time);
            state.value += (state.target - state.value) * coeff;
        }
        else
        {
            state.value = state.target;
        }

        sources[(size_t) params::ModSource::jitter1 + (size_t) index] = state.value;
    }

    // ---- Sequencers ------------------------------------------------------
    for (int index = 0; index < 2; ++index)
    {
        auto& settings = p.seq[(size_t) index];
        auto& state = sequencers[(size_t) index];

        if (! state.patternReady || state.patternSteps != settings.steps
            || state.patternMode != settings.pattern)
            rebuildPattern (state, settings, index);

        state.phase += (double) juce::jmax (0.01f, settings.rate) * dt;

        if (state.phase >= 1.0)
        {
            state.phase -= std::floor (state.phase);
            state.step = (state.step + 1) % juce::jlimit (2, 16, settings.steps);

            const auto chance = juce::jlimit (0.0f, 1.0f, settings.probability / 100.0f);

            if (chance >= 0.999f || (float) (nextRandom() % 1000) / 1000.0f < chance)
                state.target = state.pattern[(size_t) state.step];
            else
                state.target = 0.0f;
        }

        const auto glideTime = 0.001f + juce::jlimit (0.0f, 1.0f, settings.glide / 100.0f) * 0.4f;
        const auto coeff = 1.0f - std::exp (-(float) dt / glideTime);
        state.value += (state.target - state.value) * coeff;

        sources[(size_t) params::ModSource::seq1 + (size_t) index] = state.value;
        seqStep[(size_t) index].store (state.step, std::memory_order_relaxed);
    }

    // ---- Envelope follower ----------------------------------------------
    const auto sensitivity = juce::jlimit (0.0f, 1.0f, p.envSensitivity / 100.0f);
    const auto target = juce::jlimit (0.0f, 1.0f, inputPeak * (0.5f + sensitivity * 7.5f));
    const auto& time = target > envelope ? p.envAttackMs : p.envReleaseMs;
    const auto coeff = 1.0f - std::exp (-(float) dt / (juce::jmax (1.0f, time) * 0.001f));
    envelope += (target - envelope) * coeff;
    sources[(size_t) params::ModSource::envelope] = envelope;

    // ---- Macros and XY ---------------------------------------------------
    for (int index = 0; index < 4; ++index)
        sources[(size_t) params::ModSource::macro1 + (size_t) index]
            = juce::jlimit (0.0f, 1.0f, p.macros[(size_t) index] / 100.0f);

    sources[(size_t) params::ModSource::xyX] = juce::jlimit (-1.0f, 1.0f, (p.xyX / 50.0f) - 1.0f);
    sources[(size_t) params::ModSource::xyY] = juce::jlimit (-1.0f, 1.0f, (p.xyY / 50.0f) - 1.0f);

    for (int slot = 0; slot < params::numSlots; ++slot)
        sources[(size_t) params::ModSource::slot1 + (size_t) slot]
            = juce::jlimit (0.0f, 1.0f, slotEnvelopes[(size_t) slot]);

    randomPhase += dt * 2.0;

    if (randomPhase >= 1.0)
    {
        randomPhase -= std::floor (randomPhase);
        randomValue = (float) ((nextRandom() % 2000) / 1000.0 - 1.0);
    }

    sources[(size_t) params::ModSource::random] = randomValue;

    // ---- Routes ----------------------------------------------------------
    std::array<float, params::numModDests> destinations {};

    for (const auto& route : p.routes)
    {
        const auto source = juce::jlimit (0, params::numModSources - 1, route.source);
        const auto dest = juce::jlimit (0, params::numModDests - 1, route.destination);
        const auto depth = juce::jlimit (-1.0f, 1.0f, route.depth / 100.0f);

        if (source > 0 && dest > 0)
            destinations[(size_t) dest] += sources[(size_t) source] * depth;
    }

    for (int i = 0; i < params::numModSources; ++i)
        sourceValues[(size_t) i].store (sources[(size_t) i], std::memory_order_relaxed);

    for (int i = 0; i < params::numModDests; ++i)
        destinationValues[(size_t) i].store (juce::jlimit (-1.5f, 1.5f, destinations[(size_t) i]),
                                             std::memory_order_relaxed);
}

float ModulationEngine::getSourceValue (int sourceIndex) const noexcept
{
    return sourceValues[(size_t) juce::jlimit (0, params::numModSources - 1, sourceIndex)]
        .load (std::memory_order_relaxed);
}

float ModulationEngine::getDestinationValue (int destIndex) const noexcept
{
    return destinationValues[(size_t) juce::jlimit (0, params::numModDests - 1, destIndex)]
        .load (std::memory_order_relaxed);
}

float ModulationEngine::getLfoDisplay (int lfoIndex) const noexcept
{
    return lfoDisplay[(size_t) juce::jlimit (0, 3, lfoIndex)].load (std::memory_order_relaxed);
}

int ModulationEngine::getSequencerStep (int seqIndex) const noexcept
{
    return seqStep[(size_t) juce::jlimit (0, 1, seqIndex)].load (std::memory_order_relaxed);
}

} // namespace duplik8
