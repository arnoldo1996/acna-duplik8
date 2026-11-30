#include "HeaderBar.h"

#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;

HeaderBar::HeaderBar (Duplik8AudioProcessor& p) : processor (p)
{
    previousButton.setColour (juce::TextButton::buttonColourId, panel);
    nextButton.setColour (juce::TextButton::buttonColourId, panel);
    abButtonA.setClickingTogglesState (true);
    abButtonB.setClickingTogglesState (true);
    abButtonA.setRadioGroupId (7001);
    abButtonB.setRadioGroupId (7001);
    abButtonA.setColour (juce::TextButton::buttonOnColourId, amber);
    abButtonB.setColour (juce::TextButton::buttonOnColourId, amber);

    for (auto* button : { &previousButton, &nextButton, &undoButton, &redoButton, &mutateButton, &settingsButton })
        addAndMakeVisible (*button);

    addAndMakeVisible (presetBox);
    addAndMakeVisible (abButtonA);
    addAndMakeVisible (abButtonB);

    previousButton.onClick = [this]
    {
        selectedUserPresetId = 0;
        const auto next = juce::jmax (0, processor.getCurrentProgram() - 1);
        processor.loadFactoryProgram (next);
        rebuildPresetList();
    };

    nextButton.onClick = [this]
    {
        selectedUserPresetId = 0;
        const auto next = juce::jmin (Duplik8AudioProcessor::getFactoryProgramCount() - 1,
                                      processor.getCurrentProgram() + 1);
        processor.loadFactoryProgram (next);
        rebuildPresetList();
    };

    presetBox.onChange = [this]
    {
        const auto id = presetBox.getSelectedId();

        if (id <= 0)
            return;

        if (id <= Duplik8AudioProcessor::getFactoryProgramCount())
        {
            selectedUserPresetId = 0;
            processor.loadFactoryProgram (id - 1);
        }
        else
        {
            const auto files = processor.getUserPresetFiles();
            const auto index = id - 1000;

            if (juce::isPositiveAndBelow (index, files.size()))
            {
                juce::String error;

                if (! processor.loadUserPreset (files[index], error))
                    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                            "Preset", error);
                else
                    selectedUserPresetId = id;
            }
        }

        rebuildPresetList();
    };

    abButtonA.onClick = [this] { processor.selectAB (0); };
    abButtonB.onClick = [this] { processor.selectAB (1); };
    undoButton.onClick = [this] { processor.undo(); };
    mutateButton.setColour (juce::TextButton::buttonColourId, magentaDeep);
    mutateButton.onClick = [this] { processor.mutateParameters(); };
    redoButton.onClick = [this] { processor.redo(); };
    settingsButton.onClick = [this] { showSettingsMenu(); };

    processor.getChangeBroadcaster().addChangeListener (this);
    rebuildPresetList();
    startTimerHz (10);
}

HeaderBar::~HeaderBar()
{
    stopTimer();
    processor.getChangeBroadcaster().removeChangeListener (this);
}

void HeaderBar::rebuildPresetList()
{
    presetBox.clear (juce::dontSendNotification);

    for (int program = 0; program < Duplik8AudioProcessor::getFactoryProgramCount(); ++program)
        presetBox.addItem ("F  " + Duplik8AudioProcessor::getFactoryProgramName (program), program + 1);

    const auto files = processor.getUserPresetFiles();

    for (int index = 0; index < files.size(); ++index)
        presetBox.addItem ("U  " + files[index].getFileNameWithoutExtension(), 1000 + index);

    if (selectedUserPresetId > 0)
        presetBox.setSelectedId (selectedUserPresetId, juce::dontSendNotification);
    else
        presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);

    lastFactoryProgram = processor.getCurrentProgram();
}

void HeaderBar::timerCallback()
{
    undoButton.setEnabled (processor.canUndo());
    redoButton.setEnabled (processor.canRedo());
    abButtonA.setToggleState (processor.getActiveAB() == 0, juce::dontSendNotification);
    abButtonB.setToggleState (processor.getActiveAB() == 1, juce::dontSendNotification);

    if (processor.getCurrentProgram() != lastFactoryProgram)
    {
        lastFactoryProgram = processor.getCurrentProgram();
        presetBox.setSelectedId (lastFactoryProgram + 1, juce::dontSendNotification);
    }

    sampleName = processor.getInjectionSampleName();
    repaint();
}

void HeaderBar::changeListenerCallback (juce::ChangeBroadcaster*)
{
    rebuildPresetList();
}

void HeaderBar::showSettingsMenu()
{
    juce::PopupMenu menu;
    menu.addSectionHeader ("DUPLIK8 / SYSTEM");
    menu.addItem (1, "Load injection sample...");
    menu.addItem (2, "Clear injection sample", processor.hasInjectionSample());
    menu.addSeparator();
    menu.addItem (3, "Open preset folder");
    menu.addItem (4, "Reset orbit");
    menu.addItem (6, "Mutate parameters");
    menu.addSeparator();
    menu.addItem (5, "About ACNA DUPLIK8");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&settingsButton),
                        [this] (int result)
                        {
                            if (result == 1)
                            {
                                loadSampleDialog();
                            }
                            else if (result == 2)
                            {
                                processor.clearInjectionSample();
                            }
                            else if (result == 3)
                            {
                                auto directory = Duplik8AudioProcessor::getUserPresetDirectory();
                                directory.createDirectory();
                                directory.revealToUser();
                            }
                            else if (result == 4)
                            {
                                processor.resetOrbit();
                            }
                            else if (result == 6)
                            {
                                processor.mutateParameters();
                            }
                            else if (result == 5)
                            {
                                juce::AlertWindow::showMessageBoxAsync (
                                    juce::MessageBoxIconType::InfoIcon,
                                    "ACNA DUPLIK8",
                                    "Dual-engine resynthesis, eight-slot sustain capture and spectral mutation workstation.\n\n"
                                    "ACNA AUDIO / VST3 / build " + processor.getBuildVersion()
                                    + "\nReconstruct the signal. Sustain the fragments. Mutate the spectrum.");
                            }
                        });
}

void HeaderBar::loadSampleDialog()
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

void HeaderBar::resized()
{
    auto area = getLocalBounds().reduced (12, 8);
    area.removeFromLeft (250);

    auto right = area.removeFromRight (236);
    settingsButton.setBounds (right.removeFromRight (42).reduced (2, 6));
    right.removeFromRight (2);
    mutateButton.setBounds (right.removeFromRight (36).reduced (2, 6));
    right.removeFromRight (2);
    undoButton.setBounds (right.removeFromRight (40).reduced (2, 6));
    redoButton.setBounds (right.removeFromRight (40).reduced (2, 6));
    right.removeFromRight (4);
    abButtonB.setBounds (right.removeFromRight (22).reduced (1, 6));
    abButtonA.setBounds (right.removeFromRight (22).reduced (1, 6));

    area.removeFromRight (338);

    auto presetArea = area.reduced (8, 5);
    previousButton.setBounds (presetArea.removeFromLeft (24));
    presetArea.removeFromLeft (4);
    nextButton.setBounds (presetArea.removeFromRight (24));
    presetArea.removeFromRight (4);
    presetBox.setBounds (presetArea);
}

void HeaderBar::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient (panelTop, 0.0f, 0.0f, background, 0.0f, bounds.getHeight(), false);
    g.setGradientFill (gradient);
    g.fillAll();

    g.setColour (edge);
    g.drawHorizontalLine (getHeight() - 1, 0.0f, (float) getWidth());
    g.setColour (amber.withAlpha (0.55f));
    g.fillRect (0.0f, (float) getHeight() - 2.0f, 160.0f, 1.5f);

    auto logo = juce::Rectangle<float> (12.0f, 10.0f, 36.0f, 36.0f);
    drawLogo (g, logo);

    auto textArea = juce::Rectangle<float> (56.0f, 8.0f, 190.0f, 40.0f);
    g.setFont (mono (7.5f, true));
    g.setColour (muted);
    g.drawText ("ACNA AUDIO", textArea.removeFromTop (11.0f), juce::Justification::centredLeft);

    g.setFont (display (23.0f));
    g.setColour (text);
    g.drawText ("DUPLIK8", textArea.removeFromTop (24.0f), juce::Justification::centredLeft);

    g.setFont (mono (6.2f, true));
    g.setColour (amber.withAlpha (0.8f));
    g.drawText ("RESYNTHESIS / SUSTAIN / MUTATION", textArea, juce::Justification::centredLeft);

    // Right-side readouts.
    auto readouts = getLocalBounds().toFloat().reduced (12.0f, 8.0f);
    readouts.removeFromLeft (250.0f);
    readouts.removeFromRight (236.0f);
    auto chips = readouts.removeFromRight (338.0f);
    chips = chips.withSizeKeepingCentre (330.0f, 30.0f);

    auto cpu = chips.removeFromRight (56.0f);
    drawChip (g, cpu, "CPU", juce::String (processor.getCpuLoad(), 1) + "%",
              processor.getCpuLoad() > 75.0f ? red : (processor.getCpuLoad() > 45.0f ? amber : green));

    chips.removeFromRight (5.0f);
    auto sustainChip = chips.removeFromRight (96.0f);
    drawChip (g, sustainChip, "SUSTAIN", juce::String (processor.getReadySlotCount()) + "/8  "
                              + juce::String (processor.getActiveGrainCount()) + " GR", green);

    chips.removeFromRight (5.0f);
    auto pitch = chips.removeFromRight (70.0f);
    drawChip (g, pitch, "PITCH", processor.getPitchNote(), amber);

    chips.removeFromRight (5.0f);
    auto injection = chips.removeFromRight (88.0f);
    const auto shortSample = sampleName.isNotEmpty() ? sampleName.substring (0, 9).toUpperCase() : "NONE";
    drawChip (g, injection, "INJECTION", shortSample, sampleName.isNotEmpty() ? cyan : faint);
}

} // namespace duplik8
