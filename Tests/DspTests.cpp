#include "Core/AudioCaptureEngine.h"
#include "Core/CaptureManager8.h"
#include "Core/ModulationEngine.h"
#include "Core/PitchTracker.h"
#include "Core/SpectralAnalyzer.h"
#include "Effects/EffectsRack.h"
#include "Engines/MutationMatrix.h"
#include "Engines/ReconstructEngine.h"
#include "Engines/SustainEngine.h"
#include "Plugin/Parameters.h"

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

    void fillSine (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                   double& phase, double frequency, float amplitude)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const auto value = amplitude * (float) std::sin (phase);
            phase += juce::MathConstants<double>::twoPi * frequency / 48000.0;

            for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
                buffer.setSample (channel, startSample + i, channel == 0 ? value : value * 0.92f);
        }
    }

    float rms (const juce::AudioBuffer<float>& buffer)
    {
        double sum = 0.0;
        int count = 0;

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const auto value = (double) buffer.getSample (channel, i);
                sum += value * value;
                ++count;
            }

        return count > 0 ? (float) std::sqrt (sum / (double) count) : 0.0f;
    }

    bool finite (const juce::AudioBuffer<float>& buffer)
    {
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                if (! std::isfinite (buffer.getSample (channel, i)))
                    return false;

        return true;
    }
}

int main()
{
    using namespace duplik8;

    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 512;

    // ---- Pitch tracker ---------------------------------------------------
    {
        PitchTracker tracker;
        tracker.prepare (sampleRate);
        juce::AudioBuffer<float> buffer (1, blockSize);
        double phase = 0.0;

        for (int block = 0; block < 150; ++block)
        {
            fillSine (buffer, 0, blockSize, phase, 220.0, 0.5f);
            tracker.pushBlock (buffer.getReadPointer (0), blockSize);

            if (block % 2 == 1)
                tracker.analyse (1);
        }

        check (std::abs (tracker.getFrequency() - 220.0f) < 2.0f,
               "pitch tracker locks to 220 Hz (got " + juce::String (tracker.getFrequency(), 2) + ")");
        check (tracker.getConfidence() > 0.7f, "pitch tracker reports high confidence");
    }

    // ---- Spectrum --------------------------------------------------------
    {
        SpectralAnalyzer analyzer;
        analyzer.prepare (sampleRate);
        juce::AudioBuffer<float> buffer (1, blockSize);
        double phase = 0.0;

        for (int block = 0; block < 40; ++block)
        {
            fillSine (buffer, 0, blockSize, phase, 440.0, 0.6f);
            analyzer.processBlock (buffer.getReadPointer (0), blockSize, 440.0f, 0.95f);
        }

        SpectrumSnapshot snapshot;
        analyzer.getSnapshot (snapshot);
        check (snapshot.rms > 0.2f, "spectrum analyser reports RMS");
        check (snapshot.harmonicCount > 4, "spectrum analyser reports harmonics");
        check (snapshot.fundamental > 400.0f && snapshot.fundamental < 480.0f,
               "spectrum snapshot carries the fundamental");
    }

    // ---- Capture ---------------------------------------------------------
    {
        AudioCaptureEngine capture;
        capture.prepare (sampleRate, 2.0);
        capture.startCapture (0.2, false);

        juce::AudioBuffer<float> buffer (2, blockSize);
        double phase = 0.0;

        for (int block = 0; block < 40; ++block)
        {
            fillSine (buffer, 0, blockSize, phase, 330.0, 0.4f);
            capture.processInput (buffer, blockSize);
        }

        check (capture.isReady(), "capture engine finishes a 200 ms capture");
        check (capture.getLengthSamples() > 9000, "capture length is close to 200 ms");

        const auto peaks = capture.getPeaks();
        auto maximum = 0.0f;

        for (const auto value : peaks)
            maximum = juce::jmax (maximum, value);

        check (maximum > 0.1f, "capture peak map contains audio");
    }

    // ---- Capture manager -------------------------------------------------
    {
        CaptureManager8 manager;
        manager.prepare (sampleRate);
        params::CaptureParams captureParams;
        captureParams.mode = 0;
        captureParams.thresholdDb = -40.0f;
        captureParams.lengthSeconds = 0.25f;
        captureParams.autoAdvance = true;

        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::AudioBuffer<float> empty;
        double phase = 0.0;

        for (int block = 0; block < 60; ++block)
        {
            fillSine (buffer, 0, blockSize, phase, 180.0, 0.5f);
            manager.process (buffer, empty, blockSize, captureParams);
        }

        check (manager.getReadyCount() >= 1, "threshold capture fills a slot");
    }

    // ---- Reconstruct -----------------------------------------------------
    {
        ReconstructEngine engine;
        engine.prepare (sampleRate, blockSize);

        params::ReconstructParams reconstructParams;
        reconstructParams.on = true;
        reconstructParams.morph = 100.0f;
        reconstructParams.emphasis = 2;
        reconstructParams.split = 50.0f;
        reconstructParams.formant = 0.0f;
        reconstructParams.density = 90.0f;
        reconstructParams.comp = 20.0f;
        reconstructParams.fundBoostDb = 3.0f;
        reconstructParams.root = 0.0f;
        reconstructParams.color = 0.0f;
        reconstructParams.range = 1;
        reconstructParams.shape = 0.0f;
        reconstructParams.orbitGain.fill (1.0f);

        juce::AudioBuffer<float> input (2, blockSize);
        juce::AudioBuffer<float> output (2, blockSize);
        double phase = 0.0;
        auto outputRms = 0.0f;

        for (int block = 0; block < 120; ++block)
        {
            fillSine (input, 0, blockSize, phase, 220.0, 0.45f);
            engine.process (input, output, blockSize, reconstructParams, 220.0f, 0.95f);

            if (block > 20)
                outputRms = juce::jmax (outputRms, rms (output));
        }

        check (finite (output), "reconstruct output stays finite");
        check (outputRms > 0.02f, "reconstruct output is audible (" + juce::String (outputRms, 4) + ")");

        std::array<float, 32> harmonics {};
        engine.getHarmonicDisplay (harmonics);
        auto harmonicMax = 0.0f;

        for (const auto value : harmonics)
            harmonicMax = juce::jmax (harmonicMax, value);

        check (harmonicMax > 0.1f, "reconstruct exposes harmonic display data");
    }

    // ---- Sustain ---------------------------------------------------------
    {
        CaptureManager8 captures;
        captures.prepare (sampleRate);

        params::CaptureParams captureParams;
        captureParams.mode = 1;
        captureParams.lengthSeconds = 0.35f;
        captures.requestCapture (0, false);

        juce::AudioBuffer<float> input (2, blockSize);
        juce::AudioBuffer<float> empty;
        double phase = 0.0;

        for (int block = 0; block < 60; ++block)
        {
            fillSine (input, 0, blockSize, phase, 146.83, 0.4f);
            captures.process (input, empty, blockSize, captureParams);
        }

        check (captures.getSlot (0).isReady(), "sustain capture holds a slot");

        SustainEngine sustain;
        sustain.prepare (sampleRate, blockSize);

        params::SustainParams sustainParams;
        sustainParams.on = true;
        sustainParams.additive = 70.0f;
        sustainParams.granular = 80.0f;
        sustainParams.blend = 40.0f;
        sustainParams.duration = 100.0f;
        sustainParams.decay = 12.0f;
        sustainParams.grainSizeMs = 120.0f;
        sustainParams.density = 55.0f;
        sustainParams.position = 50.0f;
        sustainParams.scan = 20.0f;
        sustainParams.motion = 1;
        sustainParams.motionRate = 0.3f;
        sustainParams.spread = 70.0f;
        sustainParams.transient = 50.0f;
        sustainParams.slots[0].level = 85.0f;

        juce::AudioBuffer<float> output (2, blockSize);
        auto sustainRms = 0.0f;

        for (int block = 0; block < 120; ++block)
        {
            output.clear();
            sustain.process (captures, output, blockSize, sustainParams, false);

            if (block > 10)
                sustainRms = juce::jmax (sustainRms, rms (output));
        }

        check (finite (output), "sustain output stays finite");
        check (sustainRms > 0.002f, "sustain engine produces a held texture (" + juce::String (sustainRms, 4) + ")");
    }

    // ---- Modulation ------------------------------------------------------
    {
        ModulationEngine mod;
        mod.prepare (sampleRate);

        params::ModParams modParams;
        modParams.lfo[0].rate = 2.0f;
        modParams.lfo[0].shape = 0;
        modParams.routes[0].source = (int) params::ModSource::lfo1;
        modParams.routes[0].destination = (int) params::ModDest::aMorph;
        modParams.routes[0].depth = 100.0f;

        std::array<float, params::numSlots> slotEnvelopes {};
        auto destination = 0.0f;

        for (int block = 0; block < 80; ++block)
        {
            mod.processBlock (modParams, 0.4f, 120.0, blockSize, slotEnvelopes);
            destination = juce::jmax (destination, std::abs (mod.getDestinationValue ((int) params::ModDest::aMorph)));
        }

        check (std::abs (mod.getSourceValue ((int) params::ModSource::lfo1)) <= 1.01f,
               "LFO source stays in range");
        check (destination > 0.1f, "modulation routes reach their destination");
    }

    // ---- Effects ---------------------------------------------------------
    {
        EffectsRack effects;
        effects.prepare (sampleRate, blockSize);

        params::FxParams fx;
        fx.filterOn = true;
        fx.driveOn = true;
        fx.drive = 40.0f;
        fx.feedback = 35.0f;
        fx.spaceOn = true;
        fx.reverbMix = 25.0f;
        fx.width = 140.0f;
        fx.dynamics = 35.0f;
        fx.limiter = true;
        fx.mix = 100.0f;

        std::array<float, params::numModDests> modulation {};

        juce::AudioBuffer<float> buffer (2, blockSize);
        double phase = 0.0;
        auto maximum = 0.0f;

        for (int block = 0; block < 80; ++block)
        {
            fillSine (buffer, 0, blockSize, phase, 330.0, 0.35f);
            effects.process (buffer, blockSize, fx, modulation);
            maximum = juce::jmax (maximum, buffer.getMagnitude (0, 0, blockSize));
        }

        check (finite (buffer), "effects chain stays finite");
        check (maximum <= 1.05f, "limiter keeps the chain bounded");
    }

    // ---- Mutation matrix -------------------------------------------------
    {
        MutationMatrix matrix;
        matrix.prepare (sampleRate, blockSize);

        params::MatrixParams matrixParams;
        matrixParams.depth = 100.0f;
        matrixParams.routes[0].source = (int) params::MatrixSource::input;
        matrixParams.routes[0].destination = (int) params::MatrixDest::engineBIn;
        matrixParams.routes[0].depth = 100.0f;

        juce::AudioBuffer<float> input (2, blockSize);
        juce::AudioBuffer<float> a (2, blockSize);
        juce::AudioBuffer<float> b (2, blockSize);
        juce::AudioBuffer<float> aOut (2, blockSize);
        juce::AudioBuffer<float> bOut (2, blockSize);
        double phase = 0.0;

        fillSine (input, 0, blockSize, phase, 220.0, 0.25f);
        aOut.clear();
        bOut.clear();
        matrix.beginBlock (blockSize, input, matrixParams);
        matrix.makeAInput (input, a, matrixParams);
        matrix.makeBInput (input, aOut, b, matrixParams);

        check (b.getMagnitude (0, 0, blockSize) > input.getMagnitude (0, 0, blockSize) * 1.5f,
               "matrix route feeds the B input");

        matrix.commitBlock (aOut, bOut, b, blockSize, matrixParams);
        check (matrix.getDestinationControl ((int) params::MatrixDest::filter) >= 0.0f,
               "matrix destination control is readable");
    }

    std::cout << (failures == 0 ? "ALL DSP TESTS PASSED" : "DSP TESTS FAILED") << '\n';
    return failures == 0 ? 0 : 1;
}
