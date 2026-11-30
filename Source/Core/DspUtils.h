#pragma once

#include "Plugin/ParameterIDs.h"

#include <juce_dsp/juce_dsp.h>

#include <array>
#include <cmath>

namespace duplik8
{

//==============================================================================
inline constexpr int fftOrder = 11;
inline constexpr int fftSize = 1 << fftOrder;   // 2048
inline constexpr int hopSize = fftSize / 4;     // 512
inline constexpr int numBins = fftSize / 2 + 1;
inline constexpr int maxHarmonics = 64;

inline constexpr double twoPi = juce::MathConstants<double>::twoPi;

//==============================================================================
inline float decibelsToGain (float db) noexcept
{
    return db <= -100.0f ? 0.0f : std::pow (10.0f, db * 0.05f);
}

inline float gainToDecibels (float gain) noexcept
{
    return gain <= 1.0e-7f ? -100.0f : 20.0f * std::log10 (gain);
}

inline float softLimit (float x, float ceiling = 1.0f) noexcept
{
    const auto limit = juce::jmax (1.0e-4f, ceiling);
    const auto magnitude = std::abs (x);
    const auto knee = limit * 0.7f;

    if (magnitude <= knee)
        return x;

    const auto shaped = knee + (limit - knee) * (float) std::tanh ((magnitude - knee) / juce::jmax (1.0e-4f, limit - knee));
    return x < 0.0f ? -shaped : shaped;
}

inline float fastTanh (float x) noexcept
{
    const auto x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

//==============================================================================
/** A 4096-point sine table with linear interpolation. */
inline float sineLookup (float phase01) noexcept
{
    static const auto table = []
    {
        std::array<float, 4096> values {};
        for (size_t i = 0; i < values.size(); ++i)
            values[i] = (float) std::sin (twoPi * (double) i / (double) values.size());
        return values;
    }();

    phase01 -= std::floor (phase01);
    const auto position = phase01 * (float) table.size();
    const auto index = (size_t) position;
    const auto fraction = position - (float) index;
    const auto a = table[index % table.size()];
    const auto b = table[(index + 1) % table.size()];
    return a + (b - a) * fraction;
}

//==============================================================================
inline double midiNoteToHz (double note) noexcept
{
    return 440.0 * std::pow (2.0, (note - 69.0) / 12.0);
}

inline double hzToMidiNote (double hz) noexcept
{
    return hz <= 0.0 ? 0.0 : 69.0 + 12.0 * std::log2 (hz / 440.0);
}

inline juce::String noteNameForHz (double hz)
{
    if (hz <= 0.0)
        return "--";

    const auto midi = hzToMidiNote (hz);
    const auto rounded = (int) std::lround (midi);
    const auto cents = (int) std::lround ((midi - (double) rounded) * 100.0);
    const auto pc = ((rounded % 12) + 12) % 12;
    const auto octave = rounded / 12 - 1;

    return juce::String (params::noteNames[pc]) + juce::String (octave)
         + (cents == 0 ? juce::String() : (cents > 0 ? " +" : " ") + juce::String (cents) + "c");
}

/** Snaps a frequency to the nearest note of a scale. `amount` 0..1 blends. */
inline float snapToScale (float hz, int rootPitchClass, int scaleIndex, float amount) noexcept
{
    if (hz <= 0.0f || amount <= 0.0001f)
        return hz;

    const auto midi = hzToMidiNote ((double) hz);
    const auto nearest = (int) std::lround (midi);
    const auto safeScale = juce::jlimit (0, params::scaleCount - 1, scaleIndex);

    int bestNote = nearest;
    double bestDistance = 1.0e9;

    for (int offset = -6; offset <= 6; ++offset)
    {
        const auto candidate = nearest + offset;
        const auto pc = ((candidate % 12) + 12) % 12;
        const auto relative = ((pc - rootPitchClass) % 12 + 12) % 12;

        if (params::scaleMasks[(size_t) safeScale][(size_t) relative])
        {
            const auto distance = std::abs (midi - (double) candidate);

            if (distance < bestDistance)
            {
                bestDistance = distance;
                bestNote = candidate;
            }
        }
    }

    const auto snappedHz = (float) midiNoteToHz ((double) bestNote);
    const auto ratio = snappedHz / hz;
    return hz * (float) std::pow ((double) ratio, (double) juce::jlimit (0.0f, 1.0f, amount));
}

//==============================================================================
inline float computeRms (const float* samples, int numSamples) noexcept
{
    if (samples == nullptr || numSamples <= 0)
        return 0.0f;

    double sum = 0.0;

    for (int i = 0; i < numSamples; ++i)
        sum += (double) samples[i] * (double) samples[i];

    return (float) std::sqrt (sum / (double) numSamples);
}

inline float computePeak (const float* samples, int numSamples) noexcept
{
    float peak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
        peak = juce::jmax (peak, std::abs (samples[i]));

    return peak;
}

//==============================================================================
/** Exponential one-pole follower with independent attack and release. */
class EnvelopeFollower
{
public:
    void prepare (double sampleRate, float attackMs, float releaseMs)
    {
        setTimes (sampleRate, attackMs, releaseMs);
        value = 0.0f;
    }

    void setTimes (double sampleRate, float attackMs, float releaseMs)
    {
        const auto sr = juce::jmax (1.0, sampleRate);
        attackCoeff = 1.0f - std::exp (-1.0f / (float) (sr * juce::jmax (0.1, (double) attackMs) * 0.001));
        releaseCoeff = 1.0f - std::exp (-1.0f / (float) (sr * juce::jmax (0.1, (double) releaseMs) * 0.001));
    }

    float process (float input) noexcept
    {
        const auto target = std::abs (input);
        const auto coeff = target > value ? attackCoeff : releaseCoeff;
        value += (target - value) * coeff;
        return value;
    }

    float getValue() const noexcept { return value; }
    void reset() noexcept { value = 0.0f; }

private:
    float value = 0.0f;
    float attackCoeff = 0.01f;
    float releaseCoeff = 0.0001f;
};

//==============================================================================
inline void applyPan (float pan, float& leftGain, float& rightGain) noexcept
{
    const auto angle = (juce::jlimit (-1.0f, 1.0f, pan) + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
    leftGain = std::cos (angle);
    rightGain = std::sin (angle);
}

} // namespace duplik8
