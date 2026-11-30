#pragma once

#include "Duplik8Theme.h"
#include "LabeledKnob.h"
#include "Plugin/PluginProcessor.h"

namespace duplik8
{

class XYPad final : public juce::Component, private juce::Timer
{
public:
    explicit XYPad (Duplik8AudioProcessor&);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void setFromPoint (juce::Point<float>);

    Duplik8AudioProcessor& processor;
    float x = 50.0f;
    float y = 50.0f;
};

//==============================================================================
class PerformancePanel final : public juce::Component, private juce::Timer
{
public:
    explicit PerformancePanel (Duplik8AudioProcessor&);
    ~PerformancePanel() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    Duplik8AudioProcessor& processor;
    XYPad pad;
    std::array<std::unique_ptr<Knob>, 4> macros;
    Knob aLevelKnob;
    Knob bLevelKnob;
    ToggleChip aMuteChip;
    ToggleChip bMuteChip;
    std::array<std::unique_ptr<ModSourceChip>, 10> chips;
};

} // namespace duplik8
