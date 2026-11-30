#pragma once

#include "Duplik8Theme.h"
#include "Plugin/PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace duplik8
{

//==============================================================================
/** Rotary control with a parameter label, formatted value and modulation drop. */
class Knob final : public juce::Component,
                   public juce::DragAndDropTarget,
                   private juce::Timer
{
public:
    Knob (Duplik8AudioProcessor& processor,
          const juce::String& parameterID,
          juce::String displayName,
          juce::Colour accentColour = theme::amber);

    ~Knob() override;

    void setParameterID (const juce::String& parameterID, juce::String displayName = {});
    juce::String getParameterID() const { return parameterId; }

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override;
    void itemDragExit (const SourceDetails&) override;
    void itemDropped (const SourceDetails&) override;

    juce::Slider& getSlider() noexcept { return slider; }

private:
    void timerCallback() override;
    void updateValueText();
    void refreshModulation();

    Duplik8AudioProcessor& processor;
    juce::String parameterId;
    juce::String name;
    juce::Colour accent;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    bool dropHover = false;
    bool modulated = false;
    float modulationValue = 0.0f;
    int timerCounter = 0;
};

//==============================================================================
class ChoiceBox final : public juce::Component
{
public:
    ChoiceBox (Duplik8AudioProcessor& processor,
               const juce::String& parameterID,
               juce::String displayName,
               juce::Colour accentColour = theme::amber);

    ~ChoiceBox() override;

    void setParameterID (const juce::String& parameterID, juce::String displayName = {});
    void paint (juce::Graphics&) override;
    void resized() override;

    juce::ComboBox& getComboBox() noexcept { return combo; }

private:
    Duplik8AudioProcessor& processor;
    juce::String parameterId;
    juce::String name;
    juce::Colour accent;
    juce::ComboBox combo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

//==============================================================================
class ToggleChip final : public juce::Component
{
public:
    ToggleChip (Duplik8AudioProcessor& processor,
                const juce::String& parameterID,
                juce::String displayName,
                juce::Colour accentColour = theme::amber);

    ~ToggleChip() override;

    void setParameterID (const juce::String& parameterID, juce::String displayName = {});
    void resized() override;

    juce::TextButton& getButton() noexcept { return button; }

private:
    Duplik8AudioProcessor& processor;
    juce::String parameterId;
    juce::String name;
    juce::Colour accent;
    juce::TextButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

//==============================================================================
/** Horizontal bipolar depth control used by matrix and modulation routes. */
class MiniSlider final : public juce::Component
{
public:
    MiniSlider (Duplik8AudioProcessor& processor,
                const juce::String& parameterID,
                juce::Colour accentColour = theme::amber);

    ~MiniSlider() override;

    void setParameterID (const juce::String& parameterID);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void updateText();

    Duplik8AudioProcessor& processor;
    juce::String parameterId;
    juce::Colour accent;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    float value = 0.0f;
};

//==============================================================================
/** Draggable modulation source token. Drop it on any Knob. */
class ModSourceChip final : public juce::Component,
                            public juce::SettableTooltipClient,
                            private juce::Timer
{
public:
    ModSourceChip (Duplik8AudioProcessor& processor, int sourceIndex, juce::String label);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

    int getSourceIndex() const noexcept { return sourceIndex; }

private:
    void timerCallback() override;

    Duplik8AudioProcessor& processor;
    int sourceIndex = 0;
    juce::String label;
};

} // namespace duplik8
