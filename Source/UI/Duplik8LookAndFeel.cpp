#include "Duplik8LookAndFeel.h"

#include "Duplik8Theme.h"

namespace duplik8
{

using namespace theme;

Duplik8LookAndFeel::Duplik8LookAndFeel()
{
    setColourScheme ({
        background, panel, panel, edge, text, panelTop, background, amber, text
    });

    setColour (juce::ResizableWindow::backgroundColourId, background);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::headerTextColourId, amber);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, amber.withAlpha (0.9f));
    setColour (juce::PopupMenu::highlightedTextColourId, background);
    setColour (juce::Slider::rotarySliderFillColourId, amber);
    setColour (juce::Slider::rotarySliderOutlineColourId, edge);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, text);
    setColour (juce::TextEditor::backgroundColourId, panelDeep);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, edge);
    setColour (juce::TextEditor::focusedOutlineColourId, amber.withAlpha (0.7f));
    setColour (juce::TextEditor::highlightColourId, amber.withAlpha (0.35f));
    setColour (juce::TextButton::buttonColourId, panel);
    setColour (juce::TextButton::buttonOnColourId, amber);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, background);
    setColour (juce::ComboBox::backgroundColourId, panelDeep);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, edge);
    setColour (juce::ComboBox::arrowColourId, amber);
    setColour (juce::TooltipWindow::backgroundColourId, panel);
    setColour (juce::TooltipWindow::textColourId, text);
    setColour (juce::ScrollBar::thumbColourId, edgeBright.withAlpha (0.7f));
    setColour (juce::ListBox::backgroundColourId, panelDeep);
    setColour (juce::ListBox::outlineColourId, edge);
    setColour (juce::ListBox::textColourId, text);
}

void Duplik8LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const juce::Point<float> centre (bounds.getCentreX(), bounds.getCentreY());
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool enabled = slider.isEnabled();
    const auto fill = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const auto accent = enabled ? fill : fill.withAlpha (0.28f);

    // Tick ring.
    g.setColour (edge.withAlpha (0.9f));

    for (int tick = 0; tick <= 10; ++tick)
    {
        const auto proportion = (float) tick / 10.0f;
        const auto tickAngle = rotaryStartAngle + proportion * (rotaryEndAngle - rotaryStartAngle);
        const auto inner = radius + 1.0f;
        const auto outer = radius + (tick % 5 == 0 ? 4.0f : 2.5f);
        g.drawLine (centre.x + std::sin (tickAngle) * inner,
                    centre.y - std::cos (tickAngle) * inner,
                    centre.x + std::sin (tickAngle) * outer,
                    centre.y - std::cos (tickAngle) * outer,
                    1.0f);
    }

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - 1.0f, radius - 1.0f,
                         0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (edge.withAlpha (0.95f));
    g.strokePath (track, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    if (sliderPos > 0.001f)
    {
        juce::Path active;
        active.addCentredArc (centre.x, centre.y, radius - 1.0f, radius - 1.0f,
                              0.0f, rotaryStartAngle, angle, true);

        juce::ColourGradient gradient (accent.brighter (0.1f), bounds.getX(), bounds.getY(),
                                       cyan.withAlpha (enabled ? 0.9f : 0.25f),
                                       bounds.getRight(), bounds.getBottom(), false);
        g.setGradientFill (gradient);
        g.strokePath (active, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));

        const auto dotCentre = juce::Point<float> (centre.x + std::sin (angle) * (radius - 1.0f),
                                                   centre.y - std::cos (angle) * (radius - 1.0f));
        g.setColour (cyan.withAlpha (enabled ? 0.95f : 0.25f));
        g.fillEllipse (juce::Rectangle<float> (4.2f, 4.2f).withCentre (dotCentre));
    }

    const auto body = juce::Rectangle<float> (radius * 1.22f, radius * 1.22f).withCentre (centre);
    juce::ColourGradient bodyGradient (panelTop, body.getX(), body.getY(),
                                       backgroundLow, body.getRight(), body.getBottom(), false);
    g.setGradientFill (bodyGradient);
    g.fillEllipse (body);
    g.setColour (edgeBright.withAlpha (0.5f));
    g.drawEllipse (body.reduced (0.5f), 1.0f);

    // Radial highlight.
    g.setColour (juce::Colours::white.withAlpha (0.035f));
    g.fillEllipse (body.reduced (body.getWidth() * 0.18f).translated (0.0f, -body.getHeight() * 0.05f));

    const float pointerLength = radius * 0.52f;
    const juce::Point<float> tip (centre.x + std::sin (angle) * pointerLength,
                                  centre.y - std::cos (angle) * pointerLength);
    g.setColour (enabled ? text.withAlpha (0.82f) : faint);
    g.drawLine ({ centre, tip }, 1.7f);
    g.setColour (accent);
    g.fillEllipse (juce::Rectangle<float> (3.0f, 3.0f).withCentre (tip));
}

void Duplik8LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                               const juce::Colour& backgroundColour,
                                               bool highlighted, bool down)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    auto colour = backgroundColour;

    if (down)
        colour = colour.brighter (0.18f);
    else if (highlighted)
        colour = colour.brighter (0.08f);

    g.setColour (colour);
    g.fillRoundedRectangle (bounds, 3.0f);

    const bool on = button.getToggleState();
    const auto accent = button.findColour (juce::TextButton::buttonOnColourId);

    g.setColour (on ? accent.withAlpha (0.95f) : edge);
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

    if (on)
    {
        g.setColour (accent.withAlpha (0.14f));
        g.fillRoundedRectangle (bounds.reduced (1.0f), 2.5f);
        g.setColour (accent.withAlpha (0.9f));
        g.fillRoundedRectangle (bounds.getX() + 3.0f, bounds.getBottom() - 2.0f,
                                bounds.getWidth() - 6.0f, 1.4f, 1.0f);
    }

    if (button.getButtonText().isEmpty() == false && highlighted)
    {
        g.setColour (juce::Colours::white.withAlpha (0.03f));
        g.fillRoundedRectangle (bounds.reduced (1.0f), 2.5f);
    }
}

void Duplik8LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                           bool highlighted, bool down)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();

    g.setColour (on ? amber.withAlpha (0.14f) : panelDeep);
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (on ? amber.withAlpha (0.8f) : edge);
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

    auto inner = bounds.reduced (6.0f, 0.0f);
    auto led = inner.removeFromLeft (6.0f).withSizeKeepingCentre (5.0f, 5.0f);
    drawLed (g, led.getCentre(), 2.5f, amber, on);

    inner.removeFromLeft (4.0f);
    g.setFont (mono (8.5f, true));
    g.setColour (on ? text : (highlighted || down ? text : muted));
    g.drawText (button.getButtonText(), inner, juce::Justification::centredLeft);
}

void Duplik8LookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                       int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    g.setColour (panelDeep);
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (box.isEnabled() ? edge : edge.withAlpha (0.5f));
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);

    // Amber bar on the left edge.
    g.setColour (box.isEnabled() ? amber.withAlpha (0.75f) : faint.withAlpha (0.4f));
    g.fillRoundedRectangle (bounds.getX() + 1.0f, bounds.getY() + 2.0f, 1.5f,
                            bounds.getHeight() - 4.0f, 1.0f);

    const float arrowX = (float) width - 11.0f;
    const float arrowY = (float) height * 0.5f;
    juce::Path arrow;
    arrow.addTriangle (arrowX - 3.0f, arrowY - 2.0f, arrowX + 3.0f, arrowY - 2.0f, arrowX, arrowY + 2.5f);
    g.setColour (box.isEnabled() ? amber : faint);
    g.fillPath (arrow);
}

void Duplik8LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (10, 1, box.getWidth() - 24, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void Duplik8LookAndFeel::drawTabButton (juce::TabBarButton& button, juce::Graphics& g,
                                        bool isMouseOver, bool isMouseDown)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const bool on = button.isFrontTab();

    g.setColour (on ? amber.withAlpha (0.12f) : panelDeep);
    g.fillRoundedRectangle (bounds.reduced (1.0f), 3.0f);
    g.setColour (on ? amber.withAlpha (0.8f) : edge);
    g.drawRoundedRectangle (bounds.reduced (1.0f), 3.0f, 1.0f);
    g.setFont (mono (9.0f, true));
    g.setColour (on ? text : (isMouseOver || isMouseDown ? text : muted));
    g.drawText (button.getButtonText(), bounds, juce::Justification::centred);
}

int Duplik8LookAndFeel::getTabButtonBestWidth (juce::TabBarButton&, int)
{
    return 90;
}

juce::Font Duplik8LookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return mono (9.0f);
}

juce::Font Duplik8LookAndFeel::getPopupMenuFont()
{
    return mono (10.0f);
}

juce::Font Duplik8LookAndFeel::getTextButtonFont (juce::TextButton&, int)
{
    return mono (8.5f, true);
}

juce::Font Duplik8LookAndFeel::getLabelFont (juce::Label&)
{
    return mono (9.0f);
}

void Duplik8LookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&,
                                        int x, int y, int width, int height,
                                        bool isScrollbarVertical,
                                        int thumbStartPosition, int thumbSize,
                                        bool isMouseOver, bool isMouseDown)
{
    if (thumbSize <= 0)
        return;

    g.setColour (panelDeep);
    g.fillRoundedRectangle (juce::Rectangle<int> (x, y, width, height).toFloat(), 3.0f);

    const auto thumb = isScrollbarVertical
                           ? juce::Rectangle<int> (x + 2, thumbStartPosition, width - 4, thumbSize)
                           : juce::Rectangle<int> (thumbStartPosition, y + 2, thumbSize, height - 4);

    g.setColour ((isMouseOver || isMouseDown ? amber : edgeBright).withAlpha (0.65f));
    g.fillRoundedRectangle (thumb.toFloat(), 2.0f);
}

} // namespace duplik8
