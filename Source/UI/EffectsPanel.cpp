#include "EffectsPanel.h"

#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;

EffectsPanel::EffectsPanel (Duplik8AudioProcessor& p) : processor (p)
{
    const std::array<std::pair<const char*, const char*>, 20> knobDefinitions {{
        { params::id::fxCutoff,       "CUTOFF" },
        { params::id::fxResonance,    "RESONANCE" },
        { params::id::fxFilterDrive,  "DRIVE" },
        { params::id::fxDrive,        "AMOUNT" },
        { params::id::fxFeedback,     "FEEDBACK" },
        { params::id::fxFbDelay,      "DELAY" },
        { params::id::fxFbDamp,       "DAMPING" },
        { params::id::fxReverbSize,   "SIZE" },
        { params::id::fxReverbDamp,   "DAMP" },
        { params::id::fxReverbMod,    "MOD" },
        { params::id::fxReverbMix,    "MIX" },
        { params::id::fxWidth,        "WIDTH" },
        { params::id::fxMidSide,      "MID / SIDE" },
        { params::id::fxDynamics,     "DYNAMICS" },
        { params::id::fxTransient,    "TRANSIENT" },
        { params::id::fxMix,          "FX MIX" },
        { params::id::fxGain,         "FX GAIN" },
        { params::id::mix,            "OUTPUT MIX" },
        { params::id::dryLevel,       "DRY" },
        { params::id::output,         "OUTPUT" }
    }};

    for (int i = 0; i < 20; ++i)
    {
        auto accent = i >= 15 ? amber : (i >= 4 && i <= 6 ? magenta : cyan);
        knobs[(size_t) i] = std::make_unique<Knob> (p, knobDefinitions[(size_t) i].first,
                                                    knobDefinitions[(size_t) i].second, accent);
        addAndMakeVisible (*knobs[(size_t) i]);
    }

    choices[0] = std::make_unique<ChoiceBox> (p, params::id::fxFilterType, "", amber);
    choices[1] = std::make_unique<ChoiceBox> (p, params::id::fxDriveType, "", amber);
    addAndMakeVisible (*choices[0]);
    addAndMakeVisible (*choices[1]);

    toggles[0] = std::make_unique<ToggleChip> (p, params::id::fxFilterOn, "FILTER", amber);
    toggles[1] = std::make_unique<ToggleChip> (p, params::id::fxDriveOn, "DRIVE", amber);
    toggles[2] = std::make_unique<ToggleChip> (p, params::id::fxSpaceOn, "SPACE", cyan);
    toggles[3] = std::make_unique<ToggleChip> (p, params::id::fxReverbFreeze, "FREEZE", magenta);
    toggles[4] = std::make_unique<ToggleChip> (p, params::id::fxLimiter, "LIMITER", amber);

    for (auto& toggle : toggles)
        addAndMakeVisible (*toggle);
}

void EffectsPanel::resized()
{
    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    const auto columnWidth = content.getWidth() / 7;

    for (int module = 0; module < 7; ++module)
    {
        auto column = content.removeFromLeft (module == 6 ? content.getWidth() : columnWidth).reduced (2, 0);
        auto inner = column.withTrimmedTop (18).reduced (4, 2);

        switch (module)
        {
            case 0:
            {
                toggles[0]->setBounds (inner.removeFromTop (18));
                inner.removeFromTop (2);
                choices[0]->setBounds (inner.removeFromTop (20));
                inner.removeFromTop (4);
                const auto width = inner.getWidth() / 3;
                knobs[0]->setBounds (inner.removeFromLeft (width));
                knobs[1]->setBounds (inner.removeFromLeft (width));
                knobs[2]->setBounds (inner.removeFromLeft (width));
                break;
            }
            case 1:
            {
                toggles[1]->setBounds (inner.removeFromTop (18));
                inner.removeFromTop (2);
                choices[1]->setBounds (inner.removeFromTop (20));
                inner.removeFromTop (4);
                const auto size = juce::jmin (inner.getWidth(), inner.getHeight());
                knobs[3]->setBounds (inner.withSizeKeepingCentre (size, size));
                break;
            }
            case 2:
            {
                const auto width = inner.getWidth() / 3;
                knobs[4]->setBounds (inner.removeFromLeft (width));
                knobs[5]->setBounds (inner.removeFromLeft (width));
                knobs[6]->setBounds (inner.removeFromLeft (width));
                break;
            }
            case 3:
            {
                auto toggleRow = inner.removeFromTop (18);
                toggles[2]->setBounds (toggleRow.removeFromLeft (toggleRow.getWidth() / 2));
                toggles[3]->setBounds (toggleRow.removeFromLeft (toggleRow.getWidth()));
                inner.removeFromTop (3);
                const auto width = inner.getWidth() / 2;
                const auto height = inner.getHeight() / 2;
                knobs[7]->setBounds (inner.getX(), inner.getY(), width, height);
                knobs[8]->setBounds (inner.getX() + width, inner.getY(), width, height);
                knobs[9]->setBounds (inner.getX(), inner.getY() + height, width, height);
                knobs[10]->setBounds (inner.getX() + width, inner.getY() + height, width, height);
                break;
            }
            case 4:
            {
                knobs[11]->setBounds (inner.removeFromTop (inner.getHeight() / 2));
                knobs[12]->setBounds (inner);
                break;
            }
            case 5:
            {
                const auto width = inner.getWidth() / 2;
                auto row = inner.removeFromTop (inner.getHeight() * 0.8f);
                knobs[13]->setBounds (row.removeFromLeft (width));
                knobs[14]->setBounds (row.removeFromLeft (width));
                toggles[4]->setBounds (inner.removeFromTop (18).reduced (4, 0));
                break;
            }
            case 6:
            default:
            {
                const auto width = inner.getWidth() / 3;
                auto top = inner.removeFromTop (inner.getHeight() / 2);
                knobs[15]->setBounds (top.removeFromLeft (width));
                knobs[16]->setBounds (top.removeFromLeft (width));
                knobs[17]->setBounds (top.removeFromLeft (width));
                auto bottom = inner;
                const auto bottomWidth = bottom.getWidth() / 2;
                knobs[18]->setBounds (bottom.removeFromLeft (bottomWidth));
                knobs[19]->setBounds (bottom.removeFromLeft (bottomWidth));
                break;
            }
        }
    }

    juce::ignoreUnused (processor);
}

void EffectsPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat().reduced (0.5f), amber, "CHARACTER / SPACE / FINISHING CHAIN", "06");

    auto content = getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    const auto columnWidth = content.getWidth() / 7;

    const std::array<juce::String, 7> titles { "FILTER", "DRIVE", "FEEDBACK", "SPACE", "WIDTH", "DYNAMICS", "MIX" };
    const std::array<juce::Colour, 7> accents { amber, amber, magenta, cyan, cyan, green, amber };
    const std::array<juce::String, 7> numbers { "F1", "F2", "F3", "F4", "F5", "F6", "F7" };

    for (int module = 0; module < 7; ++module)
    {
        auto column = content.removeFromLeft (module == 6 ? content.getWidth() : columnWidth).reduced (2, 0);
        const auto bounds = column.toFloat();

        g.setColour (panelDeep.withAlpha (0.42f));
        g.fillRoundedRectangle (bounds, 4.0f);
        g.setColour (edge.withAlpha (0.7f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);
        g.setColour (accents[(size_t) module].withAlpha (0.8f));
        g.fillRoundedRectangle (bounds.getX() + 2.0f, bounds.getY() + 2.0f,
                                bounds.getWidth() - 4.0f, 1.5f, 1.0f);

        auto header = column.removeFromTop (17).toFloat().reduced (7.0f, 0.0f);
        g.setFont (mono (6.8f, true));
        g.setColour (accents[(size_t) module]);
        g.drawText (numbers[(size_t) module], header.removeFromLeft (18.0f), juce::Justification::centredLeft);
        g.setColour (text.withAlpha (0.86f));
        g.drawText (titles[(size_t) module], header, juce::Justification::centredLeft);

        if (module < 6)
        {
            const auto note = juce::Point<float> (bounds.getRight() - 3.0f, bounds.getCentreY());
            g.setColour (faint.withAlpha (0.6f));
            g.fillEllipse (juce::Rectangle<float> (2.0f, 2.0f).withCentre (note));
        }
    }
}

} // namespace duplik8
