#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace zygote::ui
{
/** Visual identity shared with ZYGOTE COMP: dark graphite, restrained metal, one accent colour per
    ZSIA module (imager cyan, repair green, shaper violet, doubler amber, voice doubler rose, motion
    yellow, integrity blue). Text colours keep at least ~7:1 contrast against the panels (WCAG AAA
    for body text). The module and meter colours can be switched to a colour-blind-safe palette
    (Okabe & Ito, "Color Universal Design", 2002, lightened for the dark background):
    applyPalette(). The values are process-wide (shared by every open editor). */
namespace colours
{
    inline juce::Colour background   { 0xff15171b };
    inline juce::Colour panel        { 0xff1d2026 };
    inline juce::Colour panelRaised  { 0xff252930 };
    inline juce::Colour panelEdge    { 0xff32373f };
    inline juce::Colour metalLight   { 0xffc9ced6 };
    inline juce::Colour metalDark    { 0xff4a5059 };
    inline juce::Colour textPrimary  { 0xffe8eaee };
    inline juce::Colour textSecondary{ 0xffa3aab5 };
    inline juce::Colour textMuted    { 0xff6f7782 };
    inline juce::Colour accent       { 0xff62c6e4 }; // main accent (imager)
    inline juce::Colour imager       { 0xff62c6e4 };
    inline juce::Colour repair       { 0xff5fd394 };
    inline juce::Colour shaper       { 0xffad86f5 };
    inline juce::Colour doubler      { 0xfff0aa3c };
    inline juce::Colour voice        { 0xffef7fa4 };
    inline juce::Colour motion       { 0xfff2d65e };
    inline juce::Colour integrity    { 0xff7aa2f7 };
    inline juce::Colour warning      { 0xffe8615a };
    inline juce::Colour meterLow     { 0xff4fbf8a };
    inline juce::Colour meterMid     { 0xffe2c24f };
    inline juce::Colour meterHigh    { 0xffe8615a };
} // namespace colours

/** Colour role of a control (resolved at paint time, so a palette switch recolours everything). */
enum class Role
{
    Imager,
    Repair,
    Shaper,
    Doubler,
    Voice,
    Motion,
    Integrity,
    Neutral
};

inline juce::Colour colourOf (Role r)
{
    switch (r)
    {
        case Role::Imager:    return colours::imager;
        case Role::Repair:    return colours::repair;
        case Role::Shaper:    return colours::shaper;
        case Role::Doubler:   return colours::doubler;
        case Role::Voice:     return colours::voice;
        case Role::Motion:    return colours::motion;
        case Role::Integrity: return colours::integrity;
        case Role::Neutral:   break;
    }
    return colours::metalLight;
}

inline bool& colourBlindPaletteFlag()
{
    static bool flag = false;
    return flag;
}

inline bool isColourBlindPalette() { return colourBlindPaletteFlag(); }

/** Standard palette, or the colour-blind-safe one (Okabe-Ito hues; meters blue / yellow / vermilion). */
inline void applyPalette (bool colourBlind)
{
    colourBlindPaletteFlag() = colourBlind;
    using namespace colours;
    if (colourBlind)
    {
        imager = juce::Colour (0xff56b4e9);
        repair = juce::Colour (0xff2ab38a);
        shaper = juce::Colour (0xffd88ab6);
        doubler = juce::Colour (0xffe69f00);
        voice = juce::Colour (0xffcc79a7);
        motion = juce::Colour (0xfff0e442);
        integrity = juce::Colour (0xff5a8fd8);
        warning = juce::Colour (0xffe0702a);
        meterLow = juce::Colour (0xff4a9ad8);
        meterMid = juce::Colour (0xfff0e442);
        meterHigh = juce::Colour (0xffe0702a);
    }
    else
    {
        imager = juce::Colour (0xff62c6e4);
        repair = juce::Colour (0xff5fd394);
        shaper = juce::Colour (0xffad86f5);
        doubler = juce::Colour (0xfff0aa3c);
        voice = juce::Colour (0xffef7fa4);
        motion = juce::Colour (0xfff2d65e);
        integrity = juce::Colour (0xff7aa2f7);
        warning = juce::Colour (0xffe8615a);
        meterLow = juce::Colour (0xff4fbf8a);
        meterMid = juce::Colour (0xffe2c24f);
        meterHigh = juce::Colour (0xffe8615a);
    }
    accent = imager;
}

inline juce::Font font (float height, bool bold = false)
{
    return juce::Font (juce::FontOptions ("Segoe UI", height, bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::Font displayFont (float height)
{
    return juce::Font (juce::FontOptions ("Segoe UI Semibold", height, juce::Font::plain)).withExtraKerningFactor (0.06f);
}

/** Draws a recessed panel with a soft top highlight. */
inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float corner = 8.0f)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, corner);
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.035f), r.getX(), r.getY(),
                                juce::Colours::transparentWhite, r.getX(), r.getY() + r.getHeight() * 0.35f, false);
    g.setGradientFill (sheen);
    g.fillRoundedRectangle (r, corner);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
}

inline float gainToDb (float g) { return g > 1.0e-6f ? 20.0f * std::log10 (g) : -120.0f; }

} // namespace zygote::ui
