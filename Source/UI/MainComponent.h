#pragma once

#include "CaptureGrid.h"
#include "Duplik8Theme.h"
#include "EffectsPanel.h"
#include "EnginePanels.h"
#include "HeaderBar.h"
#include "MatrixPanel.h"
#include "ModulationPanel.h"
#include "PresetPanel.h"
#include "SpectralDisplay.h"
#include "XYPad.h"

namespace duplik8
{

class MainComponent final : public juce::Component,
                            public juce::DragAndDropContainer
{
public:
    explicit MainComponent (Duplik8AudioProcessor&);
    ~MainComponent() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

    void showPanel (int index);

private:
    Duplik8AudioProcessor& processor;
    HeaderBar header;
    SpectralDisplay spectral;
    PerformancePanel performance;
    CaptureGrid capture;
    std::array<juce::TextButton, 6> tabs;
    std::array<juce::Component*, 6> panels {};
    int activePanel = 0;
};

} // namespace duplik8
