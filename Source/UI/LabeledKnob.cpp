#include "LabeledKnob.h"

#include "Duplik8LookAndFeel.h"
#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;

//==============================================================================
Knob::Knob (Duplik8AudioProcessor& p, const juce::String& parameterID,
            juce::String displayName, juce::Colour accentColour)
    : processor (p), parameterId (parameterID), name (std::move (displayName)), accent (accentColour)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                juce::MathConstants<float>::pi * 2.8f, true);
    slider.setMouseDragSensitivity (150);
    slider.setVelocityBasedMode (false);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.onValueChange = [this] { updateValueText(); };
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, parameterId, slider);

    if (auto* parameter = processor.parameters.getParameter (parameterId))
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            slider.setDoubleClickReturnValue (true, ranged->convertFrom0to1 (parameter->getDefaultValue()));

    slider.setTooltip (name);
    updateValueText();
    startTimerHz (12);
}

Knob::~Knob()
{
    stopTimer();
}

void Knob::setParameterID (const juce::String& parameterID, juce::String displayName)
{
    if (parameterID == parameterId && displayName.isEmpty())
        return;

    parameterId = parameterID;

    if (displayName.isNotEmpty())
        name = std::move (displayName);

    attachment.reset();
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, parameterId, slider);

    slider.setTooltip (name);
    updateValueText();
    repaint();
}

void Knob::updateValueText()
{
    repaint();
}

void Knob::refreshModulation()
{
    const auto destination = params::modulationDestinationForParameter (parameterId);
    const auto isMod = destination != params::ModDest::none && processor.hasModulationForParameter (parameterId);
    const auto value = destination != params::ModDest::none
                           ? processor.getModDestinationValue ((int) destination)
                           : 0.0f;

    if (isMod != modulated || std::abs (value - modulationValue) > 0.02f)
    {
        modulated = isMod;
        modulationValue = value;
        repaint();
    }
}

void Knob::timerCallback()
{
    refreshModulation();
}

void Knob::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto nameHeight = juce::jlimit (9.0f, 14.0f, bounds.getHeight() * 0.18f);

    g.setFont (mono (juce::jlimit (6.8f, 8.5f, bounds.getHeight() * 0.105f), true));
    g.setColour (muted);
    g.drawText (name.toUpperCase(), getLocalBounds().toFloat().removeFromTop (nameHeight),
                juce::Justification::centred);

    auto valueArea = getLocalBounds().toFloat().removeFromBottom (juce::jlimit (10.0f, 14.0f,
                                                                                getHeight() * 0.17f));

    const auto valueText = params::formatParameter (parameterId, (float) slider.getValue());
    g.setFont (mono (juce::jlimit (7.2f, 9.0f, getHeight() * 0.105f), true));
    g.setColour (accent.withAlpha (0.92f));
    g.drawText (valueText, valueArea, juce::Justification::centred);

    if (modulated)
    {
        const auto knobBounds = getLocalBounds().toFloat().withTrimmedTop (nameHeight)
                                    .withTrimmedBottom (valueArea.getHeight()).reduced (2.0f);
        const auto radius = juce::jmin (knobBounds.getWidth(), knobBounds.getHeight()) * 0.5f;
        const auto centre = knobBounds.getCentre();
        const auto activity = juce::jlimit (0.0f, 1.0f, std::abs (modulationValue));
        juce::Path ring;
        ring.addCentredArc (centre.x, centre.y, radius + 2.5f, radius + 2.5f,
                            0.0f, -0.55f, 0.55f, true);
        g.setColour (magenta.withAlpha (0.35f + activity * 0.6f));
        g.strokePath (ring, juce::PathStrokeType (1.6f));
    }

    if (dropHover)
    {
        g.setColour (magenta.withAlpha (0.85f));
        g.drawRoundedRectangle (bounds.reduced (1.0f), 4.0f, 1.2f);
        g.setColour (magenta.withAlpha (0.08f));
        g.fillRoundedRectangle (bounds.reduced (1.0f), 4.0f);
    }
}

void Knob::resized()
{
    auto area = getLocalBounds();
    const auto nameHeight = juce::jlimit (9, 14, (int) (getHeight() * 0.18f));
    const auto valueHeight = juce::jlimit (10, 14, (int) (getHeight() * 0.17f));
    area.removeFromTop (nameHeight);
    area.removeFromBottom (valueHeight);
    const auto size = juce::jmin (area.getWidth(), area.getHeight());
    slider.setBounds (area.withSizeKeepingCentre (size, size).reduced (1));
}

bool Knob::isInterestedInDragSource (const SourceDetails& details)
{
    return details.description.toString().startsWith ("MODSRC:");
}

void Knob::itemDragEnter (const SourceDetails&)
{
    dropHover = true;
    repaint();
}

void Knob::itemDragExit (const SourceDetails&)
{
    dropHover = false;
    repaint();
}

void Knob::itemDropped (const SourceDetails& details)
{
    dropHover = false;
    const auto description = details.description.toString();
    const auto source = description.fromFirstOccurrenceOf ("MODSRC:", false, false).getIntValue();
    processor.assignModulationRoute (source, parameterId);
    repaint();
}

//==============================================================================
namespace
{
    void populateChoiceItems (juce::ComboBox& combo,
                              juce::AudioProcessorValueTreeState& state,
                              const juce::String& parameterID)
    {
        combo.clear (juce::dontSendNotification);

        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (parameterID)))
            combo.addItemList (choice->getAllValueStrings(), 1);
    }
}

ChoiceBox::ChoiceBox (Duplik8AudioProcessor& p, const juce::String& parameterID,
                      juce::String displayName, juce::Colour accentColour)
    : processor (p), parameterId (parameterID), name (std::move (displayName)), accent (accentColour)
{
    combo.setJustificationType (juce::Justification::centredLeft);
    combo.setColour (juce::ComboBox::outlineColourId, edge);
    addAndMakeVisible (combo);
    populateChoiceItems (combo, processor.parameters, parameterId);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, parameterId, combo);
}

ChoiceBox::~ChoiceBox() = default;

void ChoiceBox::setParameterID (const juce::String& parameterID, juce::String displayName)
{
    parameterId = parameterID;

    if (displayName.isNotEmpty())
        name = std::move (displayName);

    attachment.reset();
    populateChoiceItems (combo, processor.parameters, parameterId);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, parameterId, combo);
    repaint();
}

void ChoiceBox::paint (juce::Graphics& g)
{
    if (name.isEmpty())
        return;

    g.setFont (mono (7.0f, true));
    g.setColour (muted);
    g.drawText (name.toUpperCase(), getLocalBounds().removeFromTop (10),
                juce::Justification::centredLeft);
}

void ChoiceBox::resized()
{
    auto area = getLocalBounds();

    if (name.isNotEmpty())
        area.removeFromTop (11);

    combo.setBounds (area);
}

//==============================================================================
ToggleChip::ToggleChip (Duplik8AudioProcessor& p, const juce::String& parameterID,
                        juce::String displayName, juce::Colour accentColour)
    : processor (p), parameterId (parameterID), name (std::move (displayName)), accent (accentColour)
{
    button.setButtonText (name);
    button.setClickingTogglesState (true);
    button.setColour (juce::TextButton::buttonOnColourId, accent);
    button.setColour (juce::TextButton::textColourOnId, background);
    addAndMakeVisible (button);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, parameterId, button);
}

ToggleChip::~ToggleChip() = default;

void ToggleChip::setParameterID (const juce::String& parameterID, juce::String displayName)
{
    parameterId = parameterID;

    if (displayName.isNotEmpty())
    {
        name = std::move (displayName);
        button.setButtonText (name);
    }

    attachment.reset();
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, parameterId, button);
}

void ToggleChip::resized()
{
    button.setBounds (getLocalBounds());
}

//==============================================================================
MiniSlider::MiniSlider (Duplik8AudioProcessor& p, const juce::String& parameterID,
                        juce::Colour accentColour)
    : processor (p), parameterId (parameterID), accent (accentColour)
{
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::trackColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::thumbColourId, accent);
    slider.setMouseDragSensitivity (180);
    slider.onValueChange = [this] { updateText(); };
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, parameterId, slider);
    updateText();
}

MiniSlider::~MiniSlider() = default;

void MiniSlider::setParameterID (const juce::String& parameterID)
{
    parameterId = parameterID;
    attachment.reset();
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, parameterId, slider);
    updateText();
}

void MiniSlider::updateText()
{
    value = (float) slider.getValue();
    repaint();
}

void MiniSlider::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (panelDeep);
    g.fillRoundedRectangle (bounds, 2.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 2.0f, 1.0f);

    const auto track = slider.getBounds().toFloat().reduced (2.0f, 0.0f);
    const auto centreY = track.getCentreY();
    const auto centreX = track.getCentreX();
    const auto minimum = slider.getMinimum();
    const auto maximum = slider.getMaximum();
    const auto proportion = maximum > minimum ? (float) ((slider.getValue() - minimum) / (maximum - minimum)) : 0.5f;
    const auto px = track.getX() + track.getWidth() * proportion;
    const auto zero = track.getX() + track.getWidth() * (float) ((0.0 - minimum) / (maximum - minimum));

    g.setColour (edgeBright.withAlpha (0.45f));
    g.drawHorizontalLine ((int) centreY, track.getX(), track.getRight());
    g.drawVerticalLine ((int) centreX, centreY - 3.0f, centreY + 3.0f);

    g.setColour (accent.withAlpha (0.75f));
    g.fillRect (juce::Rectangle<float> (juce::jmin (px, zero), centreY - 1.5f,
                                        std::abs (px - zero), 3.0f));

    g.setFont (mono (8.0f, true));
    g.setColour (accent);
    g.drawText (juce::String ((int) std::round (value)), getLocalBounds().removeFromRight (32),
                juce::Justification::centredRight);
}

void MiniSlider::resized()
{
    slider.setBounds (getLocalBounds().withTrimmedRight (34).reduced (3, 2));
}

//==============================================================================
ModSourceChip::ModSourceChip (Duplik8AudioProcessor& p, int index, juce::String chipLabel)
    : processor (p), sourceIndex (index), label (std::move (chipLabel))
{
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    setTooltip (label + " - drag onto any modulatable control");
    startTimerHz (12);
}

void ModSourceChip::timerCallback()
{
    repaint();
}

void ModSourceChip::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    const auto value = processor.getModSourceValue (sourceIndex);
    const auto activity = juce::jlimit (0.0f, 1.0f, std::abs (value));

    g.setColour (magentaDeep.withAlpha (0.25f + activity * 0.25f));
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (magenta.withAlpha (0.35f + activity * 0.6f));
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

    auto inner = bounds.reduced (7.0f, 2.0f);
    auto bar = inner.removeFromRight (24.0f).withSizeKeepingCentre (24.0f, 3.0f);

    g.setColour (magentaDeep.withAlpha (0.6f));
    g.fillRoundedRectangle (bar, 1.5f);
    g.setColour (magenta);
    g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, (value + 1.0f) * 0.5f)), 1.5f);

    g.setFont (mono (7.5f, true));
    g.setColour (text.withAlpha (0.9f));
    g.drawText (label, inner, juce::Justification::centredLeft);
}

void ModSourceChip::mouseDown (const juce::MouseEvent&)
{
    // Drag starts on movement.
}

void ModSourceChip::mouseDrag (const juce::MouseEvent&)
{
    if (auto* container = findParentComponentOfClass<juce::DragAndDropContainer>())
        container->startDragging ("MODSRC:" + juce::String (sourceIndex), this);
}

} // namespace duplik8
