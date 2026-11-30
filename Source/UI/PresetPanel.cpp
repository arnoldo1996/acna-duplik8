#include "PresetPanel.h"

#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;

PresetPanel::PresetPanel (Duplik8AudioProcessor& p) : processor (p)
{
    listBox.setModel (this);
    listBox.setRowHeight (24);
    listBox.setColour (juce::ListBox::backgroundColourId, panelDeep);
    listBox.setColour (juce::ListBox::outlineColourId, edge);
    addAndMakeVisible (listBox);

    loadButton.setColour (juce::TextButton::buttonColourId, amberDeep);
    saveButton.setColour (juce::TextButton::buttonColourId, panel);
    deleteButton.setColour (juce::TextButton::buttonColourId, panel);
    initButton.setColour (juce::TextButton::buttonColourId, panel);
    addAndMakeVisible (loadButton);
    addAndMakeVisible (saveButton);
    addAndMakeVisible (deleteButton);
    addAndMakeVisible (initButton);

    loadButton.onClick = [this] { loadSelected(); };
    saveButton.onClick = [this] { saveAsDialog(); };
    deleteButton.onClick = [this] { deleteSelected(); };
    initButton.onClick = [this] { processor.loadFactoryProgram (0); };

    morphSetA.setClickingTogglesState (false);
    morphSetB.setClickingTogglesState (false);
    morphSetA.setColour (juce::TextButton::buttonOnColourId, cyan);
    morphSetB.setColour (juce::TextButton::buttonOnColourId, cyan);
    addAndMakeVisible (morphSetA);
    addAndMakeVisible (morphSetB);

    morphSetA.onClick = [this]
    {
        processor.captureMorphSnapshot (0);
        updateMorphUi();
    };

    morphSetB.onClick = [this]
    {
        processor.captureMorphSnapshot (1);
        updateMorphUi();
    };

    morphSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    morphSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 32, 18);
    morphSlider.setRange (0.0, 100.0, 1.0);
    morphSlider.setTextValueSuffix ("%");
    morphSlider.setValue (0.0, juce::dontSendNotification);
    morphSlider.setColour (juce::Slider::trackColourId, juce::Colours::transparentBlack);
    morphSlider.setColour (juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
    morphSlider.setColour (juce::Slider::thumbColourId, magenta);
    morphSlider.setColour (juce::Slider::textBoxTextColourId, magenta);
    morphSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    morphSlider.onValueChange = [this]
    {
        pendingMorph = juce::jlimit (0.0f, 1.0f, (float) morphSlider.getValue() / 100.0f);
        repaint();
    };
    addAndMakeVisible (morphSlider);

    updateMorphUi();

    processor.getChangeBroadcaster().addChangeListener (this);
    rebuild();
    startTimerHz (20);
}

PresetPanel::~PresetPanel()
{
    stopTimer();
    processor.getChangeBroadcaster().removeChangeListener (this);
    listBox.setModel (nullptr);
}

void PresetPanel::rebuild()
{
    files = processor.getUserPresetFiles();
    listBox.updateContent();

    const auto factoryCount = Duplik8AudioProcessor::getFactoryProgramCount();

    if (selectedRow < 0)
        selectedRow = juce::jlimit (0, factoryCount - 1, processor.getCurrentProgram());

    if (selectedRow >= factoryCount + files.size())
        selectedRow = 0;

    listBox.selectRow (selectedRow, juce::dontSendNotification);
    deleteButton.setEnabled (selectedRow >= factoryCount);
    repaint();
}

void PresetPanel::changeListenerCallback (juce::ChangeBroadcaster*)
{
    rebuild();
}

void PresetPanel::timerCallback()
{
    if (processor.getCurrentProgram() != lastProgram)
    {
        lastProgram = processor.getCurrentProgram();
        selectedRow = lastProgram;
        listBox.selectRow (selectedRow, juce::dontSendNotification);
        repaint();
    }

    if (pendingMorph >= 0.0f)
    {
        processor.setMorphAmount (pendingMorph);
        lastAppliedMorph = pendingMorph;
        pendingMorph = -1.0f;
    }

    if (! morphSlider.isMouseButtonDown())
    {
        const auto amount = processor.getMorphAmount();

        if (std::abs (amount * 100.0f - (float) morphSlider.getValue()) > 0.05f)
            morphSlider.setValue (amount * 100.0, juce::dontSendNotification);
    }

    updateMorphUi();
}

void PresetPanel::updateMorphUi()
{
    const auto aValid = processor.hasMorphSnapshot (0);
    const auto bValid = processor.hasMorphSnapshot (1);

    morphSetA.setButtonText (aValid ? "A SET" : "SET A");
    morphSetB.setButtonText (bValid ? "B SET" : "SET B");
    morphSetA.setToggleState (aValid, juce::dontSendNotification);
    morphSetB.setToggleState (bValid, juce::dontSendNotification);
}

int PresetPanel::getNumRows()
{
    return Duplik8AudioProcessor::getFactoryProgramCount() + files.size();
}

void PresetPanel::paintListBoxItem (int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
    const auto factoryCount = Duplik8AudioProcessor::getFactoryProgramCount();
    const auto isFactory = rowNumber < factoryCount;
    const auto name = isFactory
                          ? Duplik8AudioProcessor::getFactoryProgramName (rowNumber)
                          : files[rowNumber - factoryCount].getFileNameWithoutExtension();

    if (rowIsSelected)
    {
        g.setColour (amber.withAlpha (0.12f));
        g.fillRect (0, 0, width, height);
        g.setColour (amber.withAlpha (0.5f));
        g.fillRect (0, 0, 2, height);
    }

    auto area = juce::Rectangle<int> (0, 0, width, height).reduced (8, 0);

    g.setFont (mono (7.0f, true));
    g.setColour (isFactory ? amber : cyan);
    g.drawText (isFactory ? "F" : "U", area.removeFromLeft (14), juce::Justification::centredLeft);

    g.setFont (mono (8.5f, isFactory));
    g.setColour (rowIsSelected ? text : text.withAlpha (0.8f));
    g.drawText (name, area, juce::Justification::centredLeft);

    g.setColour (edge.withAlpha (0.5f));
    g.drawHorizontalLine (height - 1, 0.0f, (float) width);
}

void PresetPanel::listBoxItemDoubleClicked (int rowNumber, const juce::MouseEvent&)
{
    selectedRow = rowNumber;
    listBox.selectRow (rowNumber);
    loadSelected();
}

void PresetPanel::selectedRowsChanged (int lastRowSelected)
{
    selectedRow = lastRowSelected;
    const auto factoryCount = Duplik8AudioProcessor::getFactoryProgramCount();
    deleteButton.setEnabled (selectedRow >= factoryCount);

    if (selectedRow >= 0 && selectedRow < factoryCount)
        description = Duplik8AudioProcessor::getFactoryProgramDescription (selectedRow);
    else
        description = "User preset stored in the DUPLIK8 preset folder.";

    repaint();
}

void PresetPanel::loadSelected()
{
    if (selectedRow < 0)
        return;

    const auto factoryCount = Duplik8AudioProcessor::getFactoryProgramCount();

    if (selectedRow < factoryCount)
    {
        processor.loadFactoryProgram (selectedRow);
        return;
    }

    const auto file = files[selectedRow - factoryCount];
    juce::String error;

    if (! processor.loadUserPreset (file, error))
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Preset", error);
}

void PresetPanel::saveAsDialog()
{
    auto directory = Duplik8AudioProcessor::getUserPresetDirectory();
    directory.createDirectory();

    fileChooser = std::make_unique<juce::FileChooser> ("Save DUPLIK8 preset",
                                                       directory.getChildFile ("NEW PRESET.duplik8"),
                                                       "*.duplik8");

    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& chooser)
                              {
                                  auto file = chooser.getResult();

                                  if (file == juce::File())
                                      return;

                                  if (! file.hasFileExtension ("duplik8"))
                                      file = file.withFileExtension ("duplik8");

                                  juce::String error;

                                  if (! processor.saveUserPreset (file, error))
                                      juce::AlertWindow::showMessageBoxAsync (
                                          juce::MessageBoxIconType::WarningIcon, "Preset", error);
                                  else
                                      rebuild();
                              });
}

void PresetPanel::deleteSelected()
{
    const auto factoryCount = Duplik8AudioProcessor::getFactoryProgramCount();

    if (selectedRow < factoryCount || selectedRow - factoryCount >= files.size())
        return;

    const auto file = files[selectedRow - factoryCount];

    juce::AlertWindow::showOkCancelBox (
        juce::MessageBoxIconType::QuestionIcon,
        "Delete preset",
        "Delete \"" + file.getFileNameWithoutExtension() + "\"?",
        "Delete", "Cancel", nullptr,
        juce::ModalCallbackFunction::create ([this, file] (int result)
        {
            if (result == 1)
            {
                file.deleteFile();
                selectedRow = 0;
                rebuild();
            }
        }));
}

void PresetPanel::resized()
{
    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    auto actions = content.removeFromRight (150);
    content.removeFromRight (8);

    content.removeFromBottom (56);
    content.removeFromBottom (4);
    listBox.setBounds (content);

    actions.removeFromBottom (50);
    actions.removeFromBottom (2);
    morphPanelBounds = actions.removeFromBottom (94);
    actions.removeFromBottom (4);

    loadButton.setBounds (actions.removeFromTop (28).reduced (0, 2));
    actions.removeFromTop (4);
    saveButton.setBounds (actions.removeFromTop (24).reduced (0, 2));
    actions.removeFromTop (4);
    deleteButton.setBounds (actions.removeFromTop (24).reduced (0, 2));
    actions.removeFromTop (4);
    initButton.setBounds (actions.removeFromTop (24).reduced (0, 2));

    auto morph = morphPanelBounds.reduced (3, 1);
    morph.removeFromTop (15);
    auto buttons = morph.removeFromTop (20);

    morphSetA.setBounds (buttons.removeFromLeft (buttons.getWidth() / 2).reduced (1, 0));
    morphSetB.setBounds (buttons.reduced (1, 0));
    morph.removeFromTop (3);
    morphSlider.setBounds (morph.removeFromTop (22));
}

void PresetPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat().reduced (0.5f), amber, "PRESET LIBRARY / FACTORY + USER", "07");

    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    auto info = content.removeFromRight (150);
    content.removeFromRight (8);

    auto details = content.removeFromBottom (56).toFloat();
    g.setColour (panelDeep.withAlpha (0.55f));
    g.fillRoundedRectangle (details, 3.0f);
    g.setColour (edge.withAlpha (0.7f));
    g.drawRoundedRectangle (details.reduced (0.5f), 3.0f, 1.0f);

    auto textArea = details.reduced (8.0f, 5.0f);
    g.setFont (mono (6.2f, true));
    g.setColour (faint.brighter (0.3f));
    g.drawText ("NOTES", textArea.removeFromTop (10.0f), juce::Justification::centredLeft);

    g.setFont (mono (7.2f));
    g.setColour (theme::text.withAlpha (0.85f));
    g.drawFittedText (description.isNotEmpty() ? description : "Select a preset to inspect its intent.",
                      textArea.toNearestInt(), juce::Justification::topLeft, 3);

    auto footer = info.removeFromBottom (50).toFloat();
    g.setFont (mono (6.2f, true));
    g.setColour (faint.brighter (0.2f));
    g.drawText ("CURRENT", footer.removeFromTop (10.0f), juce::Justification::centredLeft);
    g.setFont (mono (8.0f, true));
    g.setColour (amber);
    g.drawFittedText (processor.getProgramName (processor.getCurrentProgram()),
                      footer.toNearestInt(), juce::Justification::topLeft, 2);

    if (! morphPanelBounds.isEmpty())
    {
        const auto morphBounds = morphPanelBounds.toFloat();
        g.setColour (panelDeep.withAlpha (0.65f));
        g.fillRoundedRectangle (morphBounds, 3.0f);
        g.setColour (magenta.withAlpha (0.35f));
        g.drawRoundedRectangle (morphBounds.reduced (0.5f), 3.0f, 1.0f);

        auto header = morphPanelBounds.reduced (6, 2).removeFromTop (13);
        g.setFont (mono (6.4f, true));
        g.setColour (magenta);
        g.drawText ("PRESET MORPH", header, juce::Justification::centredLeft);
        g.setColour (faint.brighter (0.25f));
        g.drawText ("A > B", header, juce::Justification::centredRight);

        if (morphSlider.getWidth() > 20)
        {
            auto track = morphSlider.getBounds().toFloat().withTrimmedRight (36.0f).reduced (2.0f, 0.0f);
            const auto centreY = track.getCentreY();
            const auto proportion = juce::jlimit (0.0f, 1.0f, (float) morphSlider.getValue() / 100.0f);

            g.setColour (edge);
            g.fillRoundedRectangle (track.withSizeKeepingCentre (track.getWidth(), 4.0f), 2.0f);
            g.setColour (magenta.withAlpha (0.8f));
            g.fillRoundedRectangle (track.withWidth (track.getWidth() * proportion)
                                         .withSizeKeepingCentre (track.getWidth() * proportion, 4.0f), 2.0f);
            g.setColour (edgeBright.withAlpha (0.6f));
            g.drawVerticalLine ((int) track.getCentreX(), centreY - 3.0f, centreY + 3.0f);
        }
    }
}

} // namespace duplik8
