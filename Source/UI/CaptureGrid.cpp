#include "CaptureGrid.h"

#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;

CaptureCell::CaptureCell (Duplik8AudioProcessor& p, int index)
    : processor (p), slotIndex (index)
{
    muteButton.setClickingTogglesState (true);
    muteButton.setColour (juce::TextButton::buttonOnColourId, red);
    soloButton.setClickingTogglesState (true);
    soloButton.setColour (juce::TextButton::buttonOnColourId, cyan);
    addAndMakeVisible (muteButton);
    addAndMakeVisible (soloButton);

    muteAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, params::id::slotMuteID[slotIndex], muteButton);
    soloAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, params::id::slotSoloID[slotIndex], soloButton);
}

void CaptureCell::resized()
{
    auto buttons = getLocalBounds().removeFromBottom (16).reduced (3, 1);
    muteButton.setBounds (buttons.removeFromRight (20));
    buttons.removeFromRight (2);
    soloButton.setBounds (buttons.removeFromRight (20));
}

void CaptureCell::paint (juce::Graphics& g)
{
    const auto display = processor.getSlotDisplay (slotIndex);
    const auto selected = processor.getSelectedSlot() == slotIndex;
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);

    juce::ColourGradient gradient (panelTop, bounds.getX(), bounds.getY(),
                                   panelDeep, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (gradient);
    g.fillRoundedRectangle (bounds, 4.0f);

    g.setColour (selected ? amber.withAlpha (0.85f) : edge);
    g.drawRoundedRectangle (bounds, 4.0f, selected ? 1.4f : 1.0f);

    if (selected)
    {
        g.setColour (amber.withAlpha (0.7f));
        g.fillRoundedRectangle (bounds.getX() + 2.0f, bounds.getY() + 2.0f,
                                bounds.getWidth() - 4.0f, 1.5f, 1.0f);
    }

    auto area = getLocalBounds().reduced (6, 4);
    auto header = area.removeFromTop (12);

    g.setFont (mono (8.5f, true));
    g.setColour (selected ? amber : text.withAlpha (0.9f));
    g.drawText ("SLOT " + juce::String (slotIndex + 1), header.removeFromLeft (54),
                juce::Justification::centredLeft);

    const auto stateColour = display.state == (int) AudioCaptureEngine::State::recording
                                 ? red
                                 : (display.state == (int) AudioCaptureEngine::State::ready ? green : faint);
    g.setColour (stateColour);
    g.setFont (mono (6.8f, true));
    g.drawText (display.state == 2 ? "HELD" : display.state == 1 ? "REC" : "EMPTY", header,
                juce::Justification::centredRight);

    auto waveform = area.removeFromTop (area.getHeight() - 20).toFloat();
    g.setColour (backgroundLow.withAlpha (0.7f));
    g.fillRoundedRectangle (waveform, 2.0f);

    if (display.state == 2)
    {
        juce::Path path;
        path.startNewSubPath (waveform.getX(), waveform.getCentreY());

        const auto count = (int) display.peaks.size();

        for (int i = 0; i < count; ++i)
        {
            const auto x = waveform.getX() + waveform.getWidth() * (float) i / (float) (count - 1);
            const auto value = juce::jlimit (0.0f, 1.0f, display.peaks[(size_t) i]);
            path.lineTo (x, waveform.getCentreY() - value * waveform.getHeight() * 0.9f);
        }

        for (int i = count - 1; i >= 0; --i)
        {
            const auto x = waveform.getX() + waveform.getWidth() * (float) i / (float) (count - 1);
            const auto value = juce::jlimit (0.0f, 1.0f, display.peaks[(size_t) i]);
            path.lineTo (x, waveform.getCentreY() + value * waveform.getHeight() * 0.9f);
        }

        path.closeSubPath();
        juce::ColourGradient waveformGradient (amber.withAlpha (0.30f), waveform.getX(), waveform.getY(),
                                               amber.withAlpha (0.06f), waveform.getX(), waveform.getBottom(), false);
        g.setGradientFill (waveformGradient);
        g.fillPath (path);
        g.setColour (amber.withAlpha (0.9f));
        g.strokePath (path, juce::PathStrokeType (0.9f));
        g.setColour (amber.withAlpha (0.22f));
        g.drawHorizontalLine ((int) waveform.getCentreY(), waveform.getX(), waveform.getRight());

        // Transient markers.
        for (int i = 0; i < (int) display.transients.size(); ++i)
        {
            const auto transient = display.transients[(size_t) i];

            if (transient > 0.45f)
            {
                const auto x = waveform.getX() + waveform.getWidth() * (float) i
                             / (float) (display.transients.size() - 1);
                g.setColour (magenta.withAlpha (0.35f + transient * 0.4f));
                g.drawVerticalLine ((int) x, waveform.getY(), waveform.getBottom());
            }
        }

        g.setFont (mono (6.2f, true));
        g.setColour (muted);
        g.drawText (juce::String (display.lengthSeconds, 2) + " s",
                    waveform.reduced (3.0f, 2.0f).removeFromBottom (8.0f),
                    juce::Justification::topLeft);
    }
    else if (display.state == 1)
    {
        g.setColour (red.withAlpha (0.2f));
        g.fillRoundedRectangle (waveform.reduced (1.0f).withWidth (waveform.getWidth() * display.progress), 2.0f);
        g.setColour (red);
        g.setFont (mono (7.0f, true));
        g.drawText ("CAPTURING " + juce::String ((int) std::lround (display.progress * 100.0f)) + "%",
                    waveform, juce::Justification::centred);
    }
    else
    {
        g.setColour (faint.withAlpha (0.5f));
        const auto plus = juce::Rectangle<float> (10.0f, 10.0f).withCentre (waveform.getCentre());
        g.drawLine (plus.getX(), plus.getCentreY(), plus.getRight(), plus.getCentreY(), 1.0f);
        g.drawLine (plus.getCentreX(), plus.getY(), plus.getCentreX(), plus.getBottom(), 1.0f);
    }

    // Slot level bar.
    auto levelArea = getLocalBounds().toFloat().removeFromBottom (17.0f).reduced (6.0f, 3.0f).withTrimmedBottom (2.0f);
    levelArea = levelArea.withWidth (levelArea.getWidth() * 0.52f);

    const auto level = processor.getSlotEnvelope (slotIndex);
    const auto frequency = processor.getSlotFrequency (slotIndex);

    g.setColour (backgroundLow);
    g.fillRoundedRectangle (levelArea, 1.0f);
    g.setColour (green.withAlpha (0.75f));
    g.fillRoundedRectangle (levelArea.withWidth (levelArea.getWidth() * juce::jlimit (0.0f, 1.0f, level)), 1.0f);

    g.setFont (mono (6.3f, true));
    g.setColour (cyan.withAlpha (0.8f));
    g.drawText (frequency > 0.0f ? juce::String (frequency, 0) + " Hz" : "--",
                getLocalBounds().toFloat().removeFromBottom (17.0f).reduced (6.0f, 3.0f),
                juce::Justification::centredRight);
}

void CaptureCell::mouseDown (const juce::MouseEvent& event)
{
    processor.setParameterRealValue (params::id::captureSelected, (float) slotIndex);

    if (event.mods.isPopupMenu())
    {
        juce::PopupMenu menu;
        menu.addItem (1, "Capture (replace)");
        menu.addItem (2, "Overdub", processor.getSlotDisplay (slotIndex).state == 2);
        menu.addSeparator();
        menu.addItem (3, "Clear slot");

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [this] (int result)
                            {
                                if (result == 1)
                                    processor.requestCapture (slotIndex, false);
                                else if (result == 2)
                                    processor.requestCapture (slotIndex, true);
                                else if (result == 3)
                                    processor.requestClearCapture (slotIndex);
                            });
    }

    repaint();
}

void CaptureCell::mouseDoubleClick (const juce::MouseEvent&)
{
    processor.setParameterRealValue (params::id::captureSelected, (float) slotIndex);
    processor.requestCapture (slotIndex, false);
}

//==============================================================================
CaptureGrid::CaptureGrid (Duplik8AudioProcessor& p)
    : processor (p),
      modeBox (p, params::id::captureMode, "MODE", amber),
      sourceBox (p, params::id::captureSource, "SOURCE", amber),
      thresholdKnob (p, params::id::captureThreshold, "THRESHOLD", amber),
      lengthKnob (p, params::id::captureLength, "LENGTH", amber),
      freezeChip (p, params::id::captureFreeze, "FREEZE", magenta)
{
    for (int slot = 0; slot < params::numSlots; ++slot)
    {
        cells[(size_t) slot] = std::make_unique<CaptureCell> (p, slot);
        addAndMakeVisible (*cells[(size_t) slot]);
    }

    addAndMakeVisible (modeBox);
    addAndMakeVisible (sourceBox);
    addAndMakeVisible (thresholdKnob);
    addAndMakeVisible (lengthKnob);
    addAndMakeVisible (freezeChip);

    captureButton.setColour (juce::TextButton::buttonColourId, amberDeep);
    captureButton.setColour (juce::TextButton::buttonOnColourId, amber);
    captureButton.onClick = [this]
    {
        processor.requestCapture (processor.getSelectedSlot(), false);
    };
    addAndMakeVisible (captureButton);

    clearButton.setColour (juce::TextButton::buttonColourId, panelDeep);
    clearButton.onClick = [this] { processor.requestClearAllCaptures(); };
    addAndMakeVisible (clearButton);

    startTimerHz (20);
}

void CaptureGrid::resized()
{
    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    auto controls = content.removeFromLeft (juce::jlimit (250, 310, (int) (content.getWidth() * 0.22f)));
    content.removeFromLeft (8);

    auto topRow = controls.removeFromTop (controls.getHeight() / 2);
    auto bottomRow = controls;

    const auto topWidth = topRow.getWidth() / 4;
    modeBox.setBounds (topRow.removeFromLeft (topWidth).reduced (1, 1));
    sourceBox.setBounds (topRow.removeFromLeft (topWidth).reduced (1, 1));
    captureButton.setBounds (topRow.removeFromLeft (topWidth).reduced (2, 8));
    freezeChip.setBounds (topRow.removeFromLeft (topWidth).reduced (1, 8));

    const auto bottomWidth = bottomRow.getWidth() / 4;
    thresholdKnob.setBounds (bottomRow.removeFromLeft (bottomWidth).reduced (2, 0));
    lengthKnob.setBounds (bottomRow.removeFromLeft (bottomWidth).reduced (2, 0));
    clearButton.setBounds (bottomRow.removeFromLeft (bottomWidth * 2).reduced (2, 12));

    const auto cellWidth = content.getWidth() / params::numSlots;

    for (int slot = 0; slot < params::numSlots; ++slot)
    {
        auto cell = content.removeFromLeft (slot == params::numSlots - 1 ? content.getWidth() : cellWidth);
        cells[(size_t) slot]->setBounds (cell.reduced (3, 0));
    }
}

void CaptureGrid::timerCallback()
{
    repaint();
}

void CaptureGrid::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat().reduced (0.5f), amber, "CAPTURE MATRIX / EIGHT SUSTAINS", "02");

    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    auto controls = content.removeFromLeft (juce::jlimit (250, 310, (int) (content.getWidth() * 0.22f)));
    content.removeFromLeft (8);

    g.setColour (panelDeep.withAlpha (0.4f));
    g.fillRoundedRectangle (controls.toFloat(), 3.0f);
    g.setColour (edge.withAlpha (0.6f));
    g.drawRoundedRectangle (controls.toFloat().reduced (0.5f), 3.0f, 1.0f);
}

} // namespace duplik8
