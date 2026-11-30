#include "HarmonicOrbit.h"

#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;

HarmonicOrbit::HarmonicOrbit (Duplik8AudioProcessor& p)
    : processor (p),
      freezeChip (p, params::id::orbitFreeze, "FREEZE", magenta)
{
    gains = processor.getOrbitGains();

    randomButton.setColour (juce::TextButton::buttonOnColourId, amber);
    flatButton.setColour (juce::TextButton::buttonOnColourId, amber);
    addAndMakeVisible (randomButton);
    addAndMakeVisible (flatButton);
    addAndMakeVisible (freezeChip);

    randomButton.onClick = [this]
    {
        processor.randomizeOrbit();
        gains = processor.getOrbitGains();
        repaint();
    };

    flatButton.onClick = [this]
    {
        processor.resetOrbit();
        gains = processor.getOrbitGains();
        repaint();
    };

    setMouseCursor (juce::MouseCursor::CrosshairCursor);
    startTimerHz (20);
}

juce::Rectangle<float> HarmonicOrbit::getDialBounds() const
{
    auto area = getLocalBounds().toFloat();
    area.removeFromTop (4.0f);
    area.removeFromBottom (24.0f);
    const auto size = juce::jmin (area.getWidth(), area.getHeight());
    return area.withSizeKeepingCentre (size, size).reduced (4.0f);
}

void HarmonicOrbit::resized()
{
    auto toolbar = getLocalBounds().removeFromBottom (22).reduced (2, 2);
    const auto buttonWidth = juce::jmax (34, toolbar.getWidth() / 3 - 4);

    randomButton.setBounds (toolbar.removeFromLeft (buttonWidth));
    toolbar.removeFromLeft (4);
    flatButton.setBounds (toolbar.removeFromLeft (buttonWidth));
    toolbar.removeFromLeft (4);
    freezeChip.setBounds (toolbar);
}

int HarmonicOrbit::bandForPoint (juce::Point<float> point, float& normalisedRadius) const
{
    const auto dial = getDialBounds();
    const auto centre = dial.getCentre();
    const auto delta = point - centre;
    const auto distance = delta.getDistanceFromOrigin();
    const auto inner = dial.getWidth() * 0.17f;
    const auto outer = dial.getWidth() * 0.48f;
    normalisedRadius = juce::jlimit (0.0f, 1.0f, (distance - inner) / juce::jmax (1.0f, outer - inner));

    auto angle = std::atan2 (delta.y, delta.x) + juce::MathConstants<float>::halfPi;

    if (angle < 0.0f)
        angle += juce::MathConstants<float>::twoPi;

    const auto band = (int) std::round (angle / juce::MathConstants<float>::twoPi
                                        * (float) params::numOrbitBands);
    return band % params::numOrbitBands;
}

void HarmonicOrbit::paint (juce::Graphics& g)
{
    const auto dial = getDialBounds();
    const auto centre = dial.getCentre();
    const auto inner = dial.getWidth() * 0.17f;
    const auto outer = dial.getWidth() * 0.48f;

    // Dial background.
    g.setColour (backgroundLow.withAlpha (0.75f));
    g.fillEllipse (dial);
    g.setColour (edge);
    g.drawEllipse (dial, 1.0f);

    for (int ring = 1; ring <= 3; ++ring)
    {
        const auto radius = inner + (outer - inner) * (float) ring / 3.0f;
        g.setColour (edge.withAlpha (ring == 3 ? 0.9f : 0.45f));
        g.drawEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre), 1.0f);
    }

    // Spokes and harmonic values.
    juce::Path profile;

    for (int band = 0; band < params::numOrbitBands; ++band)
    {
        const auto angle = -juce::MathConstants<float>::halfPi
                         + juce::MathConstants<float>::twoPi * (float) band / (float) params::numOrbitBands;
        const auto direction = juce::Point<float> (std::cos (angle), std::sin (angle));
        const auto gain = juce::jlimit (0.0f, 2.0f, gains[(size_t) band]);
        const auto radius = inner + (outer - inner) * (gain * 0.5f);
        const auto start = centre + direction * inner;
        const auto end = centre + direction * radius;

        g.setColour (edge.withAlpha (0.7f));
        g.drawLine ({ start, end }, 1.0f);

        const auto colour = band == hoverBand || band == activeBand
                                ? amberBright
                                : (gain >= 1.0f ? amber : cyan);

        g.setColour (colour.withAlpha (0.85f));
        g.drawLine ({ start, end }, band == activeBand ? 2.2f : 1.4f);

        g.setColour (colour);
        g.fillEllipse (juce::Rectangle<float> (band == activeBand ? 5.0f : 3.4f,
                                               band == activeBand ? 5.0f : 3.4f).withCentre (end));

        if (band == 0)
            profile.startNewSubPath (end);
        else
            profile.lineTo (end);
    }

    profile.closeSubPath();
    g.setColour (amber.withAlpha (0.06f));
    g.fillPath (profile);

    // Centre readout.
    const auto note = processor.getPitchNote();
    const auto confidence = processor.getPitchConfidence();

    g.setFont (mono (7.0f, true));
    g.setColour (faint.brighter (0.3f));
    g.drawText ("HARMONIC ORBIT", dial.withTrimmedTop (dial.getHeight() * 0.36f).removeFromTop (12.0f),
                juce::Justification::centred);

    g.setFont (display (juce::jlimit (12.0f, 20.0f, dial.getWidth() * 0.11f)));
    g.setColour (text);
    g.drawText (note, dial.withTrimmedTop (dial.getHeight() * 0.41f).removeFromTop (24.0f),
                juce::Justification::centred);

    g.setFont (mono (7.0f, true));
    g.setColour (cyan.withAlpha (0.8f));
    g.drawText (juce::String ((int) std::lround (confidence * 100.0f)) + "% TRACK",
                dial.withTrimmedTop (dial.getHeight() * 0.58f).removeFromTop (12.0f),
                juce::Justification::centred);

    if (hoverBand >= 0)
    {
        auto hoverArea = dial;
        g.setFont (mono (8.0f, true));
        g.setColour (magenta);
        g.drawText ("H" + juce::String (hoverBand * 4 + 1) + "-" + juce::String (hoverBand * 4 + 4)
                        + "  " + juce::String (gains[(size_t) hoverBand], 2),
                    hoverArea.removeFromBottom (16.0f), juce::Justification::centred);
    }
}

void HarmonicOrbit::mouseDown (const juce::MouseEvent& event)
{
    float radius = 0.0f;
    activeBand = bandForPoint (event.position, radius);
    dragStartY = event.position.y;
    tilting = event.mods.isShiftDown();

    if (event.mods.isPopupMenu())
    {
        processor.setOrbitGain (activeBand, 1.0f);
        gains = processor.getOrbitGains();
        repaint();
        return;
    }

    if (! tilting)
    {
        processor.setOrbitGain (activeBand, radius * 2.0f);
        gains = processor.getOrbitGains();
        repaint();
    }
}

void HarmonicOrbit::mouseDrag (const juce::MouseEvent& event)
{
    if (activeBand < 0)
        return;

    if (tilting)
    {
        const auto delta = (dragStartY - event.position.y) / juce::jmax (20.0f, (float) getHeight());
        processor.tiltOrbit (delta * 1.5f);
        dragStartY = event.position.y;
        gains = processor.getOrbitGains();
        repaint();
        return;
    }

    float radius = 0.0f;
    const auto band = bandForPoint (event.position, radius);

    if (band != activeBand)
    {
        activeBand = band;
    }

    processor.setOrbitGain (activeBand, radius * 2.0f);
    gains = processor.getOrbitGains();
    repaint();
}

void HarmonicOrbit::mouseUp (const juce::MouseEvent&)
{
    activeBand = -1;
    tilting = false;
    repaint();
}

void HarmonicOrbit::mouseDoubleClick (const juce::MouseEvent& event)
{
    float radius = 0.0f;
    const auto band = bandForPoint (event.position, radius);
    processor.setOrbitGain (band, 1.0f);
    gains = processor.getOrbitGains();
    repaint();
}

void HarmonicOrbit::mouseMove (const juce::MouseEvent& event)
{
    float radius = 0.0f;
    const auto band = bandForPoint (event.position, radius);

    if (band != hoverBand)
    {
        hoverBand = band;
        repaint();
    }
}

void HarmonicOrbit::mouseExit (const juce::MouseEvent&)
{
    hoverBand = -1;
    repaint();
}

void HarmonicOrbit::timerCallback()
{
    const auto current = processor.getOrbitGains();

    if (current != gains)
    {
        gains = current;
        repaint();
    }
}

} // namespace duplik8
