#pragma once

#include "Duplik8Theme.h"
#include "HarmonicOrbit.h"
#include "Plugin/PluginProcessor.h"

namespace duplik8
{

class SpectralDisplay final : public juce::Component, private juce::Timer
{
public:
    explicit SpectralDisplay (Duplik8AudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawSpectrum (juce::Graphics&, juce::Rectangle<float>);

    Duplik8AudioProcessor& processor;
    SpectrumSnapshot snapshot;
    std::array<float, 32> harmonics {};
    HarmonicOrbit orbit;
    float peakHold = 0.0f;
    float peakHoldDecay = 0.0f;
};

} // namespace duplik8
