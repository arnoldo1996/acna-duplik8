#pragma once

#include "Duplik8Theme.h"
#include "LabeledKnob.h"
#include "Plugin/PluginProcessor.h"

namespace duplik8
{

class CaptureCell final : public juce::Component
{
public:
    CaptureCell (Duplik8AudioProcessor&, int slotIndex);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    Duplik8AudioProcessor& processor;
    int slotIndex = 0;
    juce::TextButton muteButton { "M" };
    juce::TextButton soloButton { "S" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> soloAttachment;
};

//==============================================================================
class CaptureGrid final : public juce::Component, private juce::Timer
{
public:
    explicit CaptureGrid (Duplik8AudioProcessor&);
    ~CaptureGrid() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    Duplik8AudioProcessor& processor;
    std::array<std::unique_ptr<CaptureCell>, params::numSlots> cells;
    ChoiceBox modeBox;
    ChoiceBox sourceBox;
    Knob thresholdKnob;
    Knob lengthKnob;
    ToggleChip freezeChip;
    juce::TextButton captureButton { "CAPTURE" };
    juce::TextButton clearButton { "CLEAR ALL" };
};

} // namespace duplik8
