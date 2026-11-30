#include "EnginePanels.h"

#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;


//==============================================================================
EngineAPanel::EngineAPanel (Duplik8AudioProcessor& p)
    : processor (p),
      powerChip (p, params::id::aOn, "A ON", amber),
      emphasisBox (p, params::id::aEmphasis, "EMPHASIS", amber),
      rangeBox (p, params::id::aRange, "TRACKING", amber),
      scaleRootBox (p, params::id::aScaleRoot, "COLOR ROOT", amber),
      scaleBox (p, params::id::aScale, "COLOR SCALE", amber)
{
    addAndMakeVisible (powerChip);
    addAndMakeVisible (emphasisBox);
    addAndMakeVisible (rangeBox);
    addAndMakeVisible (scaleRootBox);
    addAndMakeVisible (scaleBox);

    const std::array<std::pair<const char*, const char*>, 14> definitions {{
        { params::id::aMorph,      "MORPH" },
        { params::id::aSplit,      "ODD / EVEN" },
        { params::id::aFormant,    "SHIFT" },
        { params::id::aDensity,    "DENSITY" },
        { params::id::aComp,       "COMP" },
        { params::id::aFundBoost,  "F-BOOST" },
        { params::id::aRoot,       "ROOT" },
        { params::id::aColor,      "COLOR" },
        { params::id::aShape,      "SHAPE" },
        { params::id::orbitAnimate,"ORBIT ANIM" },
        { params::id::orbitRate,   "ORBIT RATE" },
        { params::id::orbitTilt,   "ORBIT TILT" },
        { params::id::orbitSpread, "ORBIT SPREAD" },
        { params::id::orbitDetune, "ORBIT DETUNE" }
    }};

    for (int i = 0; i < 14; ++i)
    {
        const auto accent = i >= 9 ? magenta : amber;
        knobs[(size_t) i] = std::make_unique<Knob> (p, definitions[(size_t) i].first,
                                                    definitions[(size_t) i].second, accent);
        addAndMakeVisible (*knobs[(size_t) i]);
    }
}

void EngineAPanel::resized()
{
    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);

    auto choiceRow = content.removeFromTop (30);
    powerChip.setBounds (choiceRow.removeFromRight (66).reduced (2, 3));
    choiceRow.removeFromRight (4);

    const auto choiceWidth = choiceRow.getWidth() / 4;
    emphasisBox.setBounds (choiceRow.removeFromLeft (choiceWidth).reduced (2, 0));
    rangeBox.setBounds (choiceRow.removeFromLeft (choiceWidth).reduced (2, 0));
    scaleRootBox.setBounds (choiceRow.removeFromLeft (choiceWidth).reduced (2, 0));
    scaleBox.setBounds (choiceRow.removeFromLeft (choiceWidth).reduced (2, 0));

    content.removeFromTop (4);
    content.removeFromTop (16);

    const auto columnWidth = content.getWidth() / 14;

    for (int i = 0; i < 14; ++i)
        knobs[(size_t) i]->setBounds (content.getX() + i * columnWidth,
                                      content.getY(), columnWidth, content.getHeight());
}

void EngineAPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat().reduced (0.5f), amber, "ENGINE A / RECONSTRUCT", "A");

    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    content.removeFromTop (30);
    content.removeFromTop (4);

    auto labelRow = content.removeFromTop (16);
    const auto columnWidth = content.getWidth() / 14;
    auto harmonicLabel = labelRow.removeFromLeft (columnWidth * 9);
    auto orbitLabel = labelRow;

    g.setColour (amber.withAlpha (0.055f));
    g.fillRoundedRectangle (content.removeFromLeft (columnWidth * 9).toFloat().reduced (2.0f), 3.0f);
    g.setColour (magenta.withAlpha (0.06f));
    g.fillRoundedRectangle (content.toFloat().reduced (2.0f), 3.0f);

    g.setFont (mono (6.5f, true));
    g.setColour (amber.withAlpha (0.8f));
    g.drawText ("HARMONIC LAB / PITCH-TRACKED RESYNTHESIS", harmonicLabel.translated (6, 0),
                juce::Justification::centredLeft);
    g.setColour (magenta);
    g.drawText ("HARMONIC ORBIT", orbitLabel.translated (6, 0), juce::Justification::centredLeft);

    const auto divideX = (float) (getLocalBounds().withTrimmedTop (28).reduced (10, 6).getX()
                                  + (int) (columnWidth * 9.0f));
    g.setColour (magenta.withAlpha (0.35f));
    g.drawVerticalLine ((int) divideX,
                        (float) getLocalBounds().withTrimmedTop (28).reduced (10, 6).getY() + 34.0f,
                        (float) getLocalBounds().getBottom() - 12.0f);
}

//==============================================================================
SlotEditor::SlotEditor (Duplik8AudioProcessor& p) : processor (p)
{
    for (int slot = 0; slot < params::numSlots; ++slot)
    {
        slotButtons[(size_t) slot].setButtonText (juce::String (slot + 1));
        slotButtons[(size_t) slot].setClickingTogglesState (true);
        slotButtons[(size_t) slot].setRadioGroupId (9001);
        slotButtons[(size_t) slot].setColour (juce::TextButton::buttonOnColourId, cyan);
        slotButtons[(size_t) slot].onClick = [this, slot]
        {
            processor.setParameterRealValue (params::id::captureSelected, (float) slot);
            selectedSlot = slot;
            rebind();
        };
        addAndMakeVisible (slotButtons[(size_t) slot]);
    }

    const std::array<const char*, 7> names { "LEVEL", "PAN", "PITCH", "POSITION", "SIZE", "BLEND", "DECAY" };

    for (int i = 0; i < 7; ++i)
    {
        knobs[(size_t) i] = std::make_unique<Knob> (p, params::id::slotLevelID[0], names[(size_t) i], cyan);
        addAndMakeVisible (*knobs[(size_t) i]);
    }

    motionBox = std::make_unique<ChoiceBox> (p, params::id::slotMotionID[0], "MOTION", cyan);
    addAndMakeVisible (*motionBox);

    selectedSlot = processor.getSelectedSlot();
    rebind();
    startTimerHz (10);
}

void SlotEditor::timerCallback()
{
    const auto slot = processor.getSelectedSlot();

    if (slot != selectedSlot)
    {
        selectedSlot = slot;
        rebind();
    }
}

void SlotEditor::rebind()
{
    const auto slot = juce::jlimit (0, params::numSlots - 1, selectedSlot);

    knobs[0]->setParameterID (params::id::slotLevelID[slot], "LEVEL");
    knobs[1]->setParameterID (params::id::slotPanID[slot], "PAN");
    knobs[2]->setParameterID (params::id::slotPitchID[slot], "PITCH");
    knobs[3]->setParameterID (params::id::slotPositionID[slot], "POSITION");
    knobs[4]->setParameterID (params::id::slotSizeID[slot], "SIZE");
    knobs[5]->setParameterID (params::id::slotBlendID[slot], "BLEND");
    knobs[6]->setParameterID (params::id::slotDecayID[slot], "DECAY");
    motionBox->setParameterID (params::id::slotMotionID[slot], "MOTION");

    for (int slotIndex = 0; slotIndex < params::numSlots; ++slotIndex)
        slotButtons[(size_t) slotIndex].setToggleState (slotIndex == slot, juce::dontSendNotification);

    repaint();
}

void SlotEditor::resized()
{
    auto area = getLocalBounds().reduced (1);
    auto header = area.removeFromTop (18);
    const auto buttonWidth = header.getWidth() / params::numSlots;

    for (auto& button : slotButtons)
        button.setBounds (header.removeFromLeft (buttonWidth).reduced (1, 2));

    area.removeFromTop (3);
    const auto columns = 3;
    const auto knobWidth = area.getWidth() / columns;
    const auto knobHeight = area.getHeight() / 3;

    for (int i = 0; i < 7; ++i)
    {
        const auto row = i / columns;
        const auto column = i % columns;
        knobs[(size_t) i]->setBounds (area.getX() + column * knobWidth,
                                      area.getY() + row * knobHeight,
                                      knobWidth, knobHeight);
    }

    motionBox->setBounds (area.getX() + (7 % columns) * knobWidth,
                          area.getY() + (7 / columns) * knobHeight + 6,
                          knobWidth * 2, 26);
}

void SlotEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (panelDeep.withAlpha (0.5f));
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (cyan.withAlpha (0.3f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    auto header = getLocalBounds().removeFromTop (18);
    g.setFont (mono (6.8f, true));
    g.setColour (cyan);
    g.drawText ("SLOT EDITOR / " + juce::String (selectedSlot + 1), header.removeFromLeft (100),
                juce::Justification::centredLeft);
}

//==============================================================================
EngineBPanel::EngineBPanel (Duplik8AudioProcessor& p)
    : processor (p),
      powerChip (p, params::id::bOn, "B ON", cyan),
      motionBox (p, params::id::bMotion, "MOTION", cyan),
      slotEditor (p)
{
    addAndMakeVisible (powerChip);
    addAndMakeVisible (motionBox);
    addAndMakeVisible (slotEditor);

    const std::array<std::pair<const char*, const char*>, 12> definitions {{
        { params::id::bAdditive,   "ADDITIVE" },
        { params::id::bGranular,   "GRANULAR" },
        { params::id::bBlend,      "GRAIN / RESYNTH" },
        { params::id::bDuration,   "DURATION" },
        { params::id::bDecay,      "DECAY" },
        { params::id::bGrainSize,  "GRAIN SIZE" },
        { params::id::bDensity,    "DENSITY" },
        { params::id::bPosition,   "POSITION" },
        { params::id::bScan,       "SCAN" },
        { params::id::bMotionRate, "MOTION RATE" },
        { params::id::bSpread,     "SPREAD" },
        { params::id::bTransient,  "TRANSIENT" }
    }};

    for (int i = 0; i < 12; ++i)
    {
        knobs[(size_t) i] = std::make_unique<Knob> (p, definitions[(size_t) i].first,
                                                    definitions[(size_t) i].second, cyan);
        addAndMakeVisible (*knobs[(size_t) i]);
    }
}

void EngineBPanel::resized()
{
    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    auto slotArea = content.removeFromRight (juce::jlimit (300, 390, (int) (content.getWidth() * 0.32f)));
    content.removeFromRight (8);
    slotEditor.setBounds (slotArea);

    auto choiceRow = content.removeFromTop (28);
    powerChip.setBounds (choiceRow.removeFromRight (64).reduced (2, 3));
    motionBox.setBounds (choiceRow.removeFromRight (130).reduced (2, 0));

    content.removeFromTop (4);
    const auto columns = 6;
    const auto width = content.getWidth() / columns;
    const auto height = content.getHeight() / 2;

    for (int i = 0; i < 12; ++i)
    {
        const auto row = i / columns;
        const auto column = i % columns;
        knobs[(size_t) i]->setBounds (content.getX() + column * width,
                                      content.getY() + row * height, width, height);
    }
}

void EngineBPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat().reduced (0.5f), cyan, "ENGINE B / SUSTAIN", "B");

    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    content.removeFromRight (juce::jlimit (300, 390, (int) (content.getWidth() * 0.32f)));
    content.removeFromRight (8);
    auto choiceRow = content.removeFromTop (28);
    content.removeFromTop (4);

    g.setFont (mono (6.5f, true));
    g.setColour (cyan.withAlpha (0.75f));
    g.drawText ("ADDITIVE TIDE / GRANULAR GLADE / TRANSIENT PROTECTION",
                choiceRow.translated (4, 0), juce::Justification::centredLeft);

    g.setColour (cyan.withAlpha (0.045f));
    g.fillRoundedRectangle (content.toFloat().reduced (2.0f), 3.0f);
}

} // namespace duplik8
