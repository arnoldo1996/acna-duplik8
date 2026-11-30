#include "ModulationPanel.h"

#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;

namespace
{
    float lfoShapeValue (int shape, float phase)
    {
        phase -= std::floor (phase);

        switch (juce::jlimit (0, params::lfoShapeCount - 1, shape))
        {
            case 0: return (float) std::sin (juce::MathConstants<float>::twoPi * phase);
            case 1: return 1.0f - 4.0f * std::abs (phase - 0.5f);
            case 2: return 2.0f * phase - 1.0f;
            case 3: return phase < 0.5f ? 1.0f : -1.0f;
            case 4: return std::sin (juce::MathConstants<float>::twoPi * std::floor (phase * 8.0f)) * 0.8f;
            default: return (float) std::sin (juce::MathConstants<float>::twoPi * phase) * 0.5f;
        }
    }
}

//==============================================================================
LfoCard::LfoCard (Duplik8AudioProcessor& p, int lfoIndex)
    : Panel ("LFO " + juce::String (lfoIndex + 1), "M" + juce::String (lfoIndex + 1), magenta),
      processor (p), index (lfoIndex),
      rateKnob (p, params::id::lfoRate[lfoIndex], "RATE", magenta),
      phaseKnob (p, params::id::lfoPhase[lfoIndex], "PHASE", magenta),
      shapeBox (p, params::id::lfoShape[lfoIndex], "SHAPE", magenta),
      divisionBox (p, params::id::lfoDivision[lfoIndex], "DIV", magenta),
      syncChip (p, params::id::lfoSync[lfoIndex], "SYNC", magenta)
{
    addAndMakeVisible (rateKnob);
    addAndMakeVisible (phaseKnob);
    addAndMakeVisible (shapeBox);
    addAndMakeVisible (divisionBox);
    addAndMakeVisible (syncChip);
}

void LfoCard::resized()
{
    auto content = getContentBounds();
    auto scope = content.removeFromTop (22);
    juce::ignoreUnused (scope);
    content.removeFromTop (4);

    rateKnob.setBounds (content.removeFromLeft (46));
    phaseKnob.setBounds (content.removeFromLeft (42));
    auto right = content.reduced (2, 0);
    shapeBox.setBounds (right.removeFromTop (26));
    right.removeFromTop (3);
    auto bottom = right;
    syncChip.setBounds (bottom.removeFromLeft (46).reduced (0, 2));
    bottom.removeFromLeft (3);
    divisionBox.setBounds (bottom);
}

void LfoCard::paint (juce::Graphics& g)
{
    Panel::paint (g);

    auto content = getContentBounds();
    auto scope = content.removeFromTop (22).toFloat().reduced (1.0f);
    g.setColour (backgroundLow.withAlpha (0.8f));
    g.fillRoundedRectangle (scope, 2.0f);
    g.setColour (edge.withAlpha (0.6f));
    g.drawRoundedRectangle (scope, 2.0f, 1.0f);

    const auto shape = (int) std::lround (processor.getParameterRealValue (params::id::lfoShape[index]));
    juce::Path wave;

    for (int i = 0; i < 64; ++i)
    {
        const auto phase = (float) i / 63.0f;
        const auto value = lfoShapeValue (shape, phase);
        const auto x = scope.getX() + scope.getWidth() * phase;
        const auto y = scope.getCentreY() - value * scope.getHeight() * 0.38f;

        if (i == 0)
            wave.startNewSubPath (x, y);
        else
            wave.lineTo (x, y);
    }

    g.setColour (magenta.withAlpha (0.55f));
    g.strokePath (wave, juce::PathStrokeType (0.9f));

    const auto value = juce::jlimit (-1.0f, 1.0f, processor.getLfoValue (index));
    const auto dot = juce::Point<float> (scope.getRight() - 3.0f,
                                         scope.getCentreY() - value * scope.getHeight() * 0.38f);
    g.setColour (amber);
    g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (dot));
}

//==============================================================================
JitterCard::JitterCard (Duplik8AudioProcessor& p, int jitterIndex)
    : Panel ("JITTER " + juce::String (jitterIndex + 1), "M" + juce::String (jitterIndex + 5), magenta),
      rateKnob (p, params::id::jitterRate[jitterIndex], "RATE", magenta),
      smoothKnob (p, params::id::jitterSmooth[jitterIndex], "SMOOTH", magenta),
      modeBox (p, params::id::jitterMode[jitterIndex], "MODE", magenta)
{
    addAndMakeVisible (rateKnob);
    addAndMakeVisible (smoothKnob);
    addAndMakeVisible (modeBox);
}

void JitterCard::resized()
{
    auto content = getContentBounds();
    auto knobRow = content.removeFromTop (juce::jmax (36, content.getHeight() - 22));
    rateKnob.setBounds (knobRow.removeFromLeft (knobRow.getWidth() / 2));
    smoothKnob.setBounds (knobRow.removeFromLeft (knobRow.getWidth()));
    modeBox.setBounds (content.reduced (2, 0));
}

//==============================================================================
SeqCard::SeqCard (Duplik8AudioProcessor& p, int seqIndex)
    : Panel ("SEQ " + juce::String (seqIndex + 1), "M" + juce::String (seqIndex + 7), magenta),
      processor (p), index (seqIndex),
      rateKnob (p, params::id::seqRate[seqIndex], "RATE", magenta),
      stepsKnob (p, params::id::seqSteps[seqIndex], "STEPS", magenta),
      probabilityKnob (p, params::id::seqProbability[seqIndex], "PROB", magenta),
      glideKnob (p, params::id::seqGlide[seqIndex], "GLIDE", magenta),
      patternBox (p, params::id::seqPattern[seqIndex], "", magenta)
{
    addAndMakeVisible (rateKnob);
    addAndMakeVisible (stepsKnob);
    addAndMakeVisible (probabilityKnob);
    addAndMakeVisible (glideKnob);
    addAndMakeVisible (patternBox);
}

void SeqCard::resized()
{
    auto content = getContentBounds();
    content.removeFromTop (12);
    auto knobs = content.removeFromTop (content.getHeight() - 20);
    const auto width = knobs.getWidth() / 4;
    rateKnob.setBounds (knobs.removeFromLeft (width));
    stepsKnob.setBounds (knobs.removeFromLeft (width));
    probabilityKnob.setBounds (knobs.removeFromLeft (width));
    glideKnob.setBounds (knobs.removeFromLeft (width));
    patternBox.setBounds (content);
}

void SeqCard::paint (juce::Graphics& g)
{
    Panel::paint (g);

    auto strip = getContentBounds().removeFromTop (11).toFloat().reduced (1.0f, 2.0f);
    const auto stepWidth = strip.getWidth() / 16.0f;
    const auto current = processor.getSequencerStep (index);

    for (int step = 0; step < 16; ++step)
    {
        auto cell = juce::Rectangle<float> (strip.getX() + step * stepWidth, strip.getY(),
                                            stepWidth - 1.0f, strip.getHeight());
        g.setColour (step == current ? cyan : (step % 4 == 0 ? edgeBright : edge));
        g.fillRoundedRectangle (cell, 1.0f);
    }
}

//==============================================================================
EnvCard::EnvCard (Duplik8AudioProcessor& p)
    : Panel ("ENVELOPE", "M9", cyan),
      attackKnob (p, params::id::envAttack, "ATTACK", cyan),
      releaseKnob (p, params::id::envRelease, "RELEASE", cyan),
      sensitivityKnob (p, params::id::envSensitivity, "SENS", cyan)
{
    addAndMakeVisible (attackKnob);
    addAndMakeVisible (releaseKnob);
    addAndMakeVisible (sensitivityKnob);
}

void EnvCard::resized()
{
    auto content = getContentBounds();
    const auto width = content.getWidth() / 3;
    attackKnob.setBounds (content.removeFromLeft (width));
    releaseKnob.setBounds (content.removeFromLeft (width));
    sensitivityKnob.setBounds (content.removeFromLeft (width));
}

//==============================================================================
ModRouteRow::ModRouteRow (Duplik8AudioProcessor& p, int index)
    : routeIndex (index),
      sourceBox (p, params::id::modSourceID[index], "", magenta),
      destBox (p, params::id::modDestID[index], "", cyan),
      depthSlider (p, params::id::modDepthID[index], magenta)
{
    addAndMakeVisible (sourceBox);
    addAndMakeVisible (destBox);
    addAndMakeVisible (depthSlider);
}

void ModRouteRow::resized()
{
    auto area = getLocalBounds().reduced (1, 1);
    sourceBox.setBounds (area.removeFromLeft (juce::jmax (92, area.getWidth() / 3)).reduced (1, 2));
    area.removeFromLeft (2);
    destBox.setBounds (area.removeFromLeft (juce::jmax (104, area.getWidth() / 2)).reduced (1, 2));
    area.removeFromLeft (2);
    depthSlider.setBounds (area.reduced (1, 3));
}

void ModRouteRow::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (panelDeep.withAlpha (0.45f));
    g.fillRoundedRectangle (bounds, 2.0f);
    g.setColour (edge.withAlpha (0.5f));
    g.drawRoundedRectangle (bounds, 2.0f, 1.0f);

    g.setFont (mono (6.4f, true));
    g.setColour (magenta.withAlpha (0.7f));
    g.drawText (juce::String (routeIndex + 1), bounds.reduced (5.0f, 0.0f).removeFromLeft (10.0f),
                juce::Justification::centredLeft);
}

//==============================================================================
ModulationPanel::ModulationPanel (Duplik8AudioProcessor& p) : processor (p)
{
    for (int i = 0; i < 4; ++i)
    {
        lfos[(size_t) i] = std::make_unique<LfoCard> (p, i);
        addAndMakeVisible (*lfos[(size_t) i]);
    }

    for (int i = 0; i < 2; ++i)
    {
        jitters[(size_t) i] = std::make_unique<JitterCard> (p, i);
        addAndMakeVisible (*jitters[(size_t) i]);

        sequencers[(size_t) i] = std::make_unique<SeqCard> (p, i);
        addAndMakeVisible (*sequencers[(size_t) i]);
    }

    envelope = std::make_unique<EnvCard> (p);
    addAndMakeVisible (*envelope);

    for (int route = 0; route < 8; ++route)
    {
        routes[(size_t) route] = std::make_unique<ModRouteRow> (p, route);
        addAndMakeVisible (*routes[(size_t) route]);
    }

    startTimerHz (20);
}

void ModulationPanel::timerCallback()
{
    repaint();
}

void ModulationPanel::resized()
{
    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    auto routeArea = content.removeFromRight (juce::jlimit (360, 460, (int) (content.getWidth() * 0.35f)));
    content.removeFromRight (8);

    auto lfoRow = content.removeFromTop (juce::jlimit (100, 124, (int) (content.getHeight() * 0.47f)));
    content.removeFromTop (6);
    auto lowerRow = content;

    const auto lfoWidth = lfoRow.getWidth() / 4;

    for (int i = 0; i < 4; ++i)
        lfos[(size_t) i]->setBounds (lfoRow.removeFromLeft (lfoWidth).reduced (2, 0));

    const auto lowerWidth = lowerRow.getWidth() / 5;

    jitters[0]->setBounds (lowerRow.removeFromLeft (lowerWidth).reduced (2, 0));
    jitters[1]->setBounds (lowerRow.removeFromLeft (lowerWidth).reduced (2, 0));
    sequencers[0]->setBounds (lowerRow.removeFromLeft (lowerWidth).reduced (2, 0));
    sequencers[1]->setBounds (lowerRow.removeFromLeft (lowerWidth).reduced (2, 0));
    envelope->setBounds (lowerRow.removeFromLeft (lowerWidth).reduced (2, 0));

    routeArea.removeFromTop (16);
    const auto rowHeight = routeArea.getHeight() / 8;

    for (auto& row : routes)
        row->setBounds (routeArea.removeFromTop (rowHeight).reduced (0, 1));
}

void ModulationPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat().reduced (0.5f), magenta, "MODULATION / EIGHT ROUTES", "05");

    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    auto routeArea = content.removeFromRight (juce::jlimit (360, 460, (int) (content.getWidth() * 0.35f)));
    content.removeFromRight (8);

    g.setFont (mono (6.4f, true));
    g.setColour (faint.brighter (0.2f));
    g.drawText ("SOURCE", routeArea.removeFromTop (16).removeFromLeft (150), juce::Justification::centredLeft);

    routeArea = getLocalBounds().withTrimmedTop (28).reduced (10, 6)
                    .removeFromRight (juce::jlimit (360, 460, (int) (content.getWidth() * 0.35f)));
    g.drawText ("DESTINATION", routeArea.removeFromTop (16).removeFromLeft (150).translated (90, 0),
                juce::Justification::centredLeft);
    g.drawText ("DEPTH", routeArea.removeFromTop (0).removeFromRight (80), juce::Justification::centredRight);
}

} // namespace duplik8
