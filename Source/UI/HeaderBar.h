#pragma once

#include "Duplik8Theme.h"
#include "Plugin/PluginProcessor.h"

namespace duplik8
{

class HeaderBar final : public juce::Component,
                        private juce::Timer,
                        private juce::ChangeListener
{
public:
    explicit HeaderBar (Duplik8AudioProcessor&);
    ~HeaderBar() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void rebuildPresetList();
    void showSettingsMenu();
    void loadSampleDialog();

    Duplik8AudioProcessor& processor;
    juce::TextButton previousButton { "<" };
    juce::TextButton nextButton { ">" };
    juce::ComboBox presetBox;
    juce::TextButton abButtonA { "A" };
    juce::TextButton abButtonB { "B" };
    juce::TextButton undoButton { "UNDO" };
    juce::TextButton redoButton { "REDO" };
    juce::TextButton mutateButton { "MUT" };
    juce::TextButton settingsButton { "SET" };
    std::unique_ptr<juce::FileChooser> fileChooser;
    int lastFactoryProgram = -1;
    int selectedUserPresetId = 0;
    juce::String sampleName;
};

} // namespace duplik8
