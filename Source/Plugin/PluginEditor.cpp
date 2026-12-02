#include "PluginEditor.h"

namespace duplik8
{

Duplik8AudioProcessorEditor::Duplik8AudioProcessorEditor (Duplik8AudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);

    main = std::make_unique<MainComponent> (p);
    addAndMakeVisible (*main);

    setSize (1360, 900);
    setResizable (true, true);
    setResizeLimits (1200, 820, 2200, 1440);
    setWantsKeyboardFocus (true);
}

Duplik8AudioProcessorEditor::~Duplik8AudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

bool Duplik8AudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    if (acna::brandtheme::handleThemeKey (key))
    {
        repaint();
        return true;
    }
    return false;
}

void Duplik8AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme::background);
}

void Duplik8AudioProcessorEditor::resized()
{
    if (main != nullptr)
        main->setBounds (getLocalBounds());
}

void Duplik8AudioProcessorEditor::showPanel (int index)
{
    if (main != nullptr)
        main->showPanel (index);
}

} // namespace duplik8

