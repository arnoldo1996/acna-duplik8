#include "SpectralDisplay.h"

#include "Plugin/Parameters.h"

namespace duplik8
{

using namespace theme;

SpectralDisplay::SpectralDisplay (Duplik8AudioProcessor& p)
    : processor (p), orbit (p)
{
    addAndMakeVisible (orbit);
    startTimerHz (30);
}

void SpectralDisplay::resized()
{
    auto content = getLocalBounds().withTrimmedTop (30).reduced (10, 6);
    const auto orbitWidth = juce::jlimit (190, 300, (int) (content.getWidth() * 0.34f));
    orbit.setBounds (content.removeFromRight (orbitWidth).reduced (2, 0));
}

void SpectralDisplay::timerCallback()
{
    processor.getSpectrum (snapshot);
    processor.getHarmonics (harmonics);

    const auto peak = snapshot.peak;
    peakHold = juce::jmax (peak, peakHold * 0.985f);
    peakHoldDecay = peak;

    repaint();
}

void SpectralDisplay::drawSpectrum (juce::Graphics& g, juce::Rectangle<float> area)
{
    // Grid.
    const std::array<float, 9> frequencies { 30.0f, 60.0f, 120.0f, 250.0f, 500.0f, 1000.0f,
                                             2000.0f, 5000.0f, 10000.0f };
    const auto logMin = std::log (20.0f);
    const auto logMax = std::log (20000.0f);

    g.setFont (mono (6.5f, true));

    for (const auto frequency : frequencies)
    {
        const auto proportion = (std::log (frequency) - logMin) / (logMax - logMin);
        const auto x = area.getX() + area.getWidth() * proportion;

        g.setColour (edge.withAlpha (0.55f));
        g.drawVerticalLine ((int) x, area.getY(), area.getBottom());

        g.setColour (faint.withAlpha (0.75f));
        const auto label = frequency >= 1000.0f ? juce::String (frequency / 1000.0f, 0) + "k"
                                                : juce::String ((int) frequency);
        g.drawText (label, juce::Rectangle<float> (x - 16.0f, area.getBottom() - 9.0f, 32.0f, 9.0f),
                    juce::Justification::centred);
    }

    for (int line = 0; line <= 4; ++line)
    {
        const auto y = area.getY() + area.getHeight() * (float) line / 4.0f;
        g.setColour (edge.withAlpha (0.4f));
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());
    }

    // Spectrum.
    juce::Path spectrum;
    const auto count = (int) snapshot.spectrum.size();
    spectrum.startNewSubPath (area.getX(), area.getBottom());

    for (int i = 0; i < count; ++i)
    {
        const auto x = area.getX() + area.getWidth() * (float) i / (float) (count - 1);
        const auto y = area.getBottom() - juce::jlimit (0.0f, 1.0f, snapshot.spectrum[(size_t) i]) * area.getHeight();
        spectrum.lineTo (x, y);
    }

    spectrum.lineTo (area.getRight(), area.getBottom());
    spectrum.closeSubPath();

    juce::ColourGradient fillGradient (cyan.withAlpha (0.42f), area.getX(), area.getY(),
                                       cyan.withAlpha (0.03f), area.getX(), area.getBottom(), false);
    g.setGradientFill (fillGradient);
    g.fillPath (spectrum);

    juce::Path outline;
    outline.startNewSubPath (area.getX(), area.getBottom());

    for (int i = 0; i < count; ++i)
    {
        const auto x = area.getX() + area.getWidth() * (float) i / (float) (count - 1);
        const auto y = area.getBottom() - juce::jlimit (0.0f, 1.0f, snapshot.spectrum[(size_t) i]) * area.getHeight();
        outline.lineTo (x, y);
    }

    g.setColour (cyan.withAlpha (0.9f));
    g.strokePath (outline, juce::PathStrokeType (1.0f));

    // Harmonic peaks.
    const auto fundamental = snapshot.fundamental;

    if (fundamental > 20.0f && snapshot.confidence > 0.2f)
    {
        auto maximum = 1.0e-5f;

        for (const auto value : snapshot.harmonics)
            maximum = juce::jmax (maximum, value);

        for (int harmonic = 0; harmonic < (int) snapshot.harmonics.size(); ++harmonic)
        {
            const auto frequency = fundamental * (float) (harmonic + 1);

            if (frequency >= 20000.0f)
                break;

            const auto proportion = (std::log (frequency) - logMin) / (logMax - logMin);
            const auto x = area.getX() + area.getWidth() * proportion;
            const auto amplitude = juce::jlimit (0.0f, 1.0f, snapshot.harmonics[(size_t) harmonic] / maximum);
            const auto height = area.getHeight() * (0.04f + amplitude * 0.36f);

            g.setColour (amber.withAlpha (0.22f + amplitude * 0.55f));
            g.drawVerticalLine ((int) x, area.getBottom() - height, area.getBottom() - 2.0f);

            if (harmonic < 12)
            {
                g.setFont (mono (6.0f, true));
                g.setColour (amber.withAlpha (0.8f));
                g.drawText (juce::String (harmonic + 1),
                            juce::Rectangle<float> (x - 6.0f, area.getBottom() - height - 9.0f, 12.0f, 8.0f),
                            juce::Justification::centred);
            }
        }
    }

    // Waveform ribbon.
    auto waveArea = area.removeFromBottom (area.getHeight() * 0.24f).reduced (0.0f, 3.0f);
    juce::Path wave;
    const auto waveCount = (int) snapshot.waveform.size();

    for (int i = 0; i < waveCount; ++i)
    {
        const auto x = waveArea.getX() + waveArea.getWidth() * (float) i / (float) (waveCount - 1);
        const auto value = juce::jlimit (-1.0f, 1.0f, snapshot.waveform[(size_t) i]);
        const auto y = waveArea.getCentreY() - value * waveArea.getHeight() * 0.45f;

        if (i == 0)
            wave.startNewSubPath (x, y);
        else
            wave.lineTo (x, y);
    }

    g.setColour (amber.withAlpha (0.55f));
    g.strokePath (wave, juce::PathStrokeType (0.9f));

    // Input / output level markers.
    juce::ignoreUnused (peakHold, peakHoldDecay);
}

void SpectralDisplay::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    drawPanel (g, bounds, cyan, "SPECTRAL FIELD / HARMONIC ORBIT", "01");

    auto content = getLocalBounds().withTrimmedTop (30).reduced (10, 6);
    const auto orbitWidth = juce::jlimit (190, 300, (int) (content.getWidth() * 0.34f));
    auto spectrumArea = content.removeFromLeft (content.getWidth() - orbitWidth - 6);
    spectrumArea.removeFromTop (22.0f);

    g.setColour (panelDeep.withAlpha (0.6f));
    g.fillRoundedRectangle (spectrumArea.toFloat(), 3.0f);
    g.setColour (edge.withAlpha (0.8f));
    g.drawRoundedRectangle (spectrumArea.toFloat(), 3.0f, 1.0f);

    const auto analysisArea = spectrumArea.toFloat().reduced (8.0f, 6.0f).withTrimmedBottom (8.0f);
    drawSpectrum (g, analysisArea);

    // Status strip.
    auto status = getLocalBounds().withTrimmedTop (30).reduced (10, 6).removeFromTop (20);

    const auto frozen = processor.getParameterRealValue (params::id::orbitFreeze) > 0.5f;
    const auto note = processor.getPitchNote();
    const auto confidence = processor.getPitchConfidence();

    drawChip (g, status.removeFromLeft (104.0f).toFloat(), "PITCH", note.isNotEmpty() ? note : "--", amber);
    status.removeFromLeft (6);
    drawChip (g, status.removeFromLeft (80.0f).toFloat(), "TRACK",
              juce::String ((int) std::lround (confidence * 100.0f)) + "%", cyan);
    status.removeFromLeft (6);
    drawChip (g, status.removeFromLeft (86.0f).toFloat(), "SLOTS",
              juce::String (processor.getReadySlotCount()) + " / 8", green);
    status.removeFromLeft (6);
    drawChip (g, status.removeFromLeft (92.0f).toFloat(), "GRAINS",
              juce::String (processor.getActiveGrainCount()), magenta);

    if (frozen)
    {
        auto badge = status.removeFromRight (86.0f).toFloat();
        badge = badge.withSizeKeepingCentre (82.0f, 15.0f);
        g.setColour (magenta.withAlpha (0.14f));
        g.fillRoundedRectangle (badge, 2.0f);
        g.setColour (magenta.withAlpha (0.8f));
        g.drawRoundedRectangle (badge.reduced (0.5f), 2.0f, 1.0f);
        g.setFont (mono (7.0f, true));
        g.drawText ("ORBIT FROZEN", badge, juce::Justification::centred);
    }
}

} // namespace duplik8
