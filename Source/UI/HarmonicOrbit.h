#pragma once

#include "Duplik8Theme.h"
#include "LabeledKnob.h"
#include "Plugin/PluginProcessor.h"

namespace duplik8
{

class HarmonicOrbit final : public juce::Component, private juce::Timer
{
public:
    explicit HarmonicOrbit (Duplik8AudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    juce::Rectangle<float> getDialBounds() const;
    int bandForPoint (juce::Point<float> point, float& normalisedRadius) const;

    Duplik8AudioProcessor& processor;
    std::array<float, params::numOrbitBands> gains {};
    int hoverBand = -1;
    int activeBand = -1;
    float dragStartY = 0.0f;
    bool tilting = false;

    juce::TextButton randomButton { "RND" };
    juce::TextButton flatButton { "FLAT" };
    ToggleChip freezeChip;
};

} // namespace duplik8
