#include "MatrixPanel.h"

#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;

MatrixRow::MatrixRow (Duplik8AudioProcessor& p, int index)
    : processor (p), routeIndex (index),
      sourceBox (p, params::id::matrixSourceID[index], "", amber),
      destBox (p, params::id::matrixDestID[index], "", cyan),
      depthSlider (p, params::id::matrixRouteDepthID[index], magenta)
{
    addAndMakeVisible (sourceBox);
    addAndMakeVisible (destBox);
    addAndMakeVisible (depthSlider);
}

void MatrixRow::resized()
{
    auto area = getLocalBounds().reduced (2, 1);
    auto depthArea = area.removeFromRight (juce::jmax (120, area.getWidth() / 3)).reduced (4, 8);
    area.removeFromRight (18);
    sourceBox.setBounds (area.removeFromLeft (juce::jmin (180, area.getWidth() / 2)).reduced (2, 0));
    area.removeFromLeft (20);
    destBox.setBounds (area.removeFromLeft (juce::jmin (170, area.getWidth())).reduced (2, 0));
    depthSlider.setBounds (depthArea);
}

void MatrixRow::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (panelDeep.withAlpha (0.55f));
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (edge.withAlpha (0.65f));
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

    g.setFont (mono (7.0f, true));
    g.setColour (amber.withAlpha (0.8f));
    g.drawText (juce::String (routeIndex + 1), bounds.reduced (7.0f, 0.0f).removeFromLeft (16.0f),
                juce::Justification::centredLeft);

    const auto arrowCentre = juce::Point<float> ((sourceBox.getRight() + destBox.getX()) * 0.5f,
                                                 (float) getHeight() * 0.62f);
    g.setColour (magenta.withAlpha (0.65f));
    g.drawLine (arrowCentre.x - 8.0f, arrowCentre.y, arrowCentre.x + 6.0f, arrowCentre.y, 1.0f);
    juce::Path arrow;
    arrow.addTriangle (arrowCentre.x + 6.0f, arrowCentre.y,
                       arrowCentre.x + 1.0f, arrowCentre.y - 3.0f,
                       arrowCentre.x + 1.0f, arrowCentre.y + 3.0f);
    g.fillPath (arrow);

    juce::ignoreUnused (processor);
}

//==============================================================================
MatrixPanel::MatrixPanel (Duplik8AudioProcessor& p)
    : processor (p),
      depthKnob (p, params::id::matrixDepth, "MATRIX DEPTH", amber),
      feedbackKnob (p, params::id::matrixFeedback, "FEEDBACK", magenta),
      delayKnob (p, params::id::matrixFbDelay, "DELAY", magenta),
      toneKnob (p, params::id::matrixFbTone, "TONE", magenta),
      sampleLevelKnob (p, params::id::matrixSampleLevel, "SAMPLE", cyan),
      loopChip (p, params::id::matrixSampleLoop, "LOOP", cyan)
{
    for (int route = 0; route < params::numMatrixRoutes; ++route)
    {
        rows[(size_t) route] = std::make_unique<MatrixRow> (p, route);
        addAndMakeVisible (*rows[(size_t) route]);
    }

    addAndMakeVisible (depthKnob);
    addAndMakeVisible (feedbackKnob);
    addAndMakeVisible (delayKnob);
    addAndMakeVisible (toneKnob);
    addAndMakeVisible (sampleLevelKnob);
    addAndMakeVisible (loopChip);

    loadButton.setColour (juce::TextButton::buttonColourId, amberDeep);
    loadButton.onClick = [this] { loadSampleDialog(); };
    addAndMakeVisible (loadButton);

    clearButton.setColour (juce::TextButton::buttonColourId, panelDeep);
    clearButton.onClick = [this] { processor.clearInjectionSample(); };
    addAndMakeVisible (clearButton);

    loadButton.setTooltip ("Inject a sample into the matrix (WAV / AIFF / FLAC / OGG)");
    clearButton.setTooltip ("Remove the injected sample");

    startTimerHz (10);
}

MatrixPanel::~MatrixPanel()
{
    stopTimer();
}

void MatrixPanel::timerCallback()
{
    feedbackAmount = processor.getParameterRealValue (params::id::matrixFeedback);
    sampleName = processor.getInjectionSampleName();
    repaint();
}

void MatrixPanel::loadSampleDialog()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Load injection sample",
        juce::File::getSpecialLocation (juce::File::userMusicDirectory),
        "*.wav;*.aif;*.aiff;*.flac;*.ogg");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& chooser)
                              {
                                  const auto file = chooser.getResult();

                                  if (file.existsAsFile())
                                  {
                                      juce::String error;

                                      if (! processor.loadInjectionSample (file, error))
                                          juce::AlertWindow::showMessageBoxAsync (
                                              juce::MessageBoxIconType::WarningIcon, "Sample", error);
                                  }
                              });
}

void MatrixPanel::resized()
{
    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    auto right = content.removeFromRight (juce::jlimit (300, 380, (int) (content.getWidth() * 0.3f)));
    content.removeFromRight (8);

    content.removeFromTop (12);
    const auto rowHeight = content.getHeight() / params::numMatrixRoutes;

    for (auto& row : rows)
        row->setBounds (content.removeFromTop (rowHeight).reduced (0, 1));

    auto rightTop = right.removeFromTop (right.getHeight() / 2);
    const auto knobWidth = rightTop.getWidth() / 5;

    depthKnob.setBounds (rightTop.removeFromLeft (knobWidth));
    feedbackKnob.setBounds (rightTop.removeFromLeft (knobWidth));
    delayKnob.setBounds (rightTop.removeFromLeft (knobWidth));
    toneKnob.setBounds (rightTop.removeFromLeft (knobWidth));
    sampleLevelKnob.setBounds (rightTop.removeFromLeft (knobWidth));

    auto buttonRow = right.removeFromTop (26);
    loopChip.setBounds (buttonRow.removeFromLeft (62).reduced (2, 1));
    loadButton.setBounds (buttonRow.removeFromLeft (104).reduced (2, 1));
    clearButton.setBounds (buttonRow.removeFromLeft (62).reduced (2, 1));

    right.removeFromTop (4);
    // The lower right area is used for the routing schematic in paint().
}

void MatrixPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat().reduced (0.5f), magenta, "MUTATION MATRIX / AUDIO ROUTING", "04");

    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    auto right = content.removeFromRight (juce::jlimit (300, 380, (int) (content.getWidth() * 0.3f)));
    content.removeFromRight (8);

    auto columnHeader = content.removeFromTop (12);
    g.setFont (mono (6.2f, true));
    g.setColour (faint.brighter (0.2f));
    g.drawText ("SOURCE", columnHeader.removeFromLeft (180), juce::Justification::centredLeft);
    g.drawText ("DESTINATION", columnHeader.removeFromLeft (190), juce::Justification::centredLeft);
    g.drawText ("DEPTH", columnHeader, juce::Justification::centredRight);

    // Right-hand schematic.
    auto schematic = right.withTrimmedTop ((int) (right.getHeight() * 0.5f) + 38).reduced (2, 2).toFloat();

    if (schematic.getHeight() > 40.0f)
    {
        g.setColour (panelDeep.withAlpha (0.45f));
        g.fillRoundedRectangle (schematic, 3.0f);
        g.setColour (edge);
        g.drawRoundedRectangle (schematic, 3.0f, 1.0f);

        auto inner = schematic.reduced (10.0f, 12.0f);
        const auto leftX = inner.getX() + 18.0f;
        const auto rightX = inner.getRight() - 18.0f;
        const auto topY = inner.getY() + 12.0f;
        const auto bottomY = inner.getBottom() - 12.0f;

        const std::array<juce::String, 5> sources { "IN", "A", "B", "SMP", "FB" };
        const std::array<juce::String, 5> destinations { "A IN", "B IN", "FLT", "SPC", "FB" };

        g.setFont (mono (6.0f, true));

        for (int i = 0; i < 5; ++i)
        {
            const auto y = topY + (bottomY - topY) * (float) i / 4.0f;
            g.setColour (amber.withAlpha (0.8f));
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ leftX, y }));
            g.setColour (muted);
            g.drawText (sources[(size_t) i], juce::Rectangle<float> (leftX - 16.0f, y + 3.0f, 34.0f, 8.0f),
                        juce::Justification::centred);

            g.setColour (cyan.withAlpha (0.8f));
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ rightX, y }));
            g.setColour (muted);
            g.drawText (destinations[(size_t) i], juce::Rectangle<float> (rightX - 16.0f, y + 3.0f, 34.0f, 8.0f),
                        juce::Justification::centred);
        }

        // Draw the active routes as amber paths.
        for (int route = 0; route < params::numMatrixRoutes; ++route)
        {
            const auto source = (int) std::lround (processor.getParameterRealValue (params::id::matrixSourceID[route]));
            const auto dest = (int) std::lround (processor.getParameterRealValue (params::id::matrixDestID[route]));
            const auto depth = processor.getParameterRealValue (params::id::matrixRouteDepthID[route]);

            if (source <= 0 || dest <= 0 || std::abs (depth) < 0.5f)
                continue;

            const auto sourceMap = source == 1 ? 0 : source == 2 ? 1 : source == 3 ? 2 : source == 5 ? 3 : 4;
            const auto destMap = dest == 1 ? 0 : dest == 2 ? 1 : dest == 3 ? 2 : dest == 4 ? 3 : 4;
            const auto yA = topY + (bottomY - topY) * (float) sourceMap / 4.0f;
            const auto yB = topY + (bottomY - topY) * (float) destMap / 4.0f;

            g.setColour (magenta.withAlpha (juce::jlimit (0.2f, 0.9f, std::abs (depth) / 100.0f)));
            g.drawLine (leftX + 4.0f, yA, rightX - 4.0f, yB, 1.0f);
        }
    }
}

} // namespace duplik8
