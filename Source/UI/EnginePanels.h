#pragma once

#include "Duplik8Theme.h"
#include "LabeledKnob.h"
#include "Plugin/PluginProcessor.h"

namespace duplik8
{

class EngineAPanel final : public juce::Component
{
public:
    explicit EngineAPanel (Duplik8AudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Duplik8AudioProcessor& processor;
    ToggleChip powerChip;
    ChoiceBox emphasisBox;
    ChoiceBox rangeBox;
    ChoiceBox scaleRootBox;
    ChoiceBox scaleBox;
    std::array<std::unique_ptr<Knob>, 14> knobs;
};

//==============================================================================
class SlotEditor final : public juce::Component, private juce::Timer
{
public:
    explicit SlotEditor (Duplik8AudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebind();

    Duplik8AudioProcessor& processor;
    int selectedSlot = -1;
    std::array<juce::TextButton, params::numSlots> slotButtons;
    std::array<std::unique_ptr<Knob>, 7> knobs;
    std::unique_ptr<ChoiceBox> motionBox;
};

//==============================================================================
class EngineBPanel final : public juce::Component
{
public:
    explicit EngineBPanel (Duplik8AudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Duplik8AudioProcessor& processor;
    ToggleChip powerChip;
    ChoiceBox motionBox;
    SlotEditor slotEditor;
    std::array<std::unique_ptr<Knob>, 12> knobs;
};

} // namespace duplik8
