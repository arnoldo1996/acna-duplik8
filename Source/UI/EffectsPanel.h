#pragma once

#include "Duplik8Theme.h"
#include "LabeledKnob.h"
#include "Plugin/PluginProcessor.h"

namespace duplik8
{

class EffectsPanel final : public juce::Component
{
public:
    explicit EffectsPanel (Duplik8AudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Duplik8AudioProcessor& processor;
    std::array<std::unique_ptr<Knob>, 20> knobs;
    std::array<std::unique_ptr<ChoiceBox>, 2> choices;
    std::array<std::unique_ptr<ToggleChip>, 5> toggles;
};

} // namespace duplik8
