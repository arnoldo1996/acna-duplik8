#pragma once

#include "PluginProcessor.h"
#include "UI/Duplik8LookAndFeel.h"
#include "UI/MainComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace duplik8
{

class Duplik8AudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit Duplik8AudioProcessorEditor (Duplik8AudioProcessor&);
    ~Duplik8AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    void showPanel (int index);
    MainComponent* getMainComponent() const noexcept { return main.get(); }

private:
    Duplik8AudioProcessor& processor;
    Duplik8LookAndFeel lookAndFeel;
    std::unique_ptr<MainComponent> main;
    juce::TooltipWindow tooltipWindow { this, 700 };
};

} // namespace duplik8
