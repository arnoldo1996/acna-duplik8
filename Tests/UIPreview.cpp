#include "Plugin/PluginEditor.h"
#include "Plugin/PluginProcessor.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <cmath>
#include <iostream>

namespace
{
    void fillBuffer (juce::AudioBuffer<float>& buffer, double& phase, double frequency,
                     float amplitude, float noise)
    {
        juce::Random random (0x51f15eed);

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            auto left = 0.0f;
            auto right = 0.0f;

            for (int harmonic = 1; harmonic <= 7; ++harmonic)
            {
                const auto h = (double) harmonic;
                const auto gain = amplitude / std::pow (h, 1.15);
                const auto value = (float) (gain * std::sin (phase * h
                                                             + 0.25 * h
                                                             + 0.12 * std::sin (phase * 0.23)));
                left += value * (0.85f + 0.15f * (float) std::sin ((double) harmonic));
                right += value * (0.85f + 0.15f * (float) std::cos ((double) harmonic * 0.7));
            }

            left += noise * (random.nextFloat() * 2.0f - 1.0f);
            right += noise * (random.nextFloat() * 2.0f - 1.0f);

            buffer.setSample (0, i, left);
            buffer.setSample (1, i, right);

            phase += juce::MathConstants<double>::twoPi * frequency / 48000.0;
        }
    }

    bool writeSnapshot (juce::AudioProcessorEditor& editor, const juce::File& file)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (220);
        const auto image = editor.createComponentSnapshot (editor.getLocalBounds(), true, 1.0f);
        file.deleteFile();
        auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream());

        if (stream == nullptr)
            return false;

        juce::PNGImageFormat png;
        return png.writeImageToStream (image, *stream);
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;

    duplik8::Duplik8AudioProcessor processor;
    processor.setPlayConfigDetails (2, 2, 48000.0, 512);
    processor.prepareToPlay (48000.0, 512);

    processor.setParameterRealValue (duplik8::params::id::captureMode, 1.0f);
    processor.setParameterRealValue (duplik8::params::id::captureLength, 1.4f);
    processor.setParameterRealValue (duplik8::params::id::captureThreshold, -42.0f);
    processor.setParameterRealValue (duplik8::params::id::aMorph, 100.0f);
    processor.setParameterRealValue (duplik8::params::id::aDensity, 90.0f);
    processor.setParameterRealValue (duplik8::params::id::aSplit, 62.0f);
    processor.setParameterRealValue (duplik8::params::id::aFormant, 3.0f);
    processor.setParameterRealValue (duplik8::params::id::aShape, 38.0f);
    processor.setParameterRealValue (duplik8::params::id::bAdditive, 68.0f);
    processor.setParameterRealValue (duplik8::params::id::bGranular, 82.0f);
    processor.setParameterRealValue (duplik8::params::id::bBlend, 48.0f);
    processor.setParameterRealValue (duplik8::params::id::bDensity, 58.0f);
    processor.setParameterRealValue (duplik8::params::id::bGrainSize, 150.0f);
    processor.setParameterRealValue (duplik8::params::id::bSpread, 82.0f);
    processor.setParameterRealValue (duplik8::params::id::fxReverbMix, 31.0f);
    processor.setParameterRealValue (duplik8::params::id::fxWidth, 128.0f);
    processor.setParameterRealValue (duplik8::params::id::orbitAnimate, 24.0f);

    processor.setOrbitGain (0, 1.7f);
    processor.setOrbitGain (1, 1.35f);
    processor.setOrbitGain (2, 0.75f);
    processor.setOrbitGain (3, 1.55f);
    processor.setOrbitGain (4, 0.95f);
    processor.setOrbitGain (5, 1.25f);
    processor.setOrbitGain (6, 0.7f);
    processor.setOrbitGain (7, 1.4f);

    // Demonstrate preset morphing with two distinct harmonic states.
    processor.captureMorphSnapshot (0);
    processor.setParameterRealValue (duplik8::params::id::aFormant, 9.0f);
    processor.setParameterRealValue (duplik8::params::id::aSplit, 82.0f);
    processor.setParameterRealValue (duplik8::params::id::bBlend, 72.0f);
    processor.setParameterRealValue (duplik8::params::id::orbitTilt, 42.0f);
    processor.captureMorphSnapshot (1);
    processor.setMorphAmount (0.35f);

    juce::AudioBuffer<float> block (2, 512);
    juce::MidiBuffer midi;

    // Fill a few slots with contrasting material.
    const std::array<double, 4> notes { 110.0, 146.83, 164.81, 220.0 };

    for (int slot = 0; slot < 4; ++slot)
    {
        processor.requestCapture (slot, false);
        double phase = 0.0;

        for (int blockIndex = 0; blockIndex < 150; ++blockIndex)
        {
            fillBuffer (block, phase, notes[(size_t) slot], 0.34f, 0.015f);
            processor.processBlock (block, midi);
        }

        for (int blockIndex = 0; blockIndex < 20; ++blockIndex)
        {
            fillBuffer (block, phase, notes[(size_t) slot], 0.0f, 0.0f);
            processor.processBlock (block, midi);
        }
    }

    // Run the reconstructed output for a while so the analyser is populated.
    double phase = 0.0;

    for (int blockIndex = 0; blockIndex < 180; ++blockIndex)
    {
        fillBuffer (block, phase, 110.0, 0.32f, 0.0f);
        processor.processBlock (block, midi);
    }

    processor.setParameterRealValue (duplik8::params::id::matrixFeedback, 34.0f);
    processor.setParameterRealValue (duplik8::params::id::matrixDepth, 100.0f);
    processor.setParameterRealValue (duplik8::params::id::matrixSourceID[0], 2.0f);
    processor.setParameterRealValue (duplik8::params::id::matrixDestID[0], 2.0f);
    processor.setParameterRealValue (duplik8::params::id::matrixRouteDepthID[0], 58.0f);
    processor.setParameterRealValue (duplik8::params::id::modSourceID[0], 1.0f);
    processor.setParameterRealValue (duplik8::params::id::modDestID[0], 9.0f);
    processor.setParameterRealValue (duplik8::params::id::modDepthID[0], 45.0f);
    processor.setParameterRealValue (duplik8::params::id::modSourceID[1], 7.0f);
    processor.setParameterRealValue (duplik8::params::id::modDestID[1], 18.0f);
    processor.setParameterRealValue (duplik8::params::id::modDepthID[1], 60.0f);
    processor.setParameterRealValue (duplik8::params::id::lfoSync[0], 1.0f);
    processor.setParameterRealValue (duplik8::params::id::lfoDivision[0], 2.0f);

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());

    if (editor == nullptr)
    {
        std::cerr << "Failed to create editor\n";
        return 1;
    }

    editor->setSize (1360, 900);
    editor->setVisible (true);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (500);

    auto* duplikEditor = dynamic_cast<duplik8::Duplik8AudioProcessorEditor*> (editor.get());

    juce::File outputDirectory = argc > 1
                                     ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])
                                     : juce::File::getCurrentWorkingDirectory().getChildFile ("docs/images");

    outputDirectory.createDirectory();

    const std::array<juce::String, 6> names { "engine_a", "engine_b", "matrix", "modulation", "effects", "presets" };

    for (int panel = 0; panel < 6; ++panel)
    {
        if (duplikEditor != nullptr)
            duplikEditor->showPanel (panel);

        const auto file = outputDirectory.getChildFile ("acna_duplik8_" + names[(size_t) panel] + ".png");

        if (! writeSnapshot (*editor, file))
        {
            std::cerr << "Could not write " << file.getFullPathName() << '\n';
            return 1;
        }

        std::cout << "Wrote " << file.getFullPathName() << '\n';
    }

    editor->setSize (1200, 820);

    if (duplikEditor != nullptr)
        duplikEditor->showPanel (0);

    const auto compactFile = outputDirectory.getChildFile ("acna_duplik8_compact.png");

    if (! writeSnapshot (*editor, compactFile))
        return 1;

    std::cout << "Wrote " << compactFile.getFullPathName() << '\n';

    return 0;
}
