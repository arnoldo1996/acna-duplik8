#pragma once

#include "Duplik8Theme.h"
#include "Plugin/PluginProcessor.h"

namespace duplik8
{

class PresetPanel final : public juce::Component,
                          private juce::ListBoxModel,
                          private juce::ChangeListener,
                          private juce::Timer
{
public:
    explicit PresetPanel (Duplik8AudioProcessor&);
    ~PresetPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    int getNumRows() override;
    void paintListBoxItem (int rowNumber, juce::Graphics&, int width, int height, bool rowIsSelected) override;
    void listBoxItemDoubleClicked (int rowNumber, const juce::MouseEvent&) override;
    void selectedRowsChanged (int lastRowSelected) override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;

    void rebuild();
    void loadSelected();
    void saveAsDialog();
    void deleteSelected();
    void updateMorphUi();

    Duplik8AudioProcessor& processor;
    juce::ListBox listBox;
    juce::TextButton loadButton { "LOAD" };
    juce::TextButton saveButton { "SAVE AS" };
    juce::TextButton deleteButton { "DELETE" };
    juce::TextButton initButton { "INIT" };
    juce::TextButton morphSetA { "SET A" };
    juce::TextButton morphSetB { "SET B" };
    juce::Slider morphSlider;
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::Array<juce::File> files;
    int selectedRow = -1;
    juce::String description;
    int lastProgram = -1;
    juce::Rectangle<int> morphPanelBounds;
    float pendingMorph = -1.0f;
    float lastAppliedMorph = -1.0f;
};

} // namespace duplik8
