#pragma once

#include "Duplik8Theme.h"
#include "LabeledKnob.h"
#include "Plugin/PluginProcessor.h"

namespace duplik8
{

class MatrixRow final : public juce::Component
{
public:
    MatrixRow (Duplik8AudioProcessor&, int routeIndex);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Duplik8AudioProcessor& processor;
    int routeIndex = 0;
    ChoiceBox sourceBox;
    ChoiceBox destBox;
    MiniSlider depthSlider;
};

//==============================================================================
class MatrixPanel final : public juce::Component, private juce::Timer
{
public:
    explicit MatrixPanel (Duplik8AudioProcessor&);
    ~MatrixPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void loadSampleDialog();

    Duplik8AudioProcessor& processor;
    std::array<std::unique_ptr<MatrixRow>, params::numMatrixRoutes> rows;
    Knob depthKnob;
    Knob feedbackKnob;
    Knob delayKnob;
    Knob toneKnob;
    Knob sampleLevelKnob;
    ToggleChip loopChip;
    juce::TextButton loadButton { "LOAD SAMPLE" };
    juce::TextButton clearButton { "CLEAR" };
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::String sampleName;
    float feedbackAmount = 0.0f;
};

} // namespace duplik8
