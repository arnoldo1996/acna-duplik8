#include "XYPad.h"

#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;

XYPad::XYPad (Duplik8AudioProcessor& p) : processor (p)
{
    setMouseCursor (juce::MouseCursor::CrosshairCursor);
    startTimerHz (15);
}

void XYPad::timerCallback()
{
    const auto newX = processor.getParameterRealValue (params::id::xyX);
    const auto newY = processor.getParameterRealValue (params::id::xyY);

    if (std::abs (newX - x) > 0.25f || std::abs (newY - y) > 0.25f)
    {
        x = newX;
        y = newY;
        repaint();
    }
}

void XYPad::setFromPoint (juce::Point<float> point)
{
    const auto bounds = getLocalBounds().toFloat().reduced (3.0f);
    const auto nx = juce::jlimit (0.0f, 1.0f, (point.x - bounds.getX()) / juce::jmax (1.0f, bounds.getWidth()));
    const auto ny = juce::jlimit (0.0f, 1.0f, (point.y - bounds.getY()) / juce::jmax (1.0f, bounds.getHeight()));

    x = nx * 100.0f;
    y = (1.0f - ny) * 100.0f;
    processor.setParameterRealValue (params::id::xyX, x);
    processor.setParameterRealValue (params::id::xyY, y);
    repaint();
}

void XYPad::mouseDown (const juce::MouseEvent& event)
{
    setFromPoint (event.position);
}

void XYPad::mouseDrag (const juce::MouseEvent& event)
{
    setFromPoint (event.position);
}

void XYPad::mouseDoubleClick (const juce::MouseEvent&)
{
    x = 50.0f;
    y = 50.0f;
    processor.setParameterRealValue (params::id::xyX, x);
    processor.setParameterRealValue (params::id::xyY, y);
    repaint();
}

void XYPad::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (backgroundLow.withAlpha (0.8f));
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);

    const auto grid = bounds.reduced (4.0f);
    g.setColour (edge.withAlpha (0.7f));

    for (int line = 1; line < 4; ++line)
    {
        const auto xLine = grid.getX() + grid.getWidth() * (float) line / 4.0f;
        const auto yLine = grid.getY() + grid.getHeight() * (float) line / 4.0f;
        g.drawVerticalLine ((int) xLine, grid.getY(), grid.getBottom());
        g.drawHorizontalLine ((int) yLine, grid.getX(), grid.getRight());
    }

    g.setColour (edge.withAlpha (0.35f));
    g.drawLine (grid.getX(), grid.getY(), grid.getRight(), grid.getBottom(), 1.0f);
    g.drawLine (grid.getRight(), grid.getY(), grid.getX(), grid.getBottom(), 1.0f);

    const auto px = grid.getX() + grid.getWidth() * (x / 100.0f);
    const auto py = grid.getY() + grid.getHeight() * (1.0f - y / 100.0f);
    const juce::Point<float> puck (px, py);

    g.setColour (magenta.withAlpha (0.08f));
    g.fillEllipse (juce::Rectangle<float> (40.0f, 40.0f).withCentre (puck));
    g.setColour (magenta.withAlpha (0.2f));
    g.fillEllipse (juce::Rectangle<float> (20.0f, 20.0f).withCentre (puck));
    g.setColour (magenta);
    g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (puck));
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.fillEllipse (juce::Rectangle<float> (2.5f, 2.5f).withCentre (puck));

    g.setColour (magenta.withAlpha (0.55f));
    g.drawVerticalLine ((int) px, grid.getY(), grid.getBottom());
    g.drawHorizontalLine ((int) py, grid.getX(), grid.getRight());

    g.setFont (mono (6.4f, true));
    g.setColour (faint.brighter (0.3f));
    g.drawText ("XY", grid.reduced (2.0f, 1.0f).removeFromTop (9.0f), juce::Justification::topLeft);
}

//==============================================================================
PerformancePanel::PerformancePanel (Duplik8AudioProcessor& p)
    : processor (p),
      pad (p),
      aLevelKnob (p, params::id::aLevel, "A LEVEL", amber),
      bLevelKnob (p, params::id::bLevel, "B LEVEL", amber),
      aMuteChip (p, params::id::aMute, "A MUTE", red),
      bMuteChip (p, params::id::bMute, "B MUTE", red)
{
    addAndMakeVisible (pad);

    const char* macroIds[4] { params::id::macro1, params::id::macro2, params::id::macro3, params::id::macro4 };

    for (int i = 0; i < 4; ++i)
    {
        macros[(size_t) i] = std::make_unique<Knob> (p, macroIds[i], "MACRO " + juce::String (i + 1), magenta);
        addAndMakeVisible (*macros[(size_t) i]);
    }

    addAndMakeVisible (aLevelKnob);
    addAndMakeVisible (bLevelKnob);
    addAndMakeVisible (aMuteChip);
    addAndMakeVisible (bMuteChip);

    const std::array<std::pair<int, const char*>, 10> definitions {{
        { 1, "L1" }, { 2, "L2" }, { 3, "L3" }, { 4, "L4" }, { 5, "J1" },
        { 6, "J2" }, { 7, "S1" }, { 8, "S2" }, { 9, "EV" }, { 10, "M1" }
    }};

    for (int i = 0; i < 10; ++i)
    {
        chips[(size_t) i] = std::make_unique<ModSourceChip> (p, definitions[(size_t) i].first,
                                                             definitions[(size_t) i].second);
        addAndMakeVisible (*chips[(size_t) i]);
    }

    startTimerHz (10);
}

void PerformancePanel::timerCallback()
{
    repaint();
}

void PerformancePanel::resized()
{
    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);

    auto xyRow = content.removeFromTop (juce::jlimit (88, 150, content.getHeight() - 138));
    pad.setBounds (xyRow.removeFromLeft (juce::jmin (xyRow.getHeight(), xyRow.getWidth())).reduced (2));

    if (xyRow.getWidth() > 20)
    {
        // Status area beside the pad is painted, not interactive.
    }

    auto macroRow = content.removeFromTop (52);
    const auto macroWidth = macroRow.getWidth() / 4;

    for (int i = 0; i < 4; ++i)
        macros[(size_t) i]->setBounds (macroRow.removeFromLeft (macroWidth).reduced (2, 0));

    auto engineRow = content.removeFromTop (46);
    auto leftEngine = engineRow.removeFromLeft (engineRow.getWidth() / 2);
    aLevelKnob.setBounds (leftEngine.removeFromLeft (46).reduced (1));
    aMuteChip.setBounds (leftEngine.removeFromRight (58).reduced (2, 11));

    auto rightEngine = engineRow;
    bLevelKnob.setBounds (rightEngine.removeFromLeft (46).reduced (1));
    bMuteChip.setBounds (rightEngine.removeFromRight (58).reduced (2, 11));

    auto chipRowA = content.removeFromTop (20);
    auto chipRowB = content.removeFromTop (20);

    for (int i = 0; i < 10; ++i)
    {
        auto& row = i < 5 ? chipRowA : chipRowB;
        const auto width = row.getWidth() / 5;
        chips[(size_t) i]->setBounds (row.removeFromLeft (width).reduced (2, 1));
    }
}

void PerformancePanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat().reduced (0.5f), magenta, "PERFORMANCE / MACRO / MOD SOURCES", "03");

    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    auto xyRow = content.removeFromTop (juce::jlimit (88, 150, content.getHeight() - 138));
    auto padArea = xyRow.removeFromLeft (juce::jmin (xyRow.getHeight(), xyRow.getWidth())).reduced (2);

    if (xyRow.getWidth() > 40)
    {
        auto info = xyRow.reduced (8, 2).toFloat();
        g.setFont (mono (6.6f, true));
        g.setColour (faint.brighter (0.2f));
        g.drawText ("DRAG TO", info.removeFromTop (9.0f), juce::Justification::topLeft);
        g.drawText ("MUTATE", info.removeFromTop (9.0f), juce::Justification::topLeft);
        info.removeFromTop (5.0f);
        g.setFont (mono (7.0f, true));
        g.setColour (magenta);
        g.drawText ("MOD", info.removeFromTop (10.0f), juce::Justification::topLeft);
        g.drawText ("SOURCES", info.removeFromTop (10.0f), juce::Justification::topLeft);
        g.drawText ("DRAG", info.removeFromTop (10.0f), juce::Justification::topLeft);
    }

    juce::ignoreUnused (padArea);
}

} // namespace duplik8
