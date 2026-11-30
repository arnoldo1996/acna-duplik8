#include "MainComponent.h"

namespace duplik8
{

using namespace theme;

MainComponent::MainComponent (Duplik8AudioProcessor& p)
    : processor (p),
      header (p),
      spectral (p),
      performance (p),
      capture (p),
      tabs { juce::TextButton ("A / RECONSTRUCT"), juce::TextButton ("B / SUSTAIN"),
             juce::TextButton ("MATRIX"), juce::TextButton ("MODULATION"),
             juce::TextButton ("EFFECTS"), juce::TextButton ("PRESETS") }
{
    addAndMakeVisible (header);
    addAndMakeVisible (spectral);
    addAndMakeVisible (performance);
    addAndMakeVisible (capture);

    for (int i = 0; i < 6; ++i)
    {
        tabs[(size_t) i].setClickingTogglesState (true);
        tabs[(size_t) i].setRadioGroupId (5001);
        tabs[(size_t) i].setColour (juce::TextButton::buttonOnColourId, amber);
        tabs[(size_t) i].onClick = [this, i] { showPanel (i); };
        addAndMakeVisible (tabs[(size_t) i]);
    }

    auto engineA = std::make_unique<EngineAPanel> (p);
    auto engineB = std::make_unique<EngineBPanel> (p);
    auto matrixPanel = std::make_unique<MatrixPanel> (p);
    auto modPanel = std::make_unique<ModulationPanel> (p);
    auto fxPanel = std::make_unique<EffectsPanel> (p);
    auto presetPanel = std::make_unique<PresetPanel> (p);

    panels[0] = engineA.get();
    panels[1] = engineB.get();
    panels[2] = matrixPanel.get();
    panels[3] = modPanel.get();
    panels[4] = fxPanel.get();
    panels[5] = presetPanel.get();

    addAndMakeVisible (*engineA);
    addAndMakeVisible (*engineB);
    addAndMakeVisible (*matrixPanel);
    addAndMakeVisible (*modPanel);
    addAndMakeVisible (*fxPanel);
    addAndMakeVisible (*presetPanel);

    engineA.release();
    engineB.release();
    matrixPanel.release();
    modPanel.release();
    fxPanel.release();
    presetPanel.release();

    showPanel (0);
    setSize (1360, 900);
}

void MainComponent::paint (juce::Graphics& g)
{
    juce::ignoreUnused (processor);
    drawBackground (g, getLocalBounds().toFloat());

    g.setColour (amber.withAlpha (0.06f));
    g.fillRect (0, getHeight() - 2, getWidth(), 2);
}

void MainComponent::showPanel (int index)
{
    activePanel = juce::jlimit (0, 5, index);

    for (int i = 0; i < 6; ++i)
    {
        if (panels[(size_t) i] != nullptr)
            panels[(size_t) i]->setVisible (i == activePanel);

        tabs[(size_t) i].setToggleState (i == activePanel, juce::dontSendNotification);
    }
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced (10);
    header.setBounds (area.removeFromTop (60));
    area.removeFromTop (6);

    auto topRow = area.removeFromTop (juce::jmax (270, (int) (area.getHeight() * 0.40f)));
    const auto performanceWidth = juce::jlimit (240, 300, (int) (topRow.getWidth() * 0.22f));
    performance.setBounds (topRow.removeFromRight (performanceWidth));
    topRow.removeFromRight (8);
    spectral.setBounds (topRow);

    area.removeFromTop (8);
    capture.setBounds (area.removeFromTop (juce::jlimit (126, 150, (int) (getHeight() * 0.16f))));

    area.removeFromTop (8);
    auto tabRow = area.removeFromTop (26);
    const auto tabWidth = juce::jmax (86, tabRow.getWidth() / 6);

    for (int i = 0; i < 6; ++i)
        tabs[(size_t) i].setBounds (tabRow.removeFromLeft (tabWidth).reduced (2, 0));

    area.removeFromTop (4);

    for (auto* panel : panels)
        if (panel != nullptr)
            panel->setBounds (area);
}

} // namespace duplik8
