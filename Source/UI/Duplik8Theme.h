#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "AcnaBrandTheme.h"

namespace duplik8::theme
{

//==============================================================================
// Charcoal chassis, bone-white type, electric amber, spectral cyan, violet mod.
inline  juce::Colour background    { 0xff08090b };
inline  juce::Colour backgroundLow { 0xff050607 };
inline  juce::Colour panel         { 0xff0e1013 };
inline  juce::Colour panelDeep     { 0xff0a0c0f };
inline  juce::Colour panelTop      { 0xff171a1f };
inline  juce::Colour edge          { 0xff252a31 };
inline  juce::Colour edgeBright    { 0xff3b424c };
inline  juce::Colour text          { 0xfff2eee3 };
inline  juce::Colour muted         { 0xff8d929a };
inline  juce::Colour faint         { 0xff4c525b };

inline const juce::Colour amber         { 0xffffb020 };
inline const juce::Colour amberBright   { 0xffffce6a };
inline const juce::Colour amberDeep     { 0xff7a4a00 };
inline const juce::Colour cyan          { 0xff3ad6e6 };
inline const juce::Colour cyanDeep      { 0xff0e6a75 };
inline const juce::Colour magenta       { 0xffc15cff };
inline const juce::Colour magentaDeep   { 0xff5c1f8a };
inline const juce::Colour red           { 0xffff5c6c };
inline const juce::Colour green         { 0xff58e39a };

//==============================================================================
inline juce::Font mono (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                          height, bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font sans (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions ("Segoe UI", height,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font display (float height)
{
    return juce::Font (juce::FontOptions ("Segoe UI Semibold", height, juce::Font::bold));
}

//==============================================================================
inline void drawBackground (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    juce::ColourGradient gradient (background, bounds.getX(), bounds.getY(),
                                   backgroundLow, bounds.getRight(), bounds.getBottom(), false);
    g.setGradientFill (gradient);
    g.fillAll();

    g.setColour (juce::Colour (0xff15181d).withAlpha (0.6f));

    for (float x = 0.0f; x < bounds.getWidth(); x += 32.0f)
        g.drawVerticalLine ((int) x, 0.0f, bounds.getHeight());

    for (float y = 0.0f; y < bounds.getHeight(); y += 32.0f)
        g.drawHorizontalLine ((int) y, 0.0f, bounds.getWidth());
}

//==============================================================================
inline void drawCornerBrackets (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour colour,
                                float length = 7.0f)
{
    const auto c = colour.withAlpha (0.75f);
    g.setColour (c);
    g.drawLine (bounds.getX(), bounds.getY(), bounds.getX() + length, bounds.getY(), 1.0f);
    g.drawLine (bounds.getX(), bounds.getY(), bounds.getX(), bounds.getY() + length, 1.0f);
    g.drawLine (bounds.getRight(), bounds.getY(), bounds.getRight() - length, bounds.getY(), 1.0f);
    g.drawLine (bounds.getRight(), bounds.getY(), bounds.getRight(), bounds.getY() + length, 1.0f);
    g.drawLine (bounds.getX(), bounds.getBottom(), bounds.getX() + length, bounds.getBottom(), 1.0f);
    g.drawLine (bounds.getX(), bounds.getBottom(), bounds.getX(), bounds.getBottom() - length, 1.0f);
    g.drawLine (bounds.getRight(), bounds.getBottom(), bounds.getRight() - length, bounds.getBottom(), 1.0f);
    g.drawLine (bounds.getRight(), bounds.getBottom(), bounds.getRight(), bounds.getBottom() - length, 1.0f);
}

//==============================================================================
inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour accent,
                       const juce::String& title, const juce::String& index = {})
{
    juce::ColourGradient gradient (panelTop, bounds.getX(), bounds.getY(),
                                   panelDeep, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (gradient);
    g.fillRoundedRectangle (bounds, 5.0f);

    g.setColour (edge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 5.0f, 1.0f);

    g.setColour (accent.withAlpha (0.9f));
    g.fillRoundedRectangle (bounds.getX() + 1.0f, bounds.getY() + 1.0f,
                            bounds.getWidth() - 2.0f, 1.5f, 1.0f);

    auto header = bounds.reduced (11.0f, 8.0f).removeFromTop (14.0f);

    if (index.isNotEmpty())
    {
        g.setFont (mono (8.5f, true));
        g.setColour (accent);
        g.drawText (index, header.removeFromLeft (24.0f), juce::Justification::centredLeft);
    }

    g.setFont (mono (9.0f, true));
    g.setColour (text.withAlpha (0.88f));
    g.drawText (title.toUpperCase(), header, juce::Justification::centredLeft);
}

//==============================================================================
/** The DUPLIK8 mark: two spectral circles forming an eight. */
inline void drawLogo (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    const auto radius = bounds.getHeight() * 0.24f;
    const auto centreA = juce::Point<float> (bounds.getCentreX() - radius * 0.85f, bounds.getCentreY());
    const auto centreB = juce::Point<float> (bounds.getCentreX() + radius * 0.85f, bounds.getCentreY());

    juce::Path ringA, ringB;

    for (float angle = 0.0f; angle < juce::MathConstants<float>::twoPi; angle += 0.08f)
    {
        const auto a = juce::Point<float> (centreA.x + std::cos (angle) * radius,
                                           centreA.y + std::sin (angle) * radius);
        const auto b = juce::Point<float> (centreB.x + std::cos (angle) * radius,
                                           centreB.y + std::sin (angle) * radius);

        if (angle <= 0.0f)
        {
            ringA.startNewSubPath (a);
            ringB.startNewSubPath (b);
        }
        else
        {
            ringA.lineTo (a);
            ringB.lineTo (b);
        }
    }

    ringA.closeSubPath();
    ringB.closeSubPath();

    g.setColour (amber.withAlpha (0.9f));
    g.strokePath (ringA, juce::PathStrokeType (1.5f));
    g.setColour (cyan.withAlpha (0.9f));
    g.strokePath (ringB, juce::PathStrokeType (1.5f));

    // Spectral cut lines through both rings.
    for (int line = 0; line < 5; ++line)
    {
        const auto y = bounds.getY() + bounds.getHeight() * (0.3f + 0.1f * (float) line);
        g.setColour (text.withAlpha (0.18f));
        g.drawLine (bounds.getX() + 2.0f, y, bounds.getRight() - 2.0f, y, 1.0f);
    }

    g.setColour (amberBright);
    g.fillEllipse (juce::Rectangle<float> (2.2f, 2.2f).withCentre (centreA));
    g.setColour (cyan);
    g.fillEllipse (juce::Rectangle<float> (2.2f, 2.2f).withCentre (centreB));
}

//==============================================================================
inline void drawChip (juce::Graphics& g, juce::Rectangle<float> bounds,
                      const juce::String& label, const juce::String& value,
                      juce::Colour accent)
{
    g.setColour (panelDeep.withAlpha (0.9f));
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);

    auto inner = bounds.reduced (7.0f, 2.0f);
    auto labelRow = inner.removeFromTop (inner.getHeight() * 0.42f);

    g.setFont (mono (6.8f, true));
    g.setColour (faint.brighter (0.3f));
    g.drawText (label, labelRow, juce::Justification::centredLeft);

    g.setFont (mono (9.5f, true));
    g.setColour (accent.withAlpha (0.95f));
    g.drawText (value, inner, juce::Justification::centredLeft);
}

//==============================================================================
inline void drawLed (juce::Graphics& g, juce::Point<float> centre, float radius,
                     juce::Colour colour, bool on)
{
    if (on)
    {
        g.setColour (colour.withAlpha (0.15f));
        g.fillEllipse (juce::Rectangle<float> (radius * 3.2f, radius * 3.2f).withCentre (centre));
    }

    g.setColour (on ? colour : faint.withAlpha (0.5f));
    g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre));
}

//==============================================================================
/** Shared dark panel with a technical header. */
class Panel : public juce::Component
{
public:
    Panel (juce::String panelTitle, juce::String panelIndex, juce::Colour panelAccent)
        : title (std::move (panelTitle)), index (std::move (panelIndex)), accent (panelAccent)
    {
    }

    void paint (juce::Graphics& g) override
    {
        drawPanel (g, getLocalBounds().toFloat().reduced (0.5f), accent, title, index);
    }

    juce::Rectangle<int> getContentBounds() const
    {
        return getLocalBounds().withTrimmedTop (28).reduced (10, 6);
    }

    void setTitle (juce::String newTitle)
    {
        title = std::move (newTitle);
        repaint();
    }

    void setAccent (juce::Colour newAccent)
    {
        accent = newAccent;
        repaint();
    }

    juce::Colour getAccent() const noexcept { return accent; }

protected:
    juce::String title;
    juce::String index;
    juce::Colour accent;
};


inline void refreshBrandPalette()
{
    const auto& p = acna::brandtheme::palette();
    background = p.background;
    backgroundLow = p.backgroundAlt;
    panel = p.surface;
    panelDeep = p.backgroundAlt;
    panelTop = p.surfaceAlt;
    edge = p.border;
    edgeBright = p.borderStrong;
    text = p.text;
    muted = p.textMuted;
    faint = p.textFaint;
}

inline struct BrandThemeInit
{
    BrandThemeInit()
    {
        acna::brandtheme::initProduct (acna::brandtheme::Product::Duplik8);
        refreshBrandPalette();
        acna::brandtheme::addListener ([] { refreshBrandPalette(); });
    }
} brandThemeInit;
} // namespace duplik8::theme

