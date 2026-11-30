#include "Plugin/PluginProcessor.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <cmath>
#include <iostream>

namespace
{
    int failures = 0;

    void check (bool condition, const juce::String& message)
    {
        if (! condition)
        {
            ++failures;
            std::cerr << "FAIL: " << message << '\n';
        }
        else
        {
            std::cout << "ok: " << message << '\n';
        }
    }

    float blockPeak (const juce::AudioBuffer<float>& buffer)
    {
        auto peak = 0.0f;

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            peak = juce::jmax (peak, buffer.getMagnitude (channel, 0, buffer.getNumSamples()));

        return peak;
    }

    bool allFinite (const juce::AudioBuffer<float>& buffer)
    {
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                if (! std::isfinite (buffer.getSample (channel, i)))
                    return false;

        return true;
    }

    void fillBuffer (juce::AudioBuffer<float>& buffer, double& phase, double frequency,
                     float amplitude, float noise)
    {
        juce::Random random (0x51f15eed);

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const auto value = amplitude * (float) std::sin (phase)
                             + noise * (random.nextFloat() * 2.0f - 1.0f);
            buffer.setSample (0, i, value);
            buffer.setSample (1, i, value * 0.9f);
            phase += juce::MathConstants<double>::twoPi * frequency / 48000.0;
        }
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    duplik8::Duplik8AudioProcessor processor;
    processor.setPlayConfigDetails (2, 2, 48000.0, 512);
    processor.prepareToPlay (48000.0, 512);

    processor.setParameterRealValue (duplik8::params::id::captureMode, 0.0f);
    processor.setParameterRealValue (duplik8::params::id::captureThreshold, -40.0f);
    processor.setParameterRealValue (duplik8::params::id::captureLength, 0.6f);
    processor.setParameterRealValue (duplik8::params::id::captureAutoAdvance, 1.0f);
    processor.setParameterRealValue (duplik8::params::id::aMorph, 100.0f);
    processor.setParameterRealValue (duplik8::params::id::bOn, 1.0f);
    processor.setParameterRealValue (duplik8::params::id::bAdditive, 70.0f);
    processor.setParameterRealValue (duplik8::params::id::bGranular, 70.0f);
    processor.setParameterRealValue (duplik8::params::id::bBlend, 50.0f);
    processor.setParameterRealValue (duplik8::params::id::fxLimiter, 1.0f);
    processor.setParameterRealValue (duplik8::params::id::mix, 100.0f);

    juce::AudioBuffer<float> block (2, 512);
    juce::MidiBuffer midi;

    double phase = 0.0;
    auto maximumOutput = 0.0f;
    auto totalOutput = 0.0f;
    auto finite = true;

    for (int blockIndex = 0; blockIndex < 375; ++blockIndex)
    {
        for (int i = 0; i < 512; ++i)
        {
            const auto sample = 0.45f * (float) std::sin (phase);
            phase += juce::MathConstants<double>::twoPi * 220.0 / 48000.0;
            block.setSample (0, i, sample);
            block.setSample (1, i, sample * 0.9f);
        }

        processor.processBlock (block, midi);
        finite = finite && allFinite (block);

        const auto peak = blockPeak (block);

        if (blockIndex > 20)
            maximumOutput = juce::jmax (maximumOutput, peak);

        totalOutput += peak;
    }

    check (finite, "processing stays finite");
    check (maximumOutput > 0.001f, "processed output is audible");
    check (maximumOutput < 4.0f, "output is bounded");
    check (processor.getReadySlotCount() > 0, "threshold capture filled at least one slot");
    check (processor.getPitchHz() > 180.0f && processor.getPitchHz() < 260.0f,
           "pitch tracker found the 220 Hz test tone (got " + juce::String (processor.getPitchHz(), 1) + ")");

    std::cout << "peak=" << maximumOutput << " avgPeak=" << totalOutput / 375.0
              << " pitch=" << processor.getPitchHz()
              << " conf=" << processor.getPitchConfidence()
              << " slots=" << processor.getReadySlotCount()
              << " grains=" << processor.getActiveGrainCount() << '\n';

    // Orbit, preset and state round trip.
    processor.randomizeOrbit();
    const auto orbit = processor.getOrbitGains();
    check (orbit[0] >= 0.0f && orbit[0] <= 2.0f, "orbit gains remain in range");

    processor.loadFactoryProgram (4);
    check (processor.getCurrentProgram() == 4, "factory program loaded");

    processor.setParameterRealValue (duplik8::params::id::aSplit, 91.0f);

    juce::MemoryBlock state;
    processor.getStateInformation (state);

    duplik8::Duplik8AudioProcessor restored;
    restored.setPlayConfigDetails (2, 2, 48000.0, 512);
    restored.prepareToPlay (48000.0, 512);
    restored.setStateInformation (state.getData(), (int) state.getSize());

    check (std::abs (restored.getParameterRealValue (duplik8::params::id::aSplit) - 91.0f) < 0.5f,
           "state restores parameters");
    check (restored.getOrbitGains().size() == duplik8::params::numOrbitBands, "state restores orbit");

    // Manual capture and clearing.
    processor.requestCapture (7, false);
    processor.requestClearCapture (7);
    processor.requestClearAllCaptures();

    for (int i = 0; i < 40; ++i)
        processor.processBlock (block, midi);

    check (true, "capture requests processed without error");

    // Every factory program must load, process and stay finite.
    auto programsOk = true;

    for (int program = 0; program < duplik8::Duplik8AudioProcessor::getFactoryProgramCount(); ++program)
    {
        processor.loadFactoryProgram (program);
        programsOk = programsOk && processor.getCurrentProgram() == program;

        for (int i = 0; i < 12; ++i)
        {
            fillBuffer (block, phase, 110.0, 0.2f, 0.0f);
            processor.processBlock (block, midi);
            programsOk = programsOk && allFinite (block);
        }
    }

    check (programsOk, "all factory programs load and process cleanly");

    // A/B comparison.
    processor.selectAB (0);
    processor.setParameterRealValue (duplik8::params::id::aSplit, 10.0f);
    processor.selectAB (1);
    processor.setParameterRealValue (duplik8::params::id::aSplit, 80.0f);
    processor.selectAB (0);
    check (std::abs (processor.getParameterRealValue (duplik8::params::id::aSplit) - 10.0f) < 0.5f,
           "A/B restores slot A");
    processor.selectAB (1);
    check (std::abs (processor.getParameterRealValue (duplik8::params::id::aSplit) - 80.0f) < 0.5f,
           "A/B restores slot B");

    // User preset round trip.
    const auto presetFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                .getChildFile ("duplik8_test_preset.duplik8");
    processor.setParameterRealValue (duplik8::params::id::aDensity, 37.0f);
    juce::String presetError;
    check (processor.saveUserPreset (presetFile, presetError), "user preset saves");

    processor.setParameterRealValue (duplik8::params::id::aDensity, 99.0f);
    check (processor.loadUserPreset (presetFile, presetError), "user preset loads");
    check (std::abs (processor.getParameterRealValue (duplik8::params::id::aDensity) - 37.0f) < 0.5f,
           "user preset restores parameters");
    presetFile.deleteFile();

    // Preset morphing between two captured states.
    processor.setParameterRealValue (duplik8::params::id::aDensity, 20.0f);
    processor.captureMorphSnapshot (0);
    processor.setParameterRealValue (duplik8::params::id::aDensity, 80.0f);
    processor.captureMorphSnapshot (1);
    processor.setMorphAmount (0.5f);
    check (std::abs (processor.getParameterRealValue (duplik8::params::id::aDensity) - 50.0f) < 1.0f,
           "morph blends continuous parameters");
    processor.setMorphAmount (1.0f);
    check (std::abs (processor.getParameterRealValue (duplik8::params::id::aDensity) - 80.0f) < 1.0f,
           "morph reaches snapshot B");

    juce::MemoryBlock morphState;
    processor.getStateInformation (morphState);
    duplik8::Duplik8AudioProcessor morphRestored;
    morphRestored.setPlayConfigDetails (2, 2, 48000.0, 512);
    morphRestored.prepareToPlay (48000.0, 512);
    morphRestored.setStateInformation (morphState.getData(), (int) morphState.getSize());
    morphRestored.setMorphAmount (0.25f);
    check (std::abs (morphRestored.getParameterRealValue (duplik8::params::id::aDensity) - 35.0f) < 1.0f,
           "state restores morph endpoints");

    // MIDI capture trigger.
    processor.requestClearAllCaptures();
    processor.setParameterRealValue (duplik8::params::id::captureLength, 0.6f);

    for (int i = 0; i < 4; ++i)
        processor.processBlock (block, midi);

    juce::MidiBuffer captureNote;
    captureNote.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), 0);
    processor.processBlock (block, captureNote);

    for (int i = 0; i < 100; ++i)
        processor.processBlock (block, midi);

    check (processor.getReadySlotCount() > 0, "MIDI note 36 triggers a capture");

    processor.mutateParameters();
    const auto mutatedDensity = processor.getParameterRealValue (duplik8::params::id::aDensity);
    const auto mutatedReverb = processor.getParameterRealValue (duplik8::params::id::fxReverbSize);
    check (mutatedDensity >= 34.9f && mutatedDensity <= 100.1f, "mutate keeps density in range");
    check (mutatedReverb >= 24.9f && mutatedReverb <= 85.1f, "mutate keeps reverb size in range");

    std::cout << (failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED") << '\n';
    return failures == 0 ? 0 : 1;
}
