#pragma once

#include "Duplik8Theme.h"
#include "LabeledKnob.h"
#include "Plugin/PluginProcessor.h"

namespace duplik8
{

class LfoCard final : public theme::Panel
{
public:
    LfoCard (Duplik8AudioProcessor&, int lfoIndex);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Duplik8AudioProcessor& processor;
    int index = 0;
    Knob rateKnob;
    Knob phaseKnob;
    ChoiceBox shapeBox;
    ChoiceBox divisionBox;
    ToggleChip syncChip;
};

//==============================================================================
class JitterCard final : public theme::Panel
{
public:
    JitterCard (Duplik8AudioProcessor&, int jitterIndex);
    void resized() override;

private:
    Knob rateKnob;
    Knob smoothKnob;
    ChoiceBox modeBox;
};

//==============================================================================
class SeqCard final : public theme::Panel
{
public:
    SeqCard (Duplik8AudioProcessor&, int seqIndex);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Duplik8AudioProcessor& processor;
    int index = 0;
    Knob rateKnob;
    Knob stepsKnob;
    Knob probabilityKnob;
    Knob glideKnob;
    ChoiceBox patternBox;
};

//==============================================================================
class EnvCard final : public theme::Panel
{
public:
    explicit EnvCard (Duplik8AudioProcessor&);
    void resized() override;

private:
    Knob attackKnob;
    Knob releaseKnob;
    Knob sensitivityKnob;
};

//==============================================================================
class ModRouteRow final : public juce::Component
{
public:
    ModRouteRow (Duplik8AudioProcessor&, int routeIndex);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    int routeIndex = 0;
    ChoiceBox sourceBox;
    ChoiceBox destBox;
    MiniSlider depthSlider;
};

//==============================================================================
class ModulationPanel final : public juce::Component, private juce::Timer
{
public:
    explicit ModulationPanel (Duplik8AudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    Duplik8AudioProcessor& processor;
    std::array<std::unique_ptr<LfoCard>, 4> lfos;
    std::array<std::unique_ptr<JitterCard>, 2> jitters;
    std::array<std::unique_ptr<SeqCard>, 2> sequencers;
    std::unique_ptr<EnvCard> envelope;
    std::array<std::unique_ptr<ModRouteRow>, 8> routes;
};

} // namespace duplik8
