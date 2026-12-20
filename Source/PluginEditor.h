#pragma once
#include <random>
#include <map>
#include <algorithm>
#include <complex>
#include "PluginProcessor.h"
#include "Updater.h"
#include <map>
#include <array>
#include <functional>
#include <BinaryData.h>

namespace ui
{
inline juce::Typeface::Ptr typeface(bool bold)
{
    static juce::Typeface::Ptr& sb = *new juce::Typeface::Ptr(juce::Typeface::createSystemTypefaceFor(BinaryData::ManropeSemiBold_ttf, (size_t) BinaryData::ManropeSemiBold_ttfSize));
    static juce::Typeface::Ptr& rg = *new juce::Typeface::Ptr(juce::Typeface::createSystemTypefaceFor(BinaryData::ManropeMedium_ttf, (size_t) BinaryData::ManropeMedium_ttfSize));
    return bold ? sb : rg;
}
// Manrope (UI font): sized so labels keep their width; JetBrains Mono for every value read-out
inline float uiScale = 1.f;                                // window width / design width, set by the editor
inline juce::Font F(float h, bool bold = false) { return juce::Font(juce::FontOptions(typeface(bold)).withHeight(h * 0.92f)); }
inline juce::Font M(float h)
{
    static juce::Typeface::Ptr& mo = *new juce::Typeface::Ptr(juce::Typeface::createSystemTypefaceFor(BinaryData::JetBrainsMonoMedium_ttf, (size_t) BinaryData::JetBrainsMonoMedium_ttfSize));
    return juce::Font(juce::FontOptions(mo).withHeight(h * 0.9f));
}
// Sancreek: logo and section titles only
inline juce::Font D(float h)
{
    static juce::Typeface::Ptr& d = *new juce::Typeface::Ptr(juce::Typeface::createSystemTypefaceFor(BinaryData::SancreekRegular_ttf, (size_t) BinaryData::SancreekRegular_ttfSize));
    return juce::Font(juce::FontOptions(d).withHeight(h));
}

// sentence case for all-caps interface strings (acronyms and tokens with digits stay as they are)
inline juce::String sc(const juce::String& t)
{
    if (t != t.toUpperCase() || t == t.toLowerCase()) return t;
    static const juce::StringArray keep { "LFO", "FX", "A", "B", "PW", "PWA", "PWB", "KBD", "MIDI", "BPM", "XY", "OD", "ADSR", "RND", "USER", "A/B" };
    juce::StringArray w; w.addTokens(t, " ", "");
    for (int i = 0; i < w.size(); ++i)
    {
        auto& x = w.getReference(i); int letters = 0;
        for (auto ch : x) if (juce::CharacterFunctions::isLetter(ch)) ++letters;
        if (letters < 2 || x.containsAnyOf("0123456789") || keep.contains(x)) continue;
        if (x.contains("/"))
        {
            juce::StringArray pp; pp.addTokens(x, "/", "");
            for (auto& q : pp) if (q.length() > 1 && !keep.contains(q)) q = q.toLowerCase();
            x = pp.joinIntoString("/");
            continue;
        }
        x = x.toLowerCase();
        if (i == 0) x = x.substring(0, 1).toUpperCase() + x.substring(1);
    }
    return w.joinIntoString(" ");
}
template <class... A> inline void dt(juce::Graphics& g, const juce::String& t, A&&... a) { g.drawText(sc(t), std::forward<A>(a)...); }
// Rodeo palette: dusk desert, white text
static const juce::Colour ink { 0xffffffff };            // all text
static const juce::Colour led { 0xffff6a3d };            // lit LEDs
static const juce::Colour accent { 0xffd8693a };         // rust
static const juce::Colour sand { 0xffe6c08a };
static const juce::Colour sage { 0xff86a98f };
static const juce::Colour turq { 0xff55b4a8 };
static const juce::Colour lcd { 0xff0e0908 };
static const juce::Colour hair { 0x2ee6c08a };           // sand hairline
inline juce::Colour lcd_() { return lcd; }
inline juce::Colour hairc() { return juce::Colour(0x55e6c08a); }

// one look for everything that is not a custom-drawn control: Inter everywhere (buttons, menus, dialogs), pill buttons, dark popups
struct OutfitLNF : juce::LookAndFeel_V4
{
    OutfitLNF()
    {
        setDefaultSansSerifTypeface(typeface(true));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff1a120e));
        setColour(juce::PopupMenu::textColourId, juce::Colour(0xffffffff));
        setColour(juce::PopupMenu::headerTextColourId, juce::Colour(0x99ffffff));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xffd8693a));
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::AlertWindow::backgroundColourId, juce::Colour(0xff1a120e));
        setColour(juce::AlertWindow::textColourId, juce::Colour(0xffffffff));
        setColour(juce::AlertWindow::outlineColourId, juce::Colour(0xff4a3a30));
        setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff0e0908));
        setColour(juce::TextEditor::textColourId, juce::Colour(0xffffffff));
        setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff4a3a30));
        setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xffd8693a));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff2c211b));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xffffffff));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff4a3a30));
        setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff6f4ef));
        setColour(juce::TextButton::textColourOnId, juce::Colour(0xfff6f4ef));
    }
    juce::Font getTextButtonFont(juce::TextButton&, int h) override { return F(juce::jlimit(10.f, 16.f, (float) h * 0.6f), true); }
    juce::Font getPopupMenuFont() override { return F(14.f, true); }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return F(13.f, true); }
    juce::Font getLabelFont(juce::Label&) override { return F(12.f, true); }
    juce::Font getAlertWindowTitleFont() override { return F(17.f, true); }
    juce::Font getAlertWindowMessageFont() override { return F(13.f); }
    juce::Font getAlertWindowFont() override { return F(13.f, true); }
    juce::Font getSliderPopupFont(juce::Slider&) override { return F(12.f, true); }
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& bg, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced(0.5f);
        const float rad = r.getHeight() * 0.5f;
        auto c = bg.withMultipliedAlpha(b.isEnabled() ? 1.f : 0.5f);
        if (down) c = c.darker(0.2f); else if (over) c = c.brighter(0.10f);
        g.setColour(c); g.fillRoundedRectangle(r, rad);
        g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.10f), r.getX(), r.getY(), juce::Colours::white.withAlpha(0.f), r.getX(), r.getBottom(), false)); g.fillRoundedRectangle(r, rad);
        g.setColour(juce::Colours::white.withAlpha(over ? 0.26f : 0.14f)); g.drawRoundedRectangle(r, rad, 1.f);
    }
    // flat popup: graphite surface, sand hairline, quiet highlight, small rust dot for the current choice, sentence case
    void drawPopupMenuBackground(juce::Graphics& g, int w, int h) override
    {
        g.fillAll(juce::Colour(0xff1d1816));
        g.setColour(juce::Colour(0x40e6c08a)); g.drawRect(0, 0, w, h, 1);
    }
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                           bool hasSubMenu, const juce::String& text, const juce::String& shortcut, const juce::Drawable*, const juce::Colour* textCol) override
    {
        if (isSeparator)
        {
            g.setColour(juce::Colour(0x26e6c08a)); g.fillRect(area.reduced(10, 0).withHeight(1).withY(area.getCentreY()));
            return;
        }
        auto r = area.reduced(4, 1);
        if (isHighlighted && isActive) { g.setColour(juce::Colours::white.withAlpha(0.09f)); g.fillRoundedRectangle(r.toFloat(), 5.f); }
        auto c = textCol != nullptr ? *textCol : juce::Colours::white;
        g.setColour(isActive ? c : c.withAlpha(0.4f));
        g.setFont(getPopupMenuFont());
        auto tr = r.reduced(18, 0);
        if (isTicked) { g.setColour(juce::Colour(0xffd8693a)); g.fillEllipse((float) r.getX() + 6.f, (float) r.getCentreY() - 3.f, 6.f, 6.f); g.setColour(isActive ? c : c.withAlpha(0.4f)); }
        g.drawText(sc(text), tr, juce::Justification::centredLeft, true);
        if (shortcut.isNotEmpty()) { g.setColour(c.withAlpha(0.5f)); g.drawText(shortcut, tr, juce::Justification::centredRight, true); }
        if (hasSubMenu) { juce::Path a; const float x = (float) r.getRight() - 12.f, y = (float) r.getCentreY(); a.addTriangle(x, y - 4.f, x, y + 4.f, x + 4.f, y); g.setColour(c.withAlpha(0.6f)); g.fillPath(a); }
    }
    void drawPopupMenuSectionHeader(juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name) override
    {
        g.setColour(juce::Colour(0xffe6c08a).withAlpha(0.7f));
        g.setFont(F(12.f, true));
        g.drawText(sc(name), area.reduced(14, 0).withTrimmedTop(4), juce::Justification::centredLeft, true);
    }
};
inline OutfitLNF& sharedLnf() { static auto* l = new OutfitLNF(); return *l; }


// ---- v28: iOS-style switch (pill track, white thumb) with a short slide animation ----
inline float animTo(std::map<const juce::Component*, float>& m, const juce::Component* k, float target, juce::Component& repaintMe)
{
    auto it = m.find(k);
    float v = it == m.end() ? target : it->second;
    if (std::fabs(v - target) > 0.001f)
    {
        v += (target - v) * 0.38f; if (std::fabs(v - target) < 0.02f) v = target;
        juce::Component::SafePointer<juce::Component> sp(&repaintMe);
        juce::Timer::callAfterDelay(16, [sp] { if (sp != nullptr) sp->repaint(); });
    }
    m[k] = v;
    return v;
}
inline void appleSwitch(juce::Graphics& g, juce::Rectangle<float> track, float t, bool over, juce::Colour onCol = juce::Colour(0xffd8693a))
{
    const float h = track.getHeight(), rad = h * 0.5f;
    auto off = juce::Colour(0xff35302d);
    g.setColour(juce::Colours::black.withAlpha(0.30f)); g.fillRoundedRectangle(track.translated(0.f, h * 0.06f), rad);
    g.setColour(off.interpolatedWith(onCol, t)); g.fillRoundedRectangle(track, rad);
    g.setGradientFill(juce::ColourGradient(juce::Colours::black.withAlpha(0.30f), track.getX(), track.getY(), juce::Colours::black.withAlpha(0.f), track.getX(), track.getY() + h * 0.55f, false));
    g.fillRoundedRectangle(track, rad);
    g.setColour(juce::Colours::white.withAlpha(over ? 0.28f : 0.14f)); g.drawRoundedRectangle(track.reduced(0.5f), rad, 1.f);
    const float d = h - h * 0.16f;
    const float tx = track.getX() + h * 0.08f + t * (track.getWidth() - d - h * 0.16f);
    auto th = juce::Rectangle<float>(tx, track.getY() + h * 0.08f, d, d);
    g.setColour(juce::Colours::black.withAlpha(0.35f)); g.fillEllipse(th.translated(0.f, h * 0.09f));
    g.setGradientFill(juce::ColourGradient(juce::Colours::white, th.getX(), th.getY(), juce::Colour(0xffddd7cf), th.getX(), th.getBottom(), false));
    g.fillEllipse(th);
    g.setColour(juce::Colours::black.withAlpha(0.12f)); g.drawEllipse(th.reduced(0.4f), 0.8f);
}

// ---- v27: rendered hardware controls (soft shadow, bevelled skirt, knurl, lit cap, printed scale) ----
inline void realKnob(juce::Graphics& g, juce::Point<float> c, float d, float vp, int look, juce::Colour mark, float sc)
{
    using juce::Colour; using juce::ColourGradient; using juce::Rectangle;
    const float R = d * 0.5f, pi = juce::MathConstants<float>::pi;
    const float a0 = pi * 1.2f, a1 = pi * 2.8f;
    // printed scale
    g.setColour(juce::Colours::white.withAlpha(look == 1 ? 0.34f : 0.26f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 10.f, r1 = R + 2.4f * sc, r2 = R + (i % 5 == 0 ? 4.8f : 3.6f) * sc;
        g.drawLine(c.x + std::sin(a) * r1, c.y - std::cos(a) * r1, c.x + std::sin(a) * r2, c.y - std::cos(a) * r2, 0.9f * sc);
    }
    // soft contact shadow
    for (int i = 0; i < 6; ++i)
    {
        g.setColour(juce::Colours::black.withAlpha(0.11f));
        g.fillEllipse(Rectangle<float>(d + (float) i * 1.5f * sc, d + (float) i * 1.5f * sc).withCentre({ c.x, c.y + (1.6f + (float) i * 0.7f) * sc }));
    }
    auto sk = Rectangle<float>(d, d).withCentre(c);
    const Colour top = look == 1 ? Colour(0xff4b4b50) : Colour(0xfff3e6c8), bot = look == 1 ? Colour(0xff08080a) : Colour(0xff7d6a45);
    g.setGradientFill(ColourGradient(top, sk.getX(), sk.getY(), bot, sk.getX(), sk.getBottom(), false));
    g.fillEllipse(sk);
    // knurl
    for (int i = 0; i < 40; ++i)
    {
        const float a = (float) i / 40.f * juce::MathConstants<float>::twoPi, r1 = R * 0.90f, r2 = R * 0.985f;
        g.setColour((i % 2 ? juce::Colours::black : juce::Colours::white).withAlpha(look == 1 ? 0.16f : 0.12f));
        g.drawLine(c.x + std::sin(a) * r1, c.y - std::cos(a) * r1, c.x + std::sin(a) * r2, c.y - std::cos(a) * r2, 0.8f * sc);
    }
    auto cap = sk.reduced(d * 0.11f);
    g.setGradientFill(ColourGradient(look == 1 ? Colour(0xff35353a) : Colour(0xfffff6dc), cap.getX(), cap.getY(), look == 1 ? Colour(0xff0e0e10) : Colour(0xffa88f58), cap.getX(), cap.getBottom(), false));
    g.fillEllipse(cap);
    auto face = cap.reduced(d * 0.05f);
    g.setGradientFill(ColourGradient(look == 1 ? Colour(0xff303034) : Colour(0xfffff9e8), face.getX() + face.getWidth() * 0.32f, face.getY() + face.getHeight() * 0.22f,
                                     look == 1 ? Colour(0xff0b0b0d) : Colour(0xffc5aa72), face.getRight(), face.getBottom(), true));
    g.fillEllipse(face);
    // rim light on the upper edge
    juce::Path rim; rim.addCentredArc(c.x, c.y, cap.getWidth() * 0.5f - 0.4f * sc, cap.getHeight() * 0.5f - 0.4f * sc, 0.f, -2.5f, -0.65f, true);
    g.setColour(juce::Colours::white.withAlpha(look == 1 ? 0.30f : 0.65f)); g.strokePath(rim, juce::PathStrokeType(0.9f * sc));
    // pointer
    const float p0 = d * 0.10f, p1 = d * 0.40f;
    const juce::Point<float> a { c.x + std::sin(vp) * p0, c.y - std::cos(vp) * p0 }, b { c.x + std::sin(vp) * p1, c.y - std::cos(vp) * p1 };
    if (look == 1) { g.setColour(mark.withAlpha(0.28f)); g.drawLine(a.x, a.y, b.x, b.y, 4.2f * sc); }
    g.setColour(look == 1 ? mark : Colour(0xff2a2016));
    g.drawLine(a.x, a.y, b.x, b.y, 2.3f * sc);
}

struct PanelLNF : OutfitLNF
{
    juce::Colour arc { 0xffd8693a };
    juce::Colour cap { 0xfff6f4ef }, tick { 0xffd8693a };      // tick = colour of the value arc
    float scale = 1.f;
    int look = 0;                       // 0 flat, 1 black rubber (pedals), 2 champagne metal (FX units)
    PanelLNF() { setColour(juce::ToggleButton::textColourId, juce::Colours::white); }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& sl) override
    {
        auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h);
        // primary controls read bigger, trims smaller
        const auto nm = sl.getName();
        const float sz = (nm == "f_cut") ? 0.84f : (nm == "m_vol" || nm == "s_morph") ? 0.94f
                       : (nm == "f_kbd" || nm == "l_delay" || nm == "m_drift" || nm == "m_tune" || nm == "s_tune") ? 0.68f : 0.78f;
        if (look != 0)
        {
            const float dd = juce::jmin(b.getWidth(), b.getHeight()) * (look == 1 ? 0.80f : 0.74f);
            realKnob(g, b.getCentre(), dd, a0 + pos * (a1 - a0), look, look == 1 ? tick : juce::Colour(0xff2a2016), scale);
            return;
        }
        const float d = juce::jmin(b.getWidth(), b.getHeight()) * sz;
        auto c = b.getCentre();
        auto r = juce::Rectangle<float>(d, d).withCentre(c);
        // modern flat knob: dark disc, thin track, accent value arc, white pointer
        const float tr = d * 0.5f + 3.6f * scale;
        const float vp = a0 + pos * (a1 - a0);
        {
            juce::Path tk; tk.addCentredArc(c.x, c.y, tr, tr, 0.f, a0, a1, true);
            g.setColour(juce::Colours::white.withAlpha(0.14f)); g.strokePath(tk, juce::PathStrokeType(1.6f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            if (pos > 0.004f)
            {
                juce::Path va; va.addCentredArc(c.x, c.y, tr, tr, 0.f, a0, vp, true);
                g.setColour(tick); g.strokePath(va, juce::PathStrokeType(2.2f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }
        g.setColour(juce::Colours::black.withAlpha(0.35f)); g.fillEllipse(r.translated(0.f, 1.4f * scale));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2d2622), r.getX(), r.getY(), juce::Colour(0xff130e0c), r.getX(), r.getBottom(), false));
        g.fillEllipse(r);
        g.setColour(juce::Colours::white.withAlpha(0.16f)); g.drawEllipse(r.reduced(0.4f * scale), 0.9f * scale);
        const float p0 = d * 0.20f, p1 = d * 0.42f;
        g.setColour(juce::Colours::white);
        g.drawLine(c.x + std::sin(vp) * p0, c.y - std::cos(vp) * p0, c.x + std::sin(vp) * p1, c.y - std::cos(vp) * p1, 2.2f * scale);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        if (look == 1)
        {   // chrome toggle switch: base ring + tilted lever, label to the right
            const float bd = juce::jmin(r.getHeight() * 0.62f, 13.f * scale);
            auto bc = juce::Point<float>(r.getX() + bd * 0.6f, r.getCentreY());
            g.setColour(juce::Colours::black.withAlpha(0.35f)); g.fillEllipse(juce::Rectangle<float>(bd, bd).withCentre(bc + juce::Point<float>(0.f, 1.5f * scale)));
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe6e6e8), bc.x, bc.y - bd * 0.5f, juce::Colour(0xff505056), bc.x, bc.y + bd * 0.5f, false));
            g.fillEllipse(juce::Rectangle<float>(bd, bd).withCentre(bc));
            g.setColour(juce::Colour(0xff17171a)); g.fillEllipse(juce::Rectangle<float>(bd * 0.62f, bd * 0.62f).withCentre(bc));
            const bool on2 = b.getToggleState();
            const float ang = on2 ? 0.55f : -0.55f, len = bd * 1.5f;
            const juce::Point<float> tip { bc.x + std::sin(ang) * len, bc.y - std::cos(ang) * len };
            g.setColour(juce::Colours::black.withAlpha(0.4f)); g.drawLine(bc.x, bc.y + 1.2f * scale, tip.x, tip.y + 1.2f * scale, 3.4f * scale);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff4f4f6), bc.x - 2.f * scale, bc.y, juce::Colour(0xff6a6a70), bc.x + 2.f * scale, bc.y, false));
            g.drawLine(bc.x, bc.y, tip.x, tip.y, 3.0f * scale);
            g.setColour(juce::Colours::white.withAlpha(0.85f)); g.fillEllipse(juce::Rectangle<float>(3.6f * scale, 3.6f * scale).withCentre(tip));
            g.setColour(b.findColour(juce::ToggleButton::textColourId).withAlpha(on2 ? 1.f : 0.8f));
            g.setFont(F(r.getHeight() * 0.46f, true));
            ui::dt(g, b.getButtonText(), r.withTrimmedLeft(bd * 2.1f), juce::Justification::centredLeft, false);
            return;
        }
        const bool on = b.getToggleState();
        const float th = juce::jmin(r.getHeight() * 0.78f, 15.f * scale), tw = th * 1.8f;
        auto tr = juce::Rectangle<float>(tw, th).withCentre({ r.getX() + tw * 0.5f + 1.f, r.getCentreY() });
        const float t = animTo(anim, &b, on ? 1.f : 0.f, b);
        appleSwitch(g, tr, t, b.isMouseOver());
        g.setColour(b.findColour(juce::ToggleButton::textColourId).withAlpha(on ? 1.f : 0.8f));
        g.setFont(F(r.getHeight() * 0.78f, true));
        ui::dt(g, b.getButtonText(), r.withTrimmedLeft(tw + 5.f * scale), juce::Justification::centredLeft, false);
    }
    std::map<const juce::Component*, float> anim;

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s) override
    {
        auto r = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h);
        auto tr = r.withSizeKeepingCentre(5.f * scale, r.getHeight());
        g.setColour(juce::Colours::black.withAlpha(0.45f)); g.fillRoundedRectangle(tr, 2.5f * scale);
        g.setColour(juce::Colours::white.withAlpha(0.12f)); g.drawRoundedRectangle(tr, 2.5f * scale, 1.f);
        const float mid = r.getCentreY();
        g.setColour(accent.withAlpha(0.85f));
        g.fillRoundedRectangle(tr.getX(), juce::jmin(pos, mid), tr.getWidth(), std::fabs(pos - mid), 2.f * scale);
        auto th = juce::Rectangle<float>(r.getWidth(), 9.f * scale).withCentre({ r.getCentreX(), pos });
        g.setColour(juce::Colours::black.withAlpha(0.4f)); g.fillRoundedRectangle(th.translated(0, 1.f * scale), 3.f * scale);
        g.setColour(juce::Colours::white); g.fillRoundedRectangle(th, 3.f * scale);
        juce::ignoreUnused(s);
    }
};

class PanelButton : public juce::Button
{
public:
    PanelButton(const juce::String& text, bool hasLed, bool orange = false) : juce::Button(text), led(hasLed), orng(orange) {}
    std::function<bool()> lit;
    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.f);
        const float rad = r.getHeight() * 0.5f;
        juce::Colour base = orng ? accent : juce::Colours::white.withAlpha(0.09f);
        if (down) base = base.darker(0.25f); else if (over) base = orng ? base.brighter(0.12f) : juce::Colours::white.withAlpha(0.16f);
        g.setColour(base); g.fillRoundedRectangle(r, rad);
        g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.10f), r.getX(), r.getY(), juce::Colours::white.withAlpha(0.f), r.getX(), r.getBottom(), false)); g.fillRoundedRectangle(r, rad);
        g.setColour(juce::Colours::white.withAlpha(over ? 0.30f : 0.16f)); g.drawRoundedRectangle(r, rad, 1.f);
        const float h = r.getHeight();
        if (led)
        {
            const bool on = lit && lit();
            auto lr = juce::Rectangle<float>(h * 0.2f, h * 0.2f).withCentre({ r.getCentreX(), r.getY() + h * 0.24f });
            if (on) { g.setColour(led_.withAlpha(0.35f)); g.fillEllipse(lr.expanded(h * 0.1f)); }
            g.setColour(on ? led_ : juce::Colours::white.withAlpha(0.18f));
            g.fillEllipse(lr);
        }
        g.setColour(juce::Colours::white);
        g.setFont(F(h * (led ? 0.44f : 0.6f), true));
        ui::dt(g, getButtonText(), r.withTrimmedTop(led ? h * 0.38f : 0.f), juce::Justification::centred, false);
    }
private:
    bool led, orng;
    juce::Colour led_ { 0xffff6a3d };
};

class Knob : public juce::Component
{
public:
    Knob(juce::AudioProcessorValueTreeState& a, const juce::String& id, const juce::String& text) : label(text)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        slider.setRange(0.0, 1.0);
        slider.setName(id);
        slider.setScrollWheelEnabled(false);
        addAndMakeVisible(slider);
        att = std::make_unique<juce::SliderParameterAttachment>(*a.getParameter(id), slider, nullptr);
        slider.setDoubleClickReturnValue(true, (double) a.getParameter(id)->getDefaultValue());
        par = a.getParameter(id);
        slider.onDragEnd = [this] { snapNow(); };
        slider.onValueChange = [this] { if (hover || dragging) repaint(); };
        slider.addMouseListener(this, false);
    }
    void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu() && onContext) onContext(*this); else { dragging = true; repaint(); } }
    void mouseUp(const juce::MouseEvent&) override { dragging = false; repaint(); }
    void mouseEnter(const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { hover = false; repaint(); }
    juce::String valueText() const
    {
        const float v = par->getValue(); const auto id = slider.getName();
        if (id == "f_cut") { const float hz = 20.f * std::pow(2.f, v * 10.f); return hz >= 1000.f ? juce::String(hz / 1000.f, 1) + " kHz" : juce::String(juce::roundToInt(hz)) + " Hz"; }
        if (id == "m_tune") { const int st = juce::roundToInt((v - 0.5f) * 24.f); return (st > 0 ? "+" : "") + juce::String(st) + " st"; }
        if (id == "s_tune") { const int st = juce::roundToInt((v - 0.5f) * 48.f); return (st > 0 ? "+" : "") + juce::String(st) + " st"; }
        return juce::String(juce::roundToInt(v * 100.f)) + " %";
    }
    // Snap to evenly spaced markers (steps = number of intervals over the full range) when the mouse is
    // released within `reach` of a marker (fraction of one interval). centreOnly: just the 0.5 marker, reach is a fraction of the range.
    void setSnap(int steps, float reach = 0.34f, std::function<bool()> en = nullptr) { snapSteps = steps; snapReach = reach; snapEnabled = std::move(en); }
    // hard steps while dragging (e.g. semitones): the knob only ever sits on a marker
    void setStepped(int steps) { slider.setRange(0.0, 1.0, 1.0 / (double) steps); }
    void setSnapCentre(float reach = 0.04f) { snapSteps = 2; snapReach = reach * 2.f; centreOnly = true; }
    void snapNow()
    {
        if (snapSteps <= 0 || par == nullptr || (snapEnabled && ! snapEnabled())) return;
        const float v = par->getValue();
        const float pos = v * (float) snapSteps;
        float tgt = std::round(pos);
        if (centreOnly) tgt = 1.f;
        if (std::fabs(pos - tgt) > snapReach) return;
        const float nv = juce::jlimit(0.f, 1.f, tgt / (float) snapSteps);
        if (std::fabs(nv - v) < 1e-6f) return;
        par->beginChangeGesture(); par->setValueNotifyingHost(nv); par->endChangeGesture();
    }
    void resized() override { slider.setBounds(getLocalBounds().removeFromTop((int) (getHeight() * 0.72f))); }
    void paint(juce::Graphics& g) override
    {
        auto lab = getLocalBounds().removeFromBottom((int) (getHeight() * 0.27f));
        if ((hover || dragging) && par != nullptr)
        {   // value read-out in mono, like a hardware display
            const auto t = valueText();
            auto f = M(getHeight() * 0.2f);
            const float tw = juce::GlyphArrangement::getStringWidth(f, t) + 14.f;
            auto pill = lab.toFloat().withSizeKeepingCentre(juce::jmin((float) getWidth() - 2.f, tw), lab.getHeight() * 0.86f);
            g.setColour(juce::Colour(0xff0e0b0a).withAlpha(0.96f)); g.fillRoundedRectangle(pill, pill.getHeight() * 0.5f);
            g.setColour(juce::Colours::white.withAlpha(0.16f)); g.drawRoundedRectangle(pill.reduced(0.5f), pill.getHeight() * 0.5f, 1.f);
            g.setColour(juce::Colour(0xfff4d9b6)); g.setFont(f);
            g.drawText(t, pill, juce::Justification::centred, false);
        }
        else if (caps)
        {
            g.setColour(textCol.withAlpha(0.9f));
            g.setFont(F(getHeight() * 0.225f, true).withExtraKerningFactor(0.05f));
            g.drawText(label.toUpperCase(), lab, juce::Justification::centred, false);
        }
        else
        {
            g.setColour(textCol);
            g.setFont(F(getHeight() * 0.215f, true));
            ui::dt(g, label, lab, juce::Justification::centred, false);
        }
        if (learning || ccNum >= 0)
        {
            g.setColour(juce::Colour(0xffd8693a)); g.setFont(F(getHeight() * 0.12f, true));
            ui::dt(g, learning ? juce::String("...") : "CC" + juce::String(ccNum), getLocalBounds().removeFromTop((int) (getHeight() * 0.16f)).removeFromRight(getWidth() / 2 + 6), juce::Justification::centredRight, false);
        }
    }
    void setLabel(const juce::String& t) { label = t; repaint(); }
    std::function<void(Knob&)> onContext;                 // right-click (MIDI learn menu)
    void setLearn(bool on, int cc) { learning = on; ccNum = cc; repaint(); }
    juce::String paramId() const { return slider.getName(); }
    juce::Colour textCol = ink;
    bool caps = false;                                    // hardware silk-screen labels
    juce::Slider slider;
private:
    bool hover = false, dragging = false;
    juce::RangedAudioParameter* par = nullptr;
    int snapSteps = 0; float snapReach = 0.34f; bool centreOnly = false; std::function<bool()> snapEnabled;
    juce::String label; bool learning = false; int ccNum = -1;
    std::unique_ptr<juce::SliderParameterAttachment> att;
};

class LedToggle : public juce::ToggleButton
{
public:
    LedToggle(juce::AudioProcessorValueTreeState& a, const juce::String& id, const juce::String& text) : juce::ToggleButton(text)
    {
        att = std::make_unique<juce::ButtonParameterAttachment>(*a.getParameter(id), *this);
    }
private:
    std::unique_ptr<juce::ButtonParameterAttachment> att;
};

class ChoiceStrip : public juce::Component
{
public:
    ChoiceStrip(juce::AudioProcessorValueTreeState& a, const juce::String& id, juce::StringArray opts, juce::Colour bgc = juce::Colour(0x22000000), juce::Colour txt = ink)
        : param(*a.getParameter(id)), options(std::move(opts)), bg(bgc), tc(txt)
    {
        att = std::make_unique<juce::ParameterAttachment>(param, [this](float v) { cur = (int) std::round(v); repaint(); });
        att->sendInitialUpdate();
    }
    void setOptions(juce::StringArray o) { options = std::move(o); setVisible(options.size() > 0); repaint(); }
    void paint(juce::Graphics& g) override
    {
        if (options.isEmpty()) return;
        auto r = getLocalBounds().toFloat();
        const float cw = r.getWidth() / (float) options.size();
        const float rr = r.getHeight() * 0.5f;
        g.setColour(juce::Colours::black.withAlpha(0.40f)); g.fillRoundedRectangle(r, rr);
        g.setGradientFill(juce::ColourGradient(juce::Colours::black.withAlpha(0.28f), r.getX(), r.getY(), juce::Colours::black.withAlpha(0.f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, rr);
        g.setColour(juce::Colours::white.withAlpha(0.10f)); g.drawRoundedRectangle(r.reduced(0.5f), rr, 1.f);
        for (int i = 0; i < options.size(); ++i)
        {
            auto cell = juce::Rectangle<float>(r.getX() + cw * (float) i, r.getY(), cw, r.getHeight()).reduced(1.6f);
            if (i == cur)
            {
                g.setColour(juce::Colours::black.withAlpha(0.35f)); g.fillRoundedRectangle(cell.translated(0.f, 1.2f), cell.getHeight() * 0.5f);
                g.setGradientFill(juce::ColourGradient(juce::Colour(0xfffbf7f0), cell.getX(), cell.getY(), juce::Colour(0xffddd5c8), cell.getX(), cell.getBottom(), false));
                g.fillRoundedRectangle(cell, cell.getHeight() * 0.5f);
            }
            g.setColour(i == cur ? juce::Colour(0xff241d19) : tc.withAlpha(0.78f));
            g.setFont(F(r.getHeight() * 0.7f, true));
            ui::dt(g, options[i], cell, juce::Justification::centred, false);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (options.isEmpty()) return;
        const int i = juce::jlimit(0, options.size() - 1, (int) (e.position.x / ((float) getWidth() / (float) options.size())));
        att->setValueAsCompleteGesture((float) i);
    }
    juce::Colour selFill = accent, selText { 0xffffffff };
private:
    juce::RangedAudioParameter& param;
    juce::StringArray options;
    juce::Colour bg, tc;
    int cur = 0;
    std::unique_ptr<juce::ParameterAttachment> att;
};

// 8 step pads of the arpeggiator: tap to mute a step (rest); the step that just played lights up
class ArpSteps : public juce::Component
{
public:
    ArpSteps(juce::AudioProcessorValueTreeState& a)
    {
        for (int i = 0; i < 8; ++i)
        {
            par[i] = a.getParameter("arp_s" + juce::String(i + 1));
            att[i] = std::make_unique<juce::ParameterAttachment>(*par[i], [this, i](float v) { on[i] = v > .5f; repaint(); });
            att[i]->sendInitialUpdate();
        }
    }
    void setPlayhead(int s) { if (s != head) { head = s; repaint(); } }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const float gap = 4.f, cw = (r.getWidth() - 7.f * gap) / 8.f;
        for (int i = 0; i < 8; ++i)
        {
            auto c = juce::Rectangle<float>(r.getX() + (float) i * (cw + gap), r.getY(), cw, r.getHeight());
            const bool hot = i == head;
            g.setColour(on[i] ? accent : juce::Colours::white.withAlpha(0.06f));
            g.fillRoundedRectangle(c, 4.f);
            g.setColour(hot ? juce::Colours::white : juce::Colours::white.withAlpha(on[i] ? 0.30f : 0.14f));
            g.drawRoundedRectangle(c, 4.f, hot ? 2.f : 1.f);
            g.setColour(on[i] ? juce::Colours::white : ink.withAlpha(0.4f));
            g.setFont(F(c.getHeight() * 0.46f, true));
            ui::dt(g, juce::String(i + 1), c, juce::Justification::centred, false);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const int i = juce::jlimit(0, 7, (int) (e.position.x / ((float) getWidth() / 8.f)));
        par[i]->beginChangeGesture(); par[i]->setValueNotifyingHost(on[i] ? 0.f : 1.f); par[i]->endChangeGesture();
    }
private:
    juce::RangedAudioParameter* par[8] = {};
    std::unique_ptr<juce::ParameterAttachment> att[8];
    bool on[8] = { true, true, true, true, true, true, true, true };
    int head = -1;
};


// ---- v34: one dropdown for everything (sounds, FX type, random pool, pedal/mutate menus), styled like the command palette ----
struct PickItem { juce::String label, hint; int id = 0; bool header = false, ticked = false; };

class PickerOverlay : public juce::Component
{
public:
    PickerOverlay()
    {
        search.setColour(juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
        search.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        search.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        search.setColour(juce::TextEditor::textColourId, juce::Colours::white);
        search.setFont(F(15.f, true));
        search.onTextChange = [this] { scroll = 0.f; filter(); };
        search.onEscapeKey = [this] { close(); };
        search.onReturnKey = [this] { pickSel(); };
        search.addKeyListener(&keys);
        addChildComponent(search);
        setVisible(false); setWantsKeyboardFocus(true);
    }
    ~PickerOverlay() override { search.removeKeyListener(&keys); }

    void show(juce::Component& anchor, std::vector<PickItem> its, std::function<void(int)> cb, bool withSearch, int minW = 240,
              const juce::String& placeholder = "Search")
    {
        if (auto* par = getParentComponent())
        {
            setBounds(par->getLocalBounds());
            anchorR = par->getLocalArea(&anchor, anchor.getLocalBounds());
        }
        all = std::move(its); onPick = std::move(cb); hasSearch = withSearch; wantW = minW;
        search.setTextToShowWhenEmpty(placeholder, juce::Colour(0x70ffffff));
        search.setVisible(withSearch); search.setText("", false);
        scroll = 0.f; filter();
        sel = -1;
        for (size_t k = 0; k < vis.size(); ++k) if (all[(size_t) vis[k]].ticked) { sel = (int) k; break; }
        if (sel < 0) sel = firstItem(0, 1);
        if (sel >= 0 && ys.size() > (size_t) sel)       // bring the current choice into view
            scroll = juce::jlimit(0.f, juce::jmax(0.f, (float) contentH - (float) listR.getHeight()), (float) ys[(size_t) sel] - (float) listR.getHeight() * 0.35f);
        setAlpha(0.f); setVisible(true); toFront(true);
        juce::Desktop::getInstance().getAnimator().animateComponent(this, getBounds(), 1.f, 110, false, 1.0, 1.0);
        if (withSearch) search.grabKeyboardFocus(); else grabKeyboardFocus();
        repaint();
    }
    void close() { setVisible(false); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colours::black.withAlpha(0.22f));
        auto p = panel.toFloat();
        for (int i = 0; i < 7; ++i) { g.setColour(juce::Colours::black.withAlpha(0.10f)); g.fillRoundedRectangle(p.expanded((float) i * 2.2f).translated(0.f, (float) i * 1.4f), 14.f + (float) i); }
        g.setColour(juce::Colour(0xff17110f)); g.fillRoundedRectangle(p, 14.f);
        g.setColour(juce::Colours::white.withAlpha(0.12f)); g.drawRoundedRectangle(p.reduced(0.5f), 14.f, 1.f);
        if (hasSearch)
        {
            g.setColour(juce::Colours::white.withAlpha(0.08f)); g.drawHorizontalLine(panel.getY() + 44, p.getX() + 12.f, p.getRight() - 12.f);
            const float mx = p.getX() + 24.f, my = p.getY() + 23.f;
            g.setColour(juce::Colours::white.withAlpha(0.5f)); g.drawEllipse(mx - 6.f, my - 6.f, 10.f, 10.f, 1.5f); g.drawLine(mx + 2.5f, my + 2.5f, mx + 7.f, my + 7.f, 1.7f);
            g.setFont(M(11.f * ui::uiScale)); g.setColour(juce::Colours::white.withAlpha(0.35f));
            g.drawText(juce::String((int) itemCount) + (hasQuery() ? " found" : " items"), juce::Rectangle<float>(p.getRight() - 96.f, p.getY() + 12.f, 84.f, 20.f), juce::Justification::centredRight, false);
        }
        g.saveState(); g.reduceClipRegion(listR);
        if (vis.empty()) { g.setColour(juce::Colours::white.withAlpha(0.4f)); g.setFont(F(14.f, true)); g.drawText("Nothing found", listR, juce::Justification::centred, false); }
        for (size_t k = 0; k < vis.size(); ++k)
        {
            const auto& it = all[(size_t) vis[k]];
            const int y = listR.getY() + ys[k] - (int) scroll, h = it.header ? headH : rowH;
            if (y + h < listR.getY() || y > listR.getBottom()) continue;
            auto r = juce::Rectangle<int>(listR.getX(), y, listR.getWidth(), h);
            if (it.header)
            {
                g.setColour(juce::Colour(0xfff4d9b6).withAlpha(0.55f)); g.setFont(M(11.f * ui::uiScale));
                g.drawText(it.label.toUpperCase(), r.reduced(14, 0).withTrimmedTop(6), juce::Justification::centredLeft, false);
                continue;
            }
            if ((int) k == sel) { g.setColour(juce::Colours::white.withAlpha(0.09f)); g.fillRoundedRectangle(r.reduced(4, 1).toFloat(), 8.f); }
            if (it.ticked) { g.setColour(juce::Colour(0xffd8693a)); g.fillEllipse((float) r.getX() + 14.f, (float) r.getCentreY() - 3.f, 6.f, 6.f); }
            const int hw = it.hint.isEmpty() ? 0 : juce::jmin(150, 14 + (int) (it.hint.length() * 7));
            g.setColour(juce::Colours::white); g.setFont(F(14.5f, true));
            ui::dt(g, it.label, r.getX() + 28, r.getY(), r.getWidth() - 28 - hw - 12, r.getHeight(), juce::Justification::centredLeft, true);
            if (hw > 0) { g.setColour(juce::Colours::white.withAlpha(0.42f)); g.setFont(M(11.f * ui::uiScale)); g.drawText(it.hint.toUpperCase(), r.getRight() - hw - 12, r.getY(), hw, r.getHeight(), juce::Justification::centredRight, true); }
        }
        g.restoreState();
        if (contentH > listR.getHeight())
        {
            const float th = juce::jmax(24.f, (float) listR.getHeight() * (float) listR.getHeight() / (float) contentH);
            const float ty = (float) listR.getY() + (float) (listR.getHeight() - (int) th) * (scroll / (float) (contentH - listR.getHeight()));
            g.setColour(juce::Colours::white.withAlpha(0.18f)); g.fillRoundedRectangle((float) listR.getRight() - 5.f, ty, 3.f, th, 1.5f);
        }
    }
    void resized() override { if (isVisible()) close(); }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (! panel.contains(e.getPosition())) { close(); return; }
        const int k = rowAt(e.getPosition()); if (k >= 0) { sel = k; pickSel(); }
    }
    void mouseMove(const juce::MouseEvent& e) override { const int k = rowAt(e.getPosition()); if (k >= 0 && k != sel) { sel = k; repaint(); } }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        scroll = juce::jlimit(0.f, juce::jmax(0.f, (float) (contentH - listR.getHeight())), scroll - w.deltaY * 220.f); repaint();
    }
    bool keyPressed(const juce::KeyPress& k) override { return handleKey(k); }
    bool handleKey(const juce::KeyPress& k)
    {
        if (k == juce::KeyPress::escapeKey) { close(); return true; }
        if (k == juce::KeyPress::returnKey) { pickSel(); return true; }
        if (k == juce::KeyPress::downKey) { move(1); return true; }
        if (k == juce::KeyPress::upKey) { move(-1); return true; }
        if (k == juce::KeyPress::pageDownKey) { for (int i = 0; i < 8; ++i) move(1); return true; }
        if (k == juce::KeyPress::pageUpKey) { for (int i = 0; i < 8; ++i) move(-1); return true; }
        return false;
    }

private:
    struct Keys : juce::KeyListener
    {
        PickerOverlay& o; explicit Keys(PickerOverlay& p) : o(p) {}
        bool keyPressed(const juce::KeyPress& k, juce::Component*) override { return o.handleKey(k) && k != juce::KeyPress::returnKey && k != juce::KeyPress::escapeKey; }
    } keys { *this };

    bool hasQuery() const { return search.getText().trim().isNotEmpty(); }
    int firstItem(int from, int d) const
    {
        for (int k = from; k >= 0 && k < (int) vis.size(); k += d) if (! all[(size_t) vis[(size_t) k]].header) return k;
        return -1;
    }
    void move(int d)
    {
        const int n = firstItem(sel + d, d); if (n < 0) return;
        sel = n;
        const float top = (float) ys[(size_t) sel], bot = top + (float) rowH;
        if (top < scroll) scroll = top - 4.f; else if (bot > scroll + (float) listR.getHeight()) scroll = bot - (float) listR.getHeight() + 4.f;
        scroll = juce::jlimit(0.f, juce::jmax(0.f, (float) (contentH - listR.getHeight())), scroll);
        repaint();
    }
    int rowAt(juce::Point<int> pt) const
    {
        if (! listR.contains(pt)) return -1;
        const int y = pt.y - listR.getY() + (int) scroll;
        for (size_t k = 0; k < vis.size(); ++k)
            if (y >= ys[k] && y < ys[k] + (all[(size_t) vis[k]].header ? headH : rowH)) return all[(size_t) vis[k]].header ? -1 : (int) k;
        return -1;
    }
    void pickSel()
    {
        if (sel < 0 || sel >= (int) vis.size()) return;
        const int id = all[(size_t) vis[(size_t) sel]].id; auto cb = onPick;
        close(); if (cb) cb(id);
    }
    void filter()
    {
        const auto toks = juce::StringArray::fromTokens(search.getText().trim().toLowerCase(), " ", "");
        vis.clear(); int pending = -1; itemCount = 0;
        for (int i = 0; i < (int) all.size(); ++i)
        {
            const auto& it = all[(size_t) i];
            if (it.header) { pending = i; continue; }
            const auto hay = (it.label + " " + it.hint).toLowerCase(); bool ok = true;
            for (auto& t : toks) if (! hay.contains(t)) ok = false;
            if (! ok) continue;
            if (pending >= 0) { vis.push_back(pending); pending = -1; }
            vis.push_back(i); ++itemCount;
        }
        // a lone header in front of nothing is dropped above; without a query keep the list as given
        ys.clear(); int y = 6;
        for (int k : vis) { ys.push_back(y); y += all[(size_t) k].header ? headH : rowH; }
        contentH = y + 6;
        const int pw = juce::jlimit(juce::jmin(200, getWidth() - 20), getWidth() - 20, juce::jmax(wantW, anchorR.getWidth()));
        const int top = hasSearch ? 48 : 0;
        const int room = getHeight() - 20, maxH = juce::jmin(room, 470);
        const int ph = juce::jmax(top + 60, juce::jmin(maxH, top + contentH + 4));
        int px = juce::jlimit(10, juce::jmax(10, getWidth() - pw - 10), anchorR.getX());
        int py = anchorR.getBottom() + 6;
        if (py + ph > getHeight() - 10) py = anchorR.getY() - ph - 6 >= 10 ? anchorR.getY() - ph - 6 : juce::jmax(10, getHeight() - ph - 10);
        panel = { px, py, pw, ph };
        listR = juce::Rectangle<int>(px + 4, py + top + 2, pw - 8, ph - top - 6);
        search.setBounds(px + 40, py + 6, pw - 140, 34);
        scroll = juce::jlimit(0.f, juce::jmax(0.f, (float) (contentH - listR.getHeight())), scroll);
        sel = firstItem(0, 1);
        repaint();
    }

    static constexpr int rowH = 32, headH = 30;
    juce::TextEditor search;
    std::vector<PickItem> all; std::vector<int> vis, ys; std::function<void(int)> onPick;
    juce::Rectangle<int> panel, listR, anchorR; int sel = -1, contentH = 0, itemCount = 0, wantW = 240; float scroll = 0.f; bool hasSearch = false;
};

class TabBar : public juce::Component
{
public:
    juce::StringArray names; int cur = 0; std::function<void(int)> onChange;
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(0.5f); const float rad = r.getHeight() * 0.5f;
        g.setColour(juce::Colour(0xff0e0908)); g.fillRoundedRectangle(r, rad);
        g.setColour(juce::Colours::white.withAlpha(0.14f)); g.drawRoundedRectangle(r, rad, 1.f);
        for (int i = 0; i < names.size(); ++i)
        {
            auto seg = segment(i).reduced(2.f);
            if (i == cur) { g.setColour(accent); g.fillRoundedRectangle(seg, seg.getHeight() * 0.5f); }
            g.setColour(juce::Colours::white.withAlpha(i == cur ? 1.f : 0.62f)); g.setFont(F(seg.getHeight() * 0.55f, true));
            g.drawText(names[i].toUpperCase(), seg, juce::Justification::centred, false);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        for (int i = 0; i < names.size(); ++i)
            if (segment(i).contains(e.position) && i != cur) { cur = i; repaint(); if (onChange) onChange(i); }
    }
private:
    juce::Rectangle<float> segment(int i) const
    {
        float tot = 0.f, before = 0.f;
        for (int k = 0; k < names.size(); ++k) { tot += (float) names[k].length() + 4.f; if (k < i) before += (float) names[k].length() + 4.f; }
        const float w = (float) getWidth();
        return { w * before / tot, 0.f, w * ((float) names[i].length() + 4.f) / tot, (float) getHeight() };
    }
};

class SoundPicker : public juce::Component, private juce::Timer
{
public:
    SoundPicker(HybridProcessor& p, const juce::String& id, const juce::String& t, juce::Colour acc)
        : proc(p), tag(t), accent(acc), param(*p.apvts.getParameter(id))
    {
        att = std::make_unique<juce::ParameterAttachment>(param, [this](float v) { cur = juce::roundToInt(v * hps::kSampleDiv); if (auto* b = proc.bank()) if (cur < hps::kBounceA) b->request(cur); repaint(); });
        att->sendInitialUpdate();
        startTimerHz(24);
    }
    std::function<void()> onEmptyClick;
    PickerOverlay* overlay = nullptr;
    void set(int i)
    {
        const int n = proc.bank() ? proc.bank()->size() : 0;
        if (n == 0) return;
        i = ((i % n) + n) % n;
        att->setValueAsCompleteGesture((float) i / hps::kSampleDiv);
    }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto lcd = r.removeFromTop(r.getHeight() - 24.f);
        g.setColour(lcd_()); g.fillRoundedRectangle(lcd, 5.f);
        g.setColour(hairc()); g.drawRoundedRectangle(lcd, 5.f, 1.f);
        const auto* b = proc.bank();
        const hps::Sample* s = cur >= hps::kBounceA ? proc.bounceSample(cur - hps::kBounceA) : (b ? b->meta(cur) : nullptr);
        if (s != nullptr && ! s->thumb.empty() && (s->thumbMeta || s->ready()))
        {
            auto wf = lcd.reduced(10.f, 8.f).withTrimmedTop(24.f).withTrimmedBottom(14.f);
            juce::Path path; const int n = (int) s->thumb.size();
            for (int i = 0; i < n; ++i)
            {
                const float x = wf.getX() + wf.getWidth() * (float) i / (float) (n - 1), h = s->thumb[(size_t) i] * wf.getHeight() * 0.5f;
                path.addRectangle(x, wf.getCentreY() - h, juce::jmax(1.f, wf.getWidth() / (float) n - 0.6f), juce::jmax(1.f, 2.f * h));
            }
            g.setColour(accent.withAlpha(s->ready() ? 0.85f : 0.4f)); g.fillPath(path);
            if (s->loopMeta && s->dur > 0.0)
            {
                const float x0 = wf.getX() + wf.getWidth() * (float) (s->lsSec / s->dur), x1 = wf.getX() + wf.getWidth() * (float) juce::jmin(1.0, s->leSec / s->dur);
                g.setColour(juce::Colours::white.withAlpha(0.12f)); g.fillRect(x0, wf.getY(), x1 - x0, wf.getHeight());
            }
        }
        const bool empty = b == nullptr || b->size() == 0;
        if (empty && proc.loadingSounds.load())
        {   // skeleton: a calm shimmer over placeholder bars
            const float ph = (float) std::fmod(juce::Time::getMillisecondCounterHiRes() * 0.0006, 1.0);
            auto sk = lcd.reduced(14.f, 12.f);
            auto bar = [&](float y, float wf, float hh) { auto rr = juce::Rectangle<float>(sk.getX(), sk.getY() + y, sk.getWidth() * wf, hh); g.setColour(juce::Colours::white.withAlpha(0.06f)); g.fillRoundedRectangle(rr, hh * 0.5f);
                const float sx = sk.getX() + (ph * 1.6f - 0.3f) * sk.getWidth(); g.saveState(); g.reduceClipRegion(rr.toNearestInt());
                g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.f), sx - 40.f, 0.f, juce::Colours::white.withAlpha(0.10f), sx, 0.f, false)); g.fillRect(rr);
                g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.10f), sx, 0.f, juce::Colours::white.withAlpha(0.f), sx + 40.f, 0.f, false)); g.fillRect(rr); g.restoreState(); };
            bar(0.f, 0.5f, 14.f); bar(26.f, 0.9f, 60.f); bar(98.f, 0.35f, 10.f);
        }
        else if (empty)
        {   // curated empty state: drop zone
            auto dz = lcd.reduced(12.f, 10.f).withTrimmedTop(14.f);
            juce::Path dash; dash.addRoundedRectangle(dz, 10.f);
            juce::Path dashed; const float pat[] = { 5.f, 4.f }; juce::PathStrokeType(1.2f).createDashedStroke(dashed, dash, pat, 2);
            g.setColour(accent.withAlpha(0.45f)); g.fillPath(dashed);
            auto ic = juce::Rectangle<float>(34.f, 26.f).withCentre({ dz.getCentreX(), dz.getY() + dz.getHeight() * 0.30f });
            juce::Path fo; fo.addRoundedRectangle(ic.getX(), ic.getY() + 4.f, ic.getWidth(), ic.getHeight() - 4.f, 4.f); fo.addRoundedRectangle(ic.getX(), ic.getY(), ic.getWidth() * 0.42f, 8.f, 3.f);
            g.setColour(accent.withAlpha(0.8f)); g.strokePath(fo, juce::PathStrokeType(1.5f));
            g.setColour(juce::Colours::white); g.setFont(F(19.f * uiScale, true));
            ui::dt(g, "Drop one-shots or a folder here", dz.withTrimmedTop(dz.getHeight() * 0.52f).withHeight(24.f * uiScale), juce::Justification::centred, false);
            g.setColour(juce::Colour(0x99ffffff)); g.setFont(F(15.f * uiScale));
            ui::dt(g, "WAV  AIFF  FLAC  OGG  -  or click to choose", dz.withTrimmedTop(dz.getHeight() * 0.52f + 26.f * uiScale).withHeight(20.f * uiScale), juce::Justification::centred, false);
        }
        g.setColour(accent); g.setFont(F(15.f, true));
        ui::dt(g, tag, lcd.reduced(10.f, 6.f).removeFromTop(20.f).removeFromLeft(18.f), juce::Justification::centredLeft, false);
        g.setColour(juce::Colour(0xffffffff)); g.setFont(F(14.f, true));
        if (! empty)
            ui::dt(g, s ? s->name : juce::String("-"), lcd.reduced(34.f, 6.f).removeFromTop(20.f), juce::Justification::centredLeft, true);
        if (s != nullptr)
        {
            g.setColour(juce::Colour(0x99ffffff)); g.setFont(F(11.f * ui::uiScale, true));
            ui::dt(g, (s->ready() ? juce::String() : juce::String("LOADING  |  ")) + s->fam.toUpperCase() + "  |  " + s->cat.toUpperCase() + "  |  " + juce::String(s->dur, 1) + " s  |  ROOT "
                           + juce::MidiMessage::getMidiNoteName((int) std::round(s->root), true, true, 3) + (s->loopMeta ? "  |  LOOP" : ""),
                       lcd.reduced(10.f, 6.f).removeFromBottom(12.f), juce::Justification::centredLeft, false);
        }
        // arrow bar
        auto bar = juce::Rectangle<float>(0.f, lcd.getBottom() + 4.f, r.getWidth(), 20.f);
        g.setColour(juce::Colours::black.withAlpha(0.30f)); g.fillRoundedRectangle(bar, 5.f);
        g.setColour(ink);
        auto tri = [&](float cx, float dir) { juce::Path t; t.addTriangle(cx - 5.f * dir, bar.getCentreY(), cx + 4.f * dir, bar.getCentreY() - 5.f, cx + 4.f * dir, bar.getCentreY() + 5.f); g.fillPath(t); };
        tri(bar.getX() + 18.f, 1.f); tri(bar.getRight() - 18.f, -1.f);
        g.setFont(F(11.5f * ui::uiScale, true));
        ui::dt(g, cur >= hps::kBounceA ? juce::String("RESAMPLED") : b ? juce::String(cur + 1) + " / " + juce::String(b->size()) : juce::String(), bar, juce::Justification::centred, false);
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto* b = proc.bank(); if (b == nullptr || b->size() == 0) { if (onEmptyClick && ! proc.loadingSounds.load() && e.x < getWidth() - 44) onEmptyClick(); return; }
        if (e.y > getHeight() - 24 && e.x < getWidth() / 4) { set(cur - 1); return; }
        if (e.y > getHeight() - 24 && e.x > getWidth() * 3 / 4) { set(cur + 1); return; }
        if (e.y <= getHeight() - 24 && e.x > getWidth() - 40 && e.y < 36) return;   // dice sits here
        // family > category > sound, one searchable list
        std::map<juce::String, std::map<juce::String, std::vector<int>>> tree;
        for (int i = 0; i < b->size(); ++i) tree[b->meta(i)->fam.isEmpty() ? "Sounds" : b->meta(i)->fam][b->meta(i)->cat.isEmpty() ? "All" : b->meta(i)->cat].push_back(i);
        std::vector<PickItem> its;
        for (auto& [fam, cats] : tree)
        {
            its.push_back({ fam, {}, 0, true, false });
            for (auto& [cat, ids] : cats)
                for (int i : ids) its.push_back({ b->meta(i)->name, cat, i + 1, false, i == cur });
        }
        if (overlay == nullptr) return;
        overlay->show(*this, std::move(its), [this](int r) { if (r > 0) set(r - 1); }, true, 340, "Search sounds");
    }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { set(cur + (w.deltaY > 0 ? -1 : 1)); }
private:
    void timerCallback() override { if (proc.loadingSounds.load()) repaint(); }
    HybridProcessor& proc; juce::String tag; juce::Colour accent; juce::RangedAudioParameter& param;
    std::unique_ptr<juce::ParameterAttachment> att; int cur = 0;
};

// live filter response: 4-pole ladder low-pass with resonance, drawn from the Filter knobs
class FilterScope : public juce::Component, private juce::Timer
{
public:
    FilterScope(juce::AudioProcessorValueTreeState& a) : apvts(a) { startTimerHz(30); }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0c0a09)); g.fillRoundedRectangle(r, 7.f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x22e6c08a), r.getCentreX(), r.getCentreY(), juce::Colours::transparentBlack, r.getX(), r.getY(), true));
        g.fillRoundedRectangle(r, 7.f);
        auto pl = r.reduced(10.f, 10.f).withTrimmedBottom(10.f);
        // grid: octave-ish decades and dB lines
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        for (float f : { 100.f, 1000.f, 10000.f }) { const float x = pl.getX() + std::log10(f / 20.f) / 3.f * pl.getWidth(); g.drawVerticalLine((int) x, pl.getY(), pl.getBottom()); }
        for (int i = 0; i < 5; ++i) g.drawHorizontalLine((int) (pl.getY() + pl.getHeight() * (float) i / 4.f), pl.getX(), pl.getRight());
        g.setColour(juce::Colours::white.withAlpha(0.40f)); g.setFont(F(10.f * ui::uiScale, true));
        for (auto [f, t] : { std::pair<float, const char*>{ 100.f, "100" }, { 1000.f, "1k" }, { 10000.f, "10k" } })
            ui::dt(g, t, juce::Rectangle<float>(pl.getX() + std::log10(f / 20.f) / 3.f * pl.getWidth() - 14.f, r.getBottom() - 11.f, 28.f, 10.f), juce::Justification::centred, false);
        const float cutN = apvts.getRawParameterValue("f_cut")->load(), res = apvts.getRawParameterValue("f_res")->load();
        const float fc = 20.f * std::pow(2.f, cutN * 10.f), k = 4.f * juce::jlimit(0.f, 1.f, res) * 0.92f;
        juce::Path p, fill;
        for (int i = 0; i <= 160; ++i)
        {
            const float t = (float) i / 160.f, f = 20.f * std::pow(1000.f, t), x = f / fc;
            std::complex<float> d(1.f, x); auto d4 = d * d; d4 = d4 * d4;
            const float mag = 1.f / std::abs(d4 + k), db = juce::jlimit(-48.f, 18.f, 20.f * std::log10(mag + 1e-6f));
            const float px = pl.getX() + t * pl.getWidth(), py = pl.getBottom() - (db + 48.f) / 66.f * pl.getHeight();
            if (i == 0) { p.startNewSubPath(px, py); fill.startNewSubPath(px, pl.getBottom()); fill.lineTo(px, py); } else { p.lineTo(px, py); fill.lineTo(px, py); }
        }
        fill.lineTo(pl.getRight(), pl.getBottom()); fill.closeSubPath();
        g.setGradientFill(juce::ColourGradient(accent.withAlpha(0.35f), 0.f, pl.getY(), accent.withAlpha(0.02f), 0.f, pl.getBottom(), false)); g.fillPath(fill);
        g.setColour(accent.withAlpha(0.28f)); g.strokePath(p, juce::PathStrokeType(5.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xfff4d9b6)); g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float cx = pl.getX() + std::log10(juce::jlimit(20.f, 20000.f, fc) / 20.f) / 3.f * pl.getWidth();
        g.setColour(juce::Colours::white.withAlpha(0.35f)); g.drawVerticalLine((int) cx, pl.getY(), pl.getBottom());
        g.setColour(juce::Colour(0xfff6f4ef)); g.fillEllipse(cx - 3.f, pl.getY() - 1.f, 6.f, 6.f);
        g.setColour(juce::Colours::white.withAlpha(0.18f)); g.drawRoundedRectangle(r.reduced(0.5f), 7.f, 1.f);
    }
private:
    void timerCallback() override
    {
        const float a = apvts.getRawParameterValue("f_cut")->load(), b = apvts.getRawParameterValue("f_res")->load();
        if (a != lc || b != lr) { lc = a; lr = b; repaint(); }
    }
    juce::AudioProcessorValueTreeState& apvts; float lc = -1.f, lr = -1.f;
};
// live envelope display: amp (cream) and filter (accent) ADSR shapes from the knobs
class EnvScope : public juce::Component, private juce::Timer
{
public:
    EnvScope(juce::AudioProcessorValueTreeState& a) : apvts(a) { startTimerHz(30); }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0c0a09)); g.fillRoundedRectangle(r, 7.f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x22e6c08a), r.getCentreX(), r.getCentreY(), juce::Colours::transparentBlack, r.getX(), r.getY(), true));
        g.fillRoundedRectangle(r, 7.f);
        auto pl = r.reduced(10.f, 10.f).withTrimmedBottom(8.f);
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        for (int i = 0; i < 5; ++i) g.drawHorizontalLine((int) (pl.getY() + pl.getHeight() * (float) i / 4.f), pl.getX(), pl.getRight());
        for (int i = 1; i < 8; ++i) g.drawVerticalLine((int) (pl.getX() + pl.getWidth() * (float) i / 8.f), pl.getY(), pl.getBottom());
        draw(g, pl, "f_", accent, false);
        draw(g, pl, "a_", juce::Colour(0xfff4d9b6), true);
        g.setFont(F(10.f * ui::uiScale, true));
        g.setColour(juce::Colour(0xfff4d9b6)); ui::dt(g, "AMP", r.reduced(12.f, 6.f), juce::Justification::topRight, false);
        g.setColour(accent); ui::dt(g, "FILTER", r.reduced(12.f, 6.f).translated(-34.f, 0.f), juce::Justification::topRight, false);
    }
private:
    void draw(juce::Graphics& g, juce::Rectangle<float> pl, const char* pre, juce::Colour col, bool fillIt)
    {
        auto v = [&](const char* k) { return apvts.getRawParameterValue(juce::String(pre) + k)->load(); };
        const float wA = 0.05f + 0.35f * v("a"), wD = 0.05f + 0.35f * v("d"), wH = 0.18f, wR = 0.05f + 0.35f * v("r"), sus = juce::jlimit(0.f, 1.f, v("s"));
        const float tot = wA + wD + wH + wR;
        auto X = [&](float t) { return pl.getX() + t / tot * pl.getWidth(); };
        auto Y = [&](float l) { return pl.getBottom() - l * pl.getHeight(); };
        juce::Path p;
        p.startNewSubPath(X(0.f), Y(0.f)); p.lineTo(X(wA), Y(1.f));
        for (int i = 1; i <= 12; ++i) { const float t = (float) i / 12.f; p.lineTo(X(wA + wD * t), Y(sus + (1.f - sus) * std::exp(-4.f * t))); }
        p.lineTo(X(wA + wD + wH), Y(sus));
        for (int i = 1; i <= 12; ++i) { const float t = (float) i / 12.f; p.lineTo(X(wA + wD + wH + wR * t), Y(sus * std::exp(-4.f * t))); }
        if (fillIt) { juce::Path f(p); f.lineTo(X(tot), Y(0.f)); f.closeSubPath(); g.setColour(col.withAlpha(0.10f)); g.fillPath(f); }
        g.setColour(col.withAlpha(0.25f)); g.strokePath(p, juce::PathStrokeType(4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(col); g.strokePath(p, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    void timerCallback() override
    {
        float s = 0.f; int i = 0;
        for (auto* pre : { "f_", "a_" }) for (auto* k : { "a", "d", "s", "r" }) s += apvts.getRawParameterValue(juce::String(pre) + k)->load() * (float) (++i);
        if (s != last) { last = s; repaint(); }
    }
    juce::AudioProcessorValueTreeState& apvts; float last = -1.f;
};

// looper display: the level history while waiting, the growing take while recording, then the loop with its layers.
// Every Looper knob changes the picture: CHOP re-arranges the slices (reversed, repeated, muted), STABLE ages the trace (smooth, steps, wobble),
// MUTATE re-rolls the pattern, STACK lights the octave voices, SPREAD shifts the right channel, MIX sets the level. The chip of a moved knob lights up.
class LooperScope : public juce::Component, private juce::Timer
{
public:
    explicit LooperScope(HybridProcessor& p) : proc(p)
    {
        for (int i = 0; i < 6; ++i) kp[i] = p.apvts.getRawParameterValue("p1_k" + juce::String(i + 1));
        kp[6] = p.apvts.getRawParameterValue("p1_c1"); kp[7] = p.apvts.getRawParameterValue("p1_c2"); onp = p.apvts.getRawParameterValue("p1_on");
        startTimerHz(30);
    }
    void paint(juce::Graphics& g) override
    {
        using V = hps::LooperFx::Viz;
        auto& v = proc.looperViz();
        const double now = juce::Time::getMillisecondCounterHiRes();
        const float sc = std::max(0.4f, uiScale);
        g.addTransform(juce::AffineTransform::scale(sc));                    // everything below is in design units, so the text grows with the window
        const float k = juce::jlimit(0.8f, 1.3f, (float) getWidth() / sc / 894.f) * 1.6f;
        auto r = juce::Rectangle<float>(0.f, 0.f, (float) getWidth() / sc, (float) getHeight() / sc);
        g.setColour(juce::Colour(0xff0c0a09)); g.fillRoundedRectangle(r, 8.f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x1ae6c08a), r.getCentreX(), r.getCentreY(), juce::Colours::transparentBlack, r.getX(), r.getY(), true));
        g.fillRoundedRectangle(r, 8.f);

        const bool on = onp->load() > 0.5f;
        const int nLay = v.nLay.load(std::memory_order_acquire), newest = v.newest.load(), loopLen = std::max(1, v.len.load());
        const float sr = std::max(8000.f, v.sr.load()), loopSec = (float) loopLen / sr, bpm = std::max(40.f, proc.tempo());
        const bool loop = nLay > 0;
        float kv[6]; for (int i = 0; i < 6; ++i) kv[i] = kp[i]->load();
        const int c1 = (int) std::lround(kp[6]->load()), c2 = (int) std::lround(kp[7]->load());
        const int layersN = 3;
        const float deg = 1.f - kv[1], fade = 0.8f, spread = kv[4] * 0.06f, mixAmp = 0.3f + 0.7f * kv[5];
        const float lenSec = 24.f;
        static const int slN[4] = { 4, 8, 16, 32 };
        const int nSl = slN[juce::jlimit(0, 3, c2)]; const bool chopOn = kv[0] > 0.01f;
        const int recS = v.rec.load(std::memory_order_acquire), recN = v.recN.load(std::memory_order_relaxed), recLim = std::max(1, v.recLim.load()), recLayer = v.recLayer.load();
        const bool rec1 = recS == 1, rec2 = recS == 2;
        const float recSec = (float) recN / sr;
        auto fl = [&](int i) { return (float) juce::jlimit(0.0, 1.0, 1.0 - (now - flashT[i]) / 900.0); };
        const float fLayers = fl(0), fStable = fl(1), fLen = std::max(fl(2), fl(7)), fFade = fl(3), fSpread = fl(4), fMix = fl(5);
        const float dim = on ? 1.f : 0.35f;

        // ---- left column: state
        {
            const float lx = r.getX() + 12.f;
            const bool sig = now - lastSignal < 1500.0;
            const auto dotC = ! on ? juce::Colours::grey : recS ? juce::Colour(0xffe5483a) : loop ? ui::led : sig ? ui::sage : juce::Colour(0xff6b625b);
            const float pulse = recS ? 0.55f + 0.45f * (float) std::sin(now * 0.012) : loop || ! on ? 1.f : 0.65f + 0.35f * (float) std::sin(now * 0.006);
            g.setColour(dotC.withAlpha(0.25f * pulse)); g.fillEllipse(lx - 2.f, r.getY() + 11.f, 11.f, 11.f);
            g.setColour(dotC.withAlpha(pulse)); g.fillEllipse(lx + 0.5f, r.getY() + 13.5f, 6.f, 6.f);
            g.setColour(ui::ink.withAlpha(0.9f)); g.setFont(ui::F(10.8f * k, true));
            ui::dt(g, ! on ? "BYPASSED" : rec1 ? "RECORDING" : rec2 ? "OVERDUB" : loop ? "LOOP" : "READY", juce::Rectangle<float>(lx + 16.f, r.getY() + 8.f, 130.f, 22.f), juce::Justification::centredLeft, false);
            g.setColour(ui::sand.withAlpha(0.85f)); g.setFont(ui::M(11.4f * k));
            g.drawText(recS ? juce::String(recSec, 1) + " / " + juce::String((float) recLim / sr, 1) + " s" : loop ? juce::String(loopSec, 2) + " s  x" + juce::String(nLay) : "up to 24 s",
                       juce::Rectangle<float>(lx, r.getY() + 34.f, 140.f, 20.f), juce::Justification::centredLeft, false);
            clearR = {}; rerollR = {};
            if (loop && chopOn)
            {
                rerollR = juce::Rectangle<float>(lx, r.getBottom() - 62.f, 100.f, 24.f);
                g.setColour(juce::Colours::white.withAlpha(rerollHot ? 0.16f : 0.07f)); g.fillRoundedRectangle(rerollR, 7.f);
                g.setColour(ui::hairc()); g.drawRoundedRectangle(rerollR, 7.f, 1.f);
                g.setColour(ui::ink.withAlpha(0.85f)); g.setFont(ui::F(9.6f * k, true));
                ui::dt(g, "RE-ROLL", rerollR, juce::Justification::centred, false);
            }
            if (loop)
            {
                clearR = juce::Rectangle<float>(lx, r.getBottom() - 32.f, 76.f, 24.f);
                g.setColour(juce::Colours::white.withAlpha(clearHot ? 0.16f : 0.07f)); g.fillRoundedRectangle(clearR, 7.f);
                g.setColour(ui::hairc()); g.drawRoundedRectangle(clearR, 7.f, 1.f);
                g.setColour(ui::ink.withAlpha(0.85f)); g.setFont(ui::F(9.6f * k, true));
                ui::dt(g, "CLEAR", clearR, juce::Justification::centred, false);
            }
        }

        // ---- plot
        const float chipsW = 250.f;
        auto pl = juce::Rectangle<float>(r.getX() + 158.f, r.getY() + 7.f, r.getWidth() - 158.f - chipsW - 14.f, r.getHeight() - 14.f - 11.f);
        g.setColour(juce::Colour(0xff130f0d)); g.fillRoundedRectangle(pl.expanded(3.f, 2.f), 5.f);
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        for (int i = 1; i < 4; ++i) g.drawVerticalLine((int) (pl.getX() + pl.getWidth() * (float) i / 4.f), pl.getY(), pl.getBottom());
        const float cy = pl.getCentreY(), hh = pl.getHeight() * 0.5f - 1.f;
        g.setColour(juce::Colours::white.withAlpha(0.14f)); g.drawHorizontalLine((int) cy, pl.getX(), pl.getRight());
        auto lerp = [](juce::Colour c, float t) { return c.interpolatedWith(ui::led, juce::jlimit(0.f, 1.f, t)); };
        auto amp = [](float a) { return std::pow(juce::jlimit(0.f, 1.f, a * 1.6f), 0.75f); };

        if (rec1)
        {
            // first take: the waveform grows from the left; the time axis widens as the take gets longer
            const int NB = V::NB; const float win = std::max(4.f, recSec * 1.2f), binSec = (float) recLim / (float) NB / sr;
            const float fillW = pl.getWidth() * juce::jlimit(0.f, 1.f, recSec / win), bwid = binSec / win * pl.getWidth();
            g.setColour(juce::Colour(0xffe5483a).withAlpha(0.07f)); g.fillRect(juce::Rectangle<float>(pl.getX(), pl.getY(), fillW, pl.getHeight()));
            for (int b = 0; b < NB; ++b)
            {
                const float x = pl.getX() + (float) b * bwid;
                if (x > pl.getX() + fillW) break;
                const float a = amp(std::max(v.lay[0][0][b].load(std::memory_order_relaxed), v.lay[0][1][b].load(std::memory_order_relaxed))) * hh * mixAmp;
                g.setColour(juce::Colour(0xfff4d9b6).withAlpha(0.9f * dim));
                g.fillRect(x, cy - std::max(0.8f, a), std::max(1.f, bwid - 0.8f), std::max(1.6f, a * 2.f));
            }
            g.setColour(juce::Colour(0xffe5483a).withAlpha(0.9f)); g.fillRect(pl.getX() + fillW - 1.f, pl.getY(), 2.f, pl.getHeight());
            g.setFont(ui::F(9.6f * k, true)); ui::dt(g, "PRESS GRAB AGAIN TO STOP", juce::Rectangle<float>(pl.getX() + 6.f, pl.getY() + 2.f, 260.f, 14.f), juce::Justification::centredLeft, false);
            g.setFont(ui::M(9.6f * k)); g.setColour(ui::ink.withAlpha(0.45f));
            for (int i = 0; i <= 4; ++i)
            {
                const float x = pl.getX() + (float) i / 4.f * pl.getWidth();
                g.drawVerticalLine((int) std::min(x, pl.getRight() - 1.f), pl.getBottom(), pl.getBottom() + 3.f);
                if (i == 0 || i == 2 || i == 4) g.drawText(i == 0 ? "0" : juce::String(win * (float) i / 4.f, 1) + (i == 4 ? " s" : ""), juce::Rectangle<float>(i == 4 ? x - 44.f : x - 22.f, pl.getBottom() + 2.f, 44.f, 10.f), i == 0 ? juce::Justification::centredLeft : i == 4 ? juce::Justification::centredRight : juce::Justification::centred, false);
            }
        }
        else if (! loop)
        {
            // waiting: the last 4 s of what you play (so you see the level), a take starts with GRAB
            const int NBL = 200; const float bw = pl.getWidth() / (float) NBL;
            const int head = v.liveHead.load(std::memory_order_acquire);
            const float grabX = pl.getX();
            for (int i = 0; i < NBL; ++i)
            {
                const float a = amp(v.live[(head - NBL + i + 2 * V::LB) % V::LB].load(std::memory_order_relaxed)) * hh * mixAmp;
                const float x = pl.getX() + (float) i * bw; const bool inside = true;
                g.setColour((inside ? juce::Colour(0xfff4d9b6) : juce::Colour(0xfff4d9b6).withAlpha(0.32f)).withMultipliedAlpha(dim));
                g.fillRect(x, cy - std::max(0.6f, a), std::max(1.f, bw - 0.7f), std::max(1.2f, a * 2.f));
            }
            g.setFont(ui::F(9.6f * k, true)); g.setColour(ui::ink.withAlpha(0.55f)); ui::dt(g, "TAKE UP TO " + juce::String(lenSec, 1) + " S", juce::Rectangle<float>(pl.getX() + 6.f, pl.getY() + 2.f, 160.f, 10.f), juce::Justification::centredLeft, false);
            g.setColour(ui::ink.withAlpha(0.42f)); g.setFont(ui::F(10.8f * k)); ui::dt(g, "press GRAB, play, press GRAB again", pl.reduced(8.f, 0.f), juce::Justification::centred, false);
            // time ruler (seconds back from now)
            g.setFont(ui::M(9.6f * k)); g.setColour(ui::ink.withAlpha(0.45f));
            for (int sec = 0; sec <= 3; ++sec)
            {
                const float x = pl.getRight() - (float) sec / 4.f * pl.getWidth();
                g.drawVerticalLine((int) x, pl.getBottom(), pl.getBottom() + 3.f);
                g.drawText(sec == 0 ? "now" : "-" + juce::String(sec) + "s", juce::Rectangle<float>(x - 18.f, pl.getBottom() + 2.f, 36.f, 10.f), juce::Justification::centred, false);
            }
        }
        else
        {
            const int NB = V::NB; const float shiftB = spread * (float) NB;
            static const juce::Colour lc[3] = { juce::Colour(0xfff4d9b6), juce::Colour(0xffe6c08a), juce::Colour(0xffd8693a) };
            const int nAud = std::min(nLay, layersN);
            const float t = (float) (now * 0.001);
            g.setColour(juce::Colours::white.withAlpha(0.07f));
            for (int i = 1; i < nSl; ++i) g.drawVerticalLine((int) (pl.getX() + pl.getWidth() * (float) i / (float) nSl), pl.getY(), pl.getBottom());
            for (int a = nLay - 1; a >= 0; --a)
            {
                const int li = ((newest - a) % 3 + 3) % 3;
                const bool aud = a < nAud;
                const float gain = aud ? std::pow(fade, (float) a) : 1.f;
                const float pulseL = std::max({ fLayers * (aud ? 1.f : 0.6f), fFade * (aud ? 1.f : 0.f), fStable, fMix });
                for (int ch = 0; ch < 2; ++ch)
                {
                    float pk[V::NB];
                    const int sh = ch == 1 ? (int) std::lround(shiftB) : 0;
                    for (int b = 0; b < NB; ++b) pk[b] = v.lay[li][ch][(b + sh) % NB].load(std::memory_order_relaxed);
                    age(pk, NB, deg);
                    if (chopOn)                                       // draw the arrangement you hear: moved, reversed and muted slices
                    {
                        float pm[V::NB];
                        for (int b = 0; b < NB; ++b)
                        {
                            const float f = ((float) b + 0.5f) / (float) NB * (float) nSl; const int si = juce::jlimit(0, nSl - 1, (int) f);
                            const int code = v.pat[si].load(std::memory_order_relaxed), src = code & 255; const float o = f - (float) si;
                            const float sf = ((float) src + ((code & 256) ? 1.f - o : o)) / (float) nSl;
                            pm[b] = (code & 512) ? 0.f : pk[juce::jlimit(0, NB - 1, (int) (sf * (float) NB))];
                        }
                        for (int b = 0; b < NB; ++b) pk[b] = pm[b];
                    }
                    juce::Path p; const float sgn = ch == 0 ? -1.f : 1.f;
                    for (int b = 0; b < NB; ++b)
                    {
                        const float x0 = pl.getX() + ((float) b + 0.5f) / (float) NB * pl.getWidth() + deg * 2.f * std::sin(6.2832f * ((float) b / (float) NB * 2.2f + t * 0.4f));
                        const float y = cy + sgn * std::max(0.5f, amp(pk[b]) * gain * mixAmp * hh);
                        if (b == 0) p.startNewSubPath(pl.getX(), cy); p.lineTo(juce::jlimit(pl.getX(), pl.getRight(), x0), y);
                    }
                    p.lineTo(pl.getRight(), cy); p.closeSubPath();
                    const auto base = lc[std::min(a, 2)];
                    const float pc = ch == 1 ? std::max(pulseL, fSpread) : pulseL;
                    const auto col = lerp(base, pc * 0.6f);
                    g.setColour(col.withAlpha((aud ? (a == 0 ? 0.40f : 0.28f) : 0.06f) * dim)); g.fillPath(p);
                    g.setColour(col.withAlpha((aud ? 0.95f - 0.2f * (float) a : 0.20f) * dim)); g.strokePath(p, juce::PathStrokeType(aud ? 1.2f : 0.8f));
                }
            }
            if (rec2)                                            // the layer being written: red, growing wherever the playhead has been
            {
                for (int b = 0; b < NB; ++b)
                {
                    const float x = pl.getX() + ((float) b + 0.5f) / (float) NB * pl.getWidth();
                    const float a = amp(std::max(v.lay[recLayer][0][b].load(std::memory_order_relaxed), v.lay[recLayer][1][b].load(std::memory_order_relaxed))) * hh * mixAmp;
                    if (a < 0.01f) continue;
                    g.setColour(juce::Colour(0xffe5483a).withAlpha(0.8f)); g.fillRect(x - pl.getWidth() / (float) NB * 0.4f, cy - std::max(0.8f, a), std::max(1.f, pl.getWidth() / (float) NB * 0.8f), std::max(1.6f, a * 2.f));
                }
                g.setFont(ui::F(9.6f * k, true)); g.setColour(juce::Colour(0xffe5483a)); ui::dt(g, "OVERDUB - GRAB TO STOP", juce::Rectangle<float>(pl.getX() + 6.f, pl.getY() + 2.f, 260.f, 14.f), juce::Justification::centredLeft, false);
            }
            // playhead with a short trail in the direction it came from
            if (on)
            {
                const float px = pl.getX() + v.pos.load(std::memory_order_relaxed) * pl.getWidth(), dir = c1 == 3 ? -1.f : 1.f;
                const float tx = px - dir * 30.f;
                g.setGradientFill(juce::ColourGradient(ui::led.withAlpha(0.0f), tx, cy, ui::led.withAlpha(0.28f), px, cy, false));
                g.fillRect(juce::Rectangle<float>(std::min(tx, px), pl.getY(), std::abs(px - tx), pl.getHeight()).getIntersection(pl));
                g.setColour(ui::led.withAlpha(0.30f)); g.fillRect(px - 2.f, pl.getY(), 4.f, pl.getHeight());
                g.setColour(juce::Colour(0xfffff3e0)); g.fillRect(px - 0.75f, pl.getY(), 1.5f, pl.getHeight());
            }
            g.setFont(ui::M(9.6f * k)); g.setColour(ui::ink.withAlpha(0.45f));
            for (int i = 0; i <= 4; ++i)
            {
                const float x = pl.getX() + (float) i / 4.f * pl.getWidth();
                g.drawVerticalLine((int) std::min(x, pl.getRight() - 1.f), pl.getBottom(), pl.getBottom() + 3.f);
                if (i == 0 || i == 2 || i == 4) g.drawText(i == 0 ? "0" : juce::String(loopSec * (float) i / 4.f, 2) + (i == 4 ? " s" : ""), juce::Rectangle<float>(i == 4 ? x - 44.f : x - 22.f, pl.getBottom() + 2.f, 44.f, 10.f), i == 0 ? juce::Justification::centredLeft : i == 4 ? juce::Justification::centredRight : juce::Justification::centred, false);
            }
        }
        // grab flash
        const float gf = (float) juce::jlimit(0.0, 1.0, 1.0 - (now - grabT) / 450.0);
        if (gf > 0.f) { g.setColour(juce::Colours::white.withAlpha(0.28f * gf)); g.fillRoundedRectangle(pl, 3.f); }
        g.setColour(ui::hairc()); g.drawRoundedRectangle(pl.expanded(3.f, 2.f), 5.f, 1.f);

        // ---- chips: one per knob, lit while the knob moves
        {
            const float cx0 = r.getRight() - chipsW - 8.f, cw = (chipsW - 6.f) * 0.5f, ch = (r.getHeight() - 14.f - 8.f) / 3.f;
            const int nAudShown = loop ? std::min(nLay, layersN) : layersN;
            const float lenUsed = loop ? loopSec : lenSec;
            const juce::String lab[6] = { "CHOP", "STABLE", "MUTATE", "STACK", "SPREAD", "MIX" };
            const juce::String val[6] = { juce::String((int) std::lround(kv[0] * 100.f)) + "%  /" + juce::String(nSl), juce::String((int) std::lround(kv[1] * 100.f)) + "%",
                                          kv[2] < 0.01f ? juce::String("off") : juce::String((int) std::lround(kv[2] * 100.f)) + "%",
                                          kv[3] < 0.01f ? juce::String("off") : kv[3] < 0.36f ? juce::String("-1 oct") : juce::String("-1 +1 oct"), juce::String((int) std::lround(spread * lenUsed * 1000.f)) + " ms",
                                          juce::String((int) std::lround(kv[5] * 100.f)) + "%" };
            for (int i = 0; i < 6; ++i)
            {
                const float f = fl(i);
                auto c = juce::Rectangle<float>(cx0 + (float) (i % 2) * (cw + 6.f), r.getY() + 7.f + (float) (i / 2) * (ch + 4.f), cw, ch);
                g.setColour(juce::Colours::white.withAlpha(0.05f)); g.fillRoundedRectangle(c, 4.f);
                if (f > 0.f) { g.setColour(ui::led.withAlpha(0.30f * f)); g.fillRoundedRectangle(c, 4.f); g.setColour(ui::led.withAlpha(0.8f * f)); g.drawRoundedRectangle(c.reduced(0.5f), 4.f, 1.f); }
                g.setColour(ui::ink.withAlpha(0.55f + 0.4f * f)); g.setFont(ui::F(9.0f * k, true));
                { auto in = c.reduced(9.f, 8.f); ui::dt(g, lab[i], in.removeFromTop(in.getHeight() * 0.36f), juce::Justification::centredLeft, false);
                  g.setColour(juce::Colour(0xfff4d9b6).withAlpha(0.85f + 0.15f * f)); g.setFont(ui::M(10.8f * k));
                  g.drawText(val[i], in.removeFromBottom(in.getHeight() * 0.7f), juce::Justification::centredLeft, false); }
            }
        }
        g.setColour(juce::Colours::white.withAlpha(0.14f)); g.drawRoundedRectangle(r.reduced(0.5f), 8.f, 1.f);
    }
    void mouseMove(const juce::MouseEvent& e) override
    {
        const auto mp = e.position / std::max(0.4f, uiScale); const bool h = clearR.contains(mp), h2 = rerollR.contains(mp);
        if (h != clearHot || h2 != rerollHot) { clearHot = h; rerollHot = h2; setMouseCursor(h || h2 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint(); }
    }
    void mouseExit(const juce::MouseEvent&) override { if (clearHot || rerollHot) { clearHot = rerollHot = false; repaint(); } }
    void mouseDown(const juce::MouseEvent& e) override { const auto mp = e.position / std::max(0.4f, uiScale); if (clearR.contains(mp)) { proc.looperViz().clearReq.store(true); grabT = 0.0; } else if (rerollR.contains(mp)) { proc.looperViz().reroll.store(true); grabT = juce::Time::getMillisecondCounterHiRes(); } }
private:
    // age the trace like the DSP ages the loop: dull (smoothing), crunch (steps)
    static void age(float* a, int n, float deg)
    {
        const int rad = (int) std::lround(deg * deg * 5.f), hold = 1 + (int) (deg * deg * 7.f);
        if (rad > 0)
        {
            float t[hps::LooperFx::Viz::NB];
            for (int i = 0; i < n; ++i) { float s = 0.f; for (int j = -rad; j <= rad; ++j) s += a[(i + j + n) % n]; t[i] = s / (float) (2 * rad + 1); }
            for (int i = 0; i < n; ++i) a[i] = t[i];
        }
        if (hold > 1) for (int i = 0; i < n; ++i) a[i] = a[i - i % hold];
    }
    void timerCallback() override
    {
        using V = hps::LooperFx::Viz;
        auto& v = proc.looperViz();
        const double now = juce::Time::getMillisecondCounterHiRes();
        bool need = false;
        for (int i = 0; i < 8; ++i)
        {
            const float c = kp[i]->load();
            if (first) prev[i] = c;
            else if (std::abs(c - prev[i]) > 1e-4f) { prev[i] = c; flashT[i] = now; need = true; }
        }
        first = false;
        const int gr = v.grabs.load(); if (gr != lastGrabs) { lastGrabs = gr; grabT = now; need = true; }
        const int head = v.liveHead.load(std::memory_order_acquire);
        if (head != lastHead)
        {
            lastHead = head; float m = 0.f;
            for (int i = 1; i <= 6; ++i) m = std::max(m, v.live[(head - i + 2 * V::LB) % V::LB].load(std::memory_order_relaxed));
            if (m > 5e-4f) lastSignal = now;
        }
        const bool on = onp->load() > 0.5f, loop = v.nLay.load() > 0;
        double lf = 0.0; for (double f : flashT) lf = std::max(lf, f);
        if (need || v.rec.load() != 0 || (loop && on) || (! loop && now - lastSignal < 5000.0) || now - lf < 1000.0 || now - grabT < 500.0) repaint();
    }
    HybridProcessor& proc;
    std::atomic<float>* kp[8] = {}; std::atomic<float>* onp = nullptr;
    float prev[8] = {}; double flashT[8] = {}; double grabT = 0.0, lastSignal = -1.0e9; int lastGrabs = 0, lastHead = -1; bool first = true, clearHot = false, rerollHot = false;
    juce::Rectangle<float> clearR, rerollR;
};
class XYPad : public juce::Component
{
public:
    XYPad(juce::AudioProcessorValueTreeState& a)
    {
        ax = std::make_unique<juce::ParameterAttachment>(*a.getParameter("s_morph"), [this](float v) { x = v; repaint(); });
        ay = std::make_unique<juce::ParameterAttachment>(*a.getParameter("s_y"), [this](float v) { y = v; repaint(); });
        ax->sendInitialUpdate(); ay->sendInitialUpdate();
    }
    void paint(juce::Graphics& g) override
    {
        auto r = sq();
        g.setColour(juce::Colour(0xff0f0c0b)); g.fillRoundedRectangle(r, 6.f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        for (int i = 1; i < 4; ++i) { g.drawVerticalLine((int) (r.getX() + r.getWidth() * i / 4.f), r.getY(), r.getBottom()); g.drawHorizontalLine((int) (r.getY() + r.getHeight() * i / 4.f), r.getX(), r.getRight()); }
        g.setColour(hairc()); g.drawRoundedRectangle(r, 6.f, 1.f);
        const float px = r.getX() + 8.f + x * (r.getWidth() - 16.f), py = r.getBottom() - 8.f - y * (r.getHeight() - 16.f);
        g.setColour(juce::Colours::white.withAlpha(0.18f)); g.drawHorizontalLine((int) py, r.getX(), r.getRight()); g.drawVerticalLine((int) px, r.getY(), r.getBottom());
        g.setColour(accent.withAlpha(0.9f)); g.drawEllipse(px - 12.f, py - 12.f, 24.f, 24.f, 1.4f);
        g.setColour(juce::Colour(0xfff6f4ef)); g.fillEllipse(px - 7.f, py - 7.f, 14.f, 14.f);
        g.setFont(F(11.f, true)); g.setColour(juce::Colours::white); ui::dt(g, "A", r.reduced(7.f, 5.f), juce::Justification::topLeft, false);
        g.setColour(juce::Colour(0xff7fd6d0)); ui::dt(g, "B", r.reduced(7.f, 5.f), juce::Justification::topRight, false);
        g.setColour(juce::Colours::white.withAlpha(0.45f)); g.setFont(F(10.f * ui::uiScale, true));
        ui::dt(g, "DRY", r.reduced(7.f, 5.f), juce::Justification::bottomLeft, false);
        ui::dt(g, "FX WET", r.reduced(7.f, 5.f), juce::Justification::centredBottom, false);
    }
    void mouseDown(const juce::MouseEvent& e) override { ax->beginGesture(); ay->beginGesture(); mouseDrag(e); }
    juce::Rectangle<float> sq() const { auto r = getLocalBounds().toFloat(); const float d = juce::jmin(r.getWidth(), r.getHeight()); return juce::Rectangle<float>(d, d).withCentre(r.getCentre()); }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        auto r = sq();
        ax->setValueAsPartOfGesture(juce::jlimit(0.f, 1.f, (e.position.x - r.getX() - 8.f) / (r.getWidth() - 16.f)));
        ay->setValueAsPartOfGesture(juce::jlimit(0.f, 1.f, 1.f - (e.position.y - r.getY() - 8.f) / (r.getHeight() - 16.f)));
    }
    void mouseUp(const juce::MouseEvent&) override { ax->endGesture(); ay->endGesture(); }
    void mouseDoubleClick(const juce::MouseEvent&) override { ax->setValueAsCompleteGesture(0.f); ay->setValueAsCompleteGesture(0.5f); }
private:
    std::unique_ptr<juce::ParameterAttachment> ax, ay; float x = 0.f, y = 0.5f;
};
// small dice button; left click = onClick, right click = onContext
class DiceButton : public juce::Button
{
public:
    explicit DiceButton(juce::Colour c = juce::Colour(0xfff6f4ef)) : juce::Button("dice"), col(c) {}
    std::function<void()> onContext;
    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced(2.f);
        const float d = juce::jmin(r.getWidth(), r.getHeight());
        r = juce::Rectangle<float>(d, d).withCentre(r.getCentre());
        g.setColour(down ? col.darker(0.3f) : (over ? col.brighter(0.15f) : col));
        g.fillRoundedRectangle(r, d * 0.22f);
        g.setColour(juce::Colours::black.withAlpha(0.35f)); g.drawRoundedRectangle(r, d * 0.22f, 1.f);
        g.setColour(juce::Colour(0xff1a1410));
        const float p = d * 0.09f, o = d * 0.27f;
        for (auto [dx, dy] : { std::pair<float, float> { -o, -o }, { o, -o }, { 0, 0 }, { -o, o }, { o, o } })
            g.fillEllipse(r.getCentreX() + dx - p, r.getCentreY() + dy - p, 2 * p, 2 * p);
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { if (onContext) onContext(); return; }
        juce::Button::mouseDown(e);
    }
private:
    juce::Colour col;
};

// chrome pedal footswitch bound to an on/off parameter, with its LED
class HitArea : public juce::Component
{
public:
    std::function<void()> onClick;
    std::function<void(juce::Point<int>)> onDrop;     // set: dragging the area and releasing elsewhere (point in the parent's coordinates)
    HitArea() { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void mouseUp(const juce::MouseEvent& e) override
    {
        if (onDrop && e.getDistanceFromDragStart() > 8) { onDrop(e.getEventRelativeTo(getParentComponent()).getPosition()); return; }
        if (e.mouseWasClicked() && onClick) onClick();
    }
};


// live LFO preview: shows the selected wave shapes scrolling at a (visually scaled) LFO rate, a dot rides the curve
class LfoScope : public juce::Component, private juce::Timer
{
public:
    explicit LfoScope(juce::AudioProcessorValueTreeState& a)
        : rate(a.getRawParameterValue("l_rate")), tri(a.getRawParameterValue("l_tri")), saw(a.getRawParameterValue("l_saw")), sq(a.getRawParameterValue("l_sq"))
    { setInterceptsMouseClicks(false, false); startTimerHz(30); }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(juce::Colours::black.withAlpha(0.22f)); g.fillRoundedRectangle(r, 4.f);
        g.setColour(juce::Colours::white.withAlpha(0.10f)); g.drawRoundedRectangle(r.reduced(0.5f), 4.f, 1.f);
        g.setColour(juce::Colours::white.withAlpha(0.10f)); g.drawHorizontalLine((int) r.getCentreY(), r.getX() + 4.f, r.getRight() - 4.f);
        const bool t = tri->load() > .5f, s = saw->load() > .5f, q = sq->load() > .5f;
        auto in = r.reduced(6.f, 4.f);
        auto wave = [&](float ph) { float v = 0.f; if (t) v += 1.f - 4.f * std::fabs(ph - .5f); if (s) v += 1.f - 2.f * ph; if (q) v += ph < .5f ? 1.f : -1.f; return juce::jlimit(-1.f, 1.f, v); };
        const float cps = 0.25f + 1.5f * rate->load();
        const float ph0 = std::fmod((float) (juce::Time::getMillisecondCounterHiRes() * 0.001) * cps, 1.f);
        const int n = juce::jmax(8, (int) in.getWidth());
        juce::Path p;
        for (int i = 0; i <= n; ++i)
        {
            const float u = (float) i / (float) n;
            const float ph = std::fmod(u * 2.f + ph0 + 1.f, 1.f);
            const float x = in.getX() + u * in.getWidth(), y = in.getCentreY() - wave(ph) * in.getHeight() * 0.5f;
            if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
        }
        g.setColour(juce::Colours::white.withAlpha(0.85f)); g.strokePath(p, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved));
        const float dx = in.getX() + in.getWidth() * 0.22f, dph = std::fmod(0.22f * 2.f + ph0 + 1.f, 1.f);
        const float dy = in.getCentreY() - wave(dph) * in.getHeight() * 0.5f;
        g.setColour(juce::Colour(0xffd8693a).withAlpha(0.35f)); g.fillEllipse(dx - 5.f, dy - 5.f, 10.f, 10.f);
        g.setColour(juce::Colour(0xffd8693a)); g.fillEllipse(dx - 2.5f, dy - 2.5f, 5.f, 5.f);
    }
private:
    void timerCallback() override { if (isShowing()) repaint(); }
    std::atomic<float> *rate, *tri, *saw, *sq;
};

// slow breathing factor for lit LEDs (0.8 .. 1.0)
inline float breath() { return 0.9f + 0.1f * std::sin((float) (juce::Time::getMillisecondCounterHiRes() * 0.0035)); }

class FootSwitch : public juce::ToggleButton
{
public:
    FootSwitch(juce::AudioProcessorValueTreeState& a, const juce::String& id, juce::Colour ledCol)
        : juce::ToggleButton(), ledc(ledCol)
    {
        att = std::make_unique<juce::ButtonParameterAttachment>(*a.getParameter(id), *this);
    }
    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat();
        const bool on = getToggleState();
        const float ld = juce::jmin(7.f, r.getHeight() * 0.18f);
        auto lr = juce::Rectangle<float>(ld, ld).withCentre({ r.getCentreX(), r.getY() + ld * 0.7f });
        if (on) { g.setColour(ledc.withAlpha(0.35f * breath())); g.fillEllipse(lr.expanded(ld * (0.35f + 0.25f * breath()))); }
        g.setColour(on ? ledc.withMultipliedBrightness(0.85f + 0.15f * breath()) : juce::Colours::white.withAlpha(0.16f)); g.fillEllipse(lr);
        const float d = juce::jmin(r.getWidth(), r.getHeight() - ld * 1.8f) * 0.98f;
        auto c = juce::Rectangle<float>(d, d).withCentre({ r.getCentreX(), r.getBottom() - d * 0.5f - 1.f });
        for (int i = 0; i < 5; ++i) { g.setColour(juce::Colours::black.withAlpha(0.12f)); g.fillEllipse(c.translated(0, (1.4f + (float) i * 0.8f)).expanded((float) i * 0.8f)); }
        // chrome bezel, black rubber dome, specular
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff0f0f2), c.getX(), c.getY(), juce::Colour(0xff4a4a50), c.getX(), c.getBottom(), false));
        g.fillEllipse(c);
        auto dome = c.reduced(d * 0.09f).translated(0, down ? 0.8f : 0.f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3a3a3f), dome.getX() + dome.getWidth() * 0.35f, dome.getY() + dome.getHeight() * 0.2f, juce::Colour(0xff09090b), dome.getRight(), dome.getBottom(), true));
        g.fillEllipse(dome);
        g.setColour(juce::Colours::white.withAlpha(over ? 0.26f : 0.12f)); g.drawEllipse(dome.reduced(d * 0.12f), 0.9f);
        juce::Path hl; hl.addCentredArc(dome.getCentreX(), dome.getCentreY(), dome.getWidth() * 0.5f - 0.6f, dome.getHeight() * 0.5f - 0.6f, 0.f, -2.4f, -0.8f, true);
        g.setColour(juce::Colours::white.withAlpha(0.30f)); g.strokePath(hl, juce::PathStrokeType(1.f));
    }
private:
    juce::Colour ledc;
    std::unique_ptr<juce::ButtonParameterAttachment> att;
};


// small round power LED button (FX slots)
class PowerLed : public juce::ToggleButton
{
public:
    PowerLed(juce::AudioProcessorValueTreeState& a, const juce::String& id)
    {
        att = std::make_unique<juce::ButtonParameterAttachment>(*a.getParameter(id), *this);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    void paintButton(juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat();
        const float th = juce::jmin(r.getHeight(), r.getWidth() / 1.8f);
        auto tr = juce::Rectangle<float>(th * 1.8f, th).withCentre(r.getCentre());
        appleSwitch(g, tr, animTo(anim, this, getToggleState() ? 1.f : 0.f, *this), over);
    }
private:
    std::map<const juce::Component*, float> anim;
    std::unique_ptr<juce::ButtonParameterAttachment> att;
};

// 8 DIP switches: 1-6 route the shared modulation (LFO or envelope follower) to knob 1-6, 7 flips polarity, 8 picks the source
class DipBank : public juce::Component
{
public:
    DipBank(juce::AudioProcessorValueTreeState& a, const juce::String& pre, juce::Colour printCol) : print(printCol)
    {
        for (int i = 0; i < 8; ++i)
        {
            par[i] = a.getParameter(pre + "d" + juce::String(i + 1));
            att[i] = std::make_unique<juce::ParameterAttachment>(*par[i], [this](float) { repaint(); });
            att[i]->sendInitialUpdate();
        }
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    void setInk(juce::Colour c) { print = c; repaint(); }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(juce::Colours::black.withAlpha(0.45f)); g.fillRoundedRectangle(r, 2.5f);
        const float cw = r.getWidth() / 8.f;
        for (int i = 0; i < 8; ++i)
        {
            auto c = juce::Rectangle<float>(r.getX() + cw * (float) i, r.getY(), cw, r.getHeight()).reduced(1.6f, 1.6f);
            const bool on = par[i]->getValue() > 0.5f;
            g.setColour(juce::Colours::black.withAlpha(0.55f)); g.fillRoundedRectangle(c, 1.5f);
            const float lh = c.getHeight() * 0.5f;
            auto lever = juce::Rectangle<float>(c.getX() + 1.f, on ? c.getY() + 0.5f : c.getBottom() - lh - 0.5f, c.getWidth() - 2.f, lh);
            g.setColour(on ? accent : juce::Colours::white.withAlpha(0.85f));
            g.fillRoundedRectangle(lever, 1.2f);
            juce::String t = i < 6 ? juce::String(i + 1) : i == 6 ? (on ? "-" : "+") : (on ? "E" : "L");
            g.setColour(on ? juce::Colours::white : juce::Colour(0xff1a1410)); g.setFont(F(c.getHeight() * 0.55f, true));
            ui::dt(g, t, lever, juce::Justification::centred, false);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const int i = juce::jlimit(0, 7, (int) (e.position.x / (getWidth() / 8.f)));
        par[i]->beginChangeGesture(); par[i]->setValueNotifyingHost(par[i]->getValue() > 0.5f ? 0.f : 1.f); par[i]->endChangeGesture();
    }
private:
    juce::Colour print;
    juce::RangedAudioParameter* par[8] = {};
    std::unique_ptr<juce::ParameterAttachment> att[8];
};

// header LCD: < preset name > with type/tags and a favourite star
class PresetDisplay : public juce::Component
{
public:
    explicit PresetDisplay(HybridProcessor& p) : proc(p) {}
    std::function<void()> onBrowse;
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(lcd_()); g.fillRoundedRectangle(r, 6.f);
        g.setColour(hairc()); g.drawRoundedRectangle(r, 6.f, 1.f);
        const int i = proc.currentIndex();
        const hps::Preset* pr = i >= 0 ? &proc.lib.presets[(size_t) i] : nullptr;
        g.setColour(juce::Colour(0x99ffffff));
        auto tri = [&](float cx, float dir) { juce::Path t; t.addTriangle(cx - 5.f * dir, r.getCentreY(), cx + 4.f * dir, r.getCentreY() - 6.f, cx + 4.f * dir, r.getCentreY() + 6.f); g.fillPath(t); };
        tri(18.f, 1.f); tri(r.getRight() - 54.f, -1.f);
        g.setColour(juce::Colour(0xffffffff)); g.setFont(F(17.f, true));
        ui::dt(g, pr ? pr->name : (proc.currentPreset.isNotEmpty() ? proc.currentPreset : juce::String("-")),
                   juce::Rectangle<float>(40.f, 2.f, r.getWidth() - 100.f, r.getHeight() * 0.58f), juce::Justification::centred, true);
        if (pr != nullptr)
        {
            g.setColour(juce::Colour(0x99ffffff)); g.setFont(F(11.f * ui::uiScale, true));
            ui::dt(g, (pr->type + (pr->user ? "  |  USER" : "") + (pr->tags.isNotEmpty() ? "  |  " + pr->tags.replace("_", " ") : juce::String())).toUpperCase(),
                       juce::Rectangle<float>(40.f, r.getHeight() * 0.58f, r.getWidth() - 100.f, r.getHeight() * 0.36f), juce::Justification::centred, true);
            const bool fav = proc.lib.isFav(pr->name);
            auto st = starPath(r.getRight() - 24.f, r.getCentreY(), 9.5f);
            g.setColour(fav ? juce::Colour(0xffffc83d) : juce::Colour(0xff4a3a30));
            if (fav) g.fillPath(st); else g.strokePath(st, juce::PathStrokeType(1.4f));
        }
    }
    static juce::Path starPath(float cx, float cy, float rad)
    {
        juce::Path p; p.addStar({ cx, cy }, 5, rad * 0.45f, rad, -juce::MathConstants<float>::halfPi); return p;
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.x < 36) proc.stepPreset(-1);
        else if (e.x > getWidth() - 72 && e.x < getWidth() - 38) proc.stepPreset(1);
        else if (e.x >= getWidth() - 38) { const int i = proc.currentIndex(); if (i >= 0) { proc.lib.toggleFav(proc.lib.presets[(size_t) i].name); ++proc.presetVersion; } }
        else if (onBrowse) onBrowse();
        repaint();
    }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { proc.stepPreset(w.deltaY > 0 ? -1 : 1); repaint(); }
private:
    HybridProcessor& proc;
};

// full-panel preset browser: type list, tag chips, search, favourites
class LibraryBrowser : public juce::Component, private juce::ListBoxModel
{
public:
    explicit LibraryBrowser(HybridProcessor& p) : proc(p)
    {
        list.setModel(this);
        list.setRowHeight(28);
        list.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        list.setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible(list);
        search.setTextToShowWhenEmpty("search name, type, tag ...", juce::Colour(0x80ffffff));
        search.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff1a120e));
        search.setColour(juce::TextEditor::textColourId, juce::Colour(0xffffffff));
        search.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff4a3a30));
        search.setFont(F(14.f, true));
        search.onTextChange = [this] { proc.filter.search = search.getText(); rebuild(); };
        addAndMakeVisible(search);
        style(allBtn); style(favBtn); style(closeBtn); style(clearBtn);
        allBtn.onClick = [this] { proc.filter = {}; search.setText("", false); refresh(); };
        favBtn.setClickingTogglesState(true);
        favBtn.onClick = [this] { proc.filter.favOnly = favBtn.getToggleState(); rebuild(); };
        closeBtn.onClick = [this] { if (onClose) onClose(); };
        clearBtn.onClick = [this] { proc.filter.tags.clear(); refresh(); };
        for (auto* b : { &allBtn, &favBtn, &closeBtn, &clearBtn }) addAndMakeVisible(b);
    }
    std::function<void()> onClose;
    void drawerClosed() {}

    void refresh()      // rebuild type + tag buttons (library changed) and the list
    {
        typeBtns.clear(); tagBtns.clear();
        for (auto& t : proc.lib.types())
        {
            auto* b = typeBtns.add(new juce::TextButton(t));
            style(*b); b->setClickingTogglesState(false);
            b->onClick = [this, t] { proc.filter.type = proc.filter.type == t ? juce::String() : t; refresh(); };
            addAndMakeVisible(b);
        }
        for (auto& t : proc.lib.tagsByCount(30))
        {
            auto* b = tagBtns.add(new juce::TextButton(t.replace("_", " ")));
            style(*b); b->setClickingTogglesState(false);
            b->onClick = [this, t] { auto& f = proc.filter.tags; if (f.contains(t)) f.removeString(t); else f.add(t); refresh(); };
            addAndMakeVisible(b);
        }
        search.setText(proc.filter.search, false);
        favBtn.setToggleState(proc.filter.favOnly, juce::dontSendNotification);
        rebuild(); resized();
    }
    void rebuild()
    {
        rows = proc.visiblePresets();
        if (proc.filter.type.isEmpty() && proc.filter.search.isEmpty())      // "ALL": shuffled and interleaved by type, so no 200 pads in a row
        {
            std::map<juce::String, std::vector<int>> byType;
            for (int i : rows) byType[proc.lib.presets[(size_t) i].type].push_back(i);
            std::mt19937 rng(shuffleSeed);
            for (auto& kv : byType) std::shuffle(kv.second.begin(), kv.second.end(), rng);
            std::vector<std::pair<juce::String, size_t>> order; for (auto& kv : byType) order.push_back({ kv.first, 0 });
            std::vector<int> out; out.reserve(rows.size());
            for (bool any = true; any;)
            {
                any = false;
                std::shuffle(order.begin(), order.end(), rng);
                for (auto& o : order) { auto& v = byType[o.first]; if (o.second < v.size()) { out.push_back(v[o.second++]); any = true; } }
            }
            rows = out;
        }
        list.updateContent(); list.repaint();
        const int cur = proc.currentIndex();
        for (int i = 0; i < (int) rows.size(); ++i) if (rows[(size_t) i] == cur) { list.scrollToEnsureRowIsOnscreen(i); break; }
        for (auto* b : typeBtns) b->setColour(juce::TextButton::buttonColourId, b->getButtonText() == proc.filter.type ? juce::Colour(0xffd8693a) : juce::Colour(0xff2c211b));
        for (auto* b : tagBtns) b->setColour(juce::TextButton::buttonColourId, proc.filter.tags.contains(b->getButtonText().replace(" ", "_")) ? juce::Colour(0xffd8693a) : juce::Colour(0xff2c211b));
        favBtn.setColour(juce::TextButton::buttonColourId, proc.filter.favOnly ? juce::Colour(0xffd8693a) : juce::Colour(0xff2c211b));
        repaint();
    }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        for (int i = 0; i < 6; ++i) { g.setColour(juce::Colours::black.withAlpha(0.10f)); g.fillRoundedRectangle(r.expanded((float) i * 2.f).translated(-3.f * (float) i, 0.f), 14.f); }
        g.setColour(juce::Colour(0xff130e0c)); g.fillRoundedRectangle(r, 12.f);
        g.setColour(juce::Colours::white.withAlpha(0.10f)); g.drawRoundedRectangle(r.reduced(0.5f), 12.f, 1.f);
        g.setFont(F(11.f, true)); g.setColour(juce::Colour(0x99ffffff));
        ui::dt(g, "TYPE", juce::Rectangle<float>(14.f, 54.f, 150.f, 16.f), juce::Justification::centredLeft, false);
        g.setFont(M(11.f)); g.setColour(juce::Colour(0xfff4d9b6));
        g.drawText(juce::String((int) rows.size()) + " / " + juce::String((int) proc.lib.presets.size()), juce::Rectangle<float>(14.f, r.getBottom() - 62.f, 160.f, 16.f), juce::Justification::centredLeft, false);
        g.setColour(juce::Colours::white.withAlpha(0.08f)); g.drawVerticalLine(184, 50.f, r.getBottom() - 12.f);
    }
    void resized() override
    {
        const int w = getWidth(), h = getHeight();
        search.setBounds(196, 12, 220, 28);
        closeBtn.setBounds(w - 98, 12, 84, 28);
        allBtn.setBounds(14, 12, 80, 28); favBtn.setBounds(100, 12, 74, 28);
        int y = 74;
        for (auto* b : typeBtns) { b->setBounds(14, y, 160, 26); y += 30; }
        // tag chips, wrapped
        int x = 196, ty = 48; const int chipH = 24, maxX = w - 14;
        for (auto* b : tagBtns)
        {
            juce::GlyphArrangement ga; ga.addLineOfText(F(12.f, true), b->getButtonText(), 0.f, 0.f);
            const int bw = 22 + (int) ga.getBoundingBox(0, -1, true).getWidth();
            if (x + bw > maxX) { x = 196; ty += chipH + 4; }
            b->setBounds(x, ty, bw, chipH); x += bw + 5;
        }
        clearBtn.setBounds(14, h - 40, 160, 26);
        list.setBounds(194, ty + chipH + 10, w - 194 - 10, h - (ty + chipH + 10) - 10);
    }
    bool keyPressed(const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; } return false; }

private:
    HybridProcessor& proc;
    juce::ListBox list;
    juce::TextEditor search;
    juce::TextButton allBtn { "All" }, favBtn { "Favs" }, closeBtn { "Close" }, clearBtn { "Clear tags" };
    PanelLNF tlnf;
    juce::OwnedArray<juce::TextButton> typeBtns, tagBtns;
    std::vector<int> rows;
    unsigned shuffleSeed = (unsigned) juce::Time::currentTimeMillis();

    static void style(juce::TextButton& b)
    {
        b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2c211b));
        b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffffffff));
        b.setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffffff));
    }
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        if (row < 0 || row >= (int) rows.size()) return;
        const auto& p = proc.lib.presets[(size_t) rows[(size_t) row]];
        const bool cur = p.name == proc.currentPreset;
        if (cur) { g.setColour(juce::Colour(0x44e8782a)); g.fillRect(0, 0, w, h); }
        else if (selected || row % 2) { g.setColour(juce::Colour(0x14ffffff)); g.fillRect(0, 0, w, h); }
        auto st = PresetDisplay::starPath(20.f, h * 0.5f, 8.f);
        g.setColour(proc.lib.isFav(p.name) ? juce::Colour(0xffffc83d) : juce::Colour(0xff4a3a30));
        if (proc.lib.isFav(p.name)) g.fillPath(st); else g.strokePath(st, juce::PathStrokeType(1.3f));
        g.setColour(cur ? juce::Colours::white : juce::Colour(0xffffffff)); g.setFont(F(15.f, true));
        ui::dt(g, p.name, 44, 0, w - 44 - 110, h, juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffd8693a)); g.setFont(M(11.5f * ui::uiScale));
        g.drawText(p.type.toUpperCase() + (p.user ? " USER" : ""), w - 104, 0, 96, h, juce::Justification::centredRight, true);
    }
    void listBoxItemClicked(int row, const juce::MouseEvent& e) override
    {
        if (row < 0 || row >= (int) rows.size()) return;
        const int idx = rows[(size_t) row];
        if (e.mods.isPopupMenu())
        {
            if (! proc.lib.presets[(size_t) idx].user) return;
            juce::PopupMenu m; m.addItem(1, "Delete user preset");
            m.showMenuAsync({}, [this, idx](int r) { if (r == 1) { proc.lib.removeUser(idx); ++proc.presetVersion; refresh(); } });
            return;
        }
        if (e.x < 38) { proc.lib.toggleFav(proc.lib.presets[(size_t) idx].name); rebuild(); ++proc.presetVersion; return; }
        proc.loadPreset(idx);
        list.repaint();
    }
    void listBoxItemDoubleClicked(int, const juce::MouseEvent&) override { if (onClose) onClose(); }
    void returnKeyPressed(int row) override { if (row >= 0 && row < (int) rows.size()) proc.loadPreset(rows[(size_t) row]); }
    void selectedRowsChanged(int) override {}
};
} // namespace ui


// tiny scene: cowboy skeleton at a saloon upright piano, seen from behind-left (~70 deg). Held keys (UI keyboard or host MIDI)
// light up softly and the skeleton's hands follow them.
class SkelPiano : public juce::Component, private juce::Timer
{
public:
    explicit SkelPiano(juce::MidiKeyboardState& st) : state(st) { setInterceptsMouseClicks(false, false); startTimerHz(30); }
    void paint(juce::Graphics& g) override
    {
        const float sc = (float) getHeight() / 42.f, w = (float) getWidth() / sc;
        g.addTransform(juce::AffineTransform::scale(sc));
        using Pt = juce::Point<float>;
        const float X0 = w * 0.40f, Y0 = 40.f, Lx = 40.f, Ly = -6.f, Dx = -24.f, Dy = -2.f, PH = 31.f, KH = 15.f;
        auto P = [&](float u, float d, float hh) { return Pt(X0 + u * Lx + d * Dx, Y0 + u * Ly + d * Dy - hh); };
        auto poly = [&](std::initializer_list<Pt> pts, bool close = true)
        { juce::Path p; bool first = true; for (auto q : pts) { if (first) p.startNewSubPath(q); else p.lineTo(q); first = false; } if (close) p.closeSubPath(); return p; };
        const juce::Colour line = ui::ink.withAlpha(0.46f);
        g.setColour(ui::ink.withAlpha(0.06f));
        g.fillPath(poly({ P(0, 0, 0), P(0, 1, 0), P(0, 1, PH), P(0, 0, PH), P(0, 0, KH), P(0, -0.26f, KH), P(0, -0.26f, KH - 4.f), P(0, 0, KH - 4.f) }));
        // side profile (visible end of the piano): case, keyslip, legs
        g.setColour(line);
        g.strokePath(poly({ P(0, 1, 0), P(0, 1, PH), P(0, 0, PH), P(0, 0, KH), P(0, -0.26f, KH), P(0, -0.26f, KH - 4.f), P(0, 0, KH - 4.f), P(0, 0, 0) }), juce::PathStrokeType(0.8f));
        g.drawLine({ P(0, 0.0f, PH - 3.f), P(0, 1.f, PH - 3.f) }, 0.5f);                                        // cornice line
        g.strokePath(poly({ P(0, 0.3f, 5.f), P(0, 0.8f, 5.f), P(0, 0.8f, 10.f), P(0, 0.3f, 10.f) }), juce::PathStrokeType(0.5f));  // carved panel
        // front face: upper case with music panel, lower board
        g.strokePath(poly({ P(0, 0, 0), P(1, 0, 0), P(1, 0, PH), P(0, 0, PH) }), juce::PathStrokeType(0.8f));
        g.drawLine({ P(0, 0, PH - 3.f), P(1, 0, PH - 3.f) }, 0.5f);
        g.strokePath(poly({ P(0.12f, 0, KH + 3.f), P(0.88f, 0, KH + 3.f), P(0.88f, 0, PH - 5.f), P(0.12f, 0, PH - 5.f) }), juce::PathStrokeType(0.5f));
        g.strokePath(poly({ P(0.5f, 0, KH + 5.f), P(0.62f, 0, KH + 8.f), P(0.5f, 0, KH + 11.f), P(0.38f, 0, KH + 8.f) }), juce::PathStrokeType(0.5f));
        g.drawLine({ P(0, 0, 3.f), P(1, 0, 3.f) }, 0.5f);
        // candle sconces on the case front (saloon style) with a little flicker
        for (float u : { 0.04f, 0.96f })
        {
            const auto b = P(u, 0, PH - 9.f), t = P(u, -0.22f, PH - 7.f);
            g.drawLine({ b, t }, 0.6f); g.drawLine({ t, t.translated(0.f, -1.6f) }, 0.6f);
            g.setColour(ui::accent.withAlpha(0.5f + 0.2f * std::sin(phase * 1.7f + u * 9.f))); g.fillEllipse(t.x - 0.7f, t.y - 3.2f, 1.4f, 1.9f);
            g.setColour(line);
        }
        // pedals + legs
        g.drawLine({ P(0.3f, -0.15f, 1.f), P(0.3f, -0.15f, 0.f) }, 0.7f); g.drawLine({ P(0.7f, -0.15f, 1.f), P(0.7f, -0.15f, 0.f) }, 0.7f);
        // keys on the keyslip
        static const int widx[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
        static const bool blk[12] = { 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0 };
        const float kw = 1.f / 14.f;
        for (int i = 0; i < 24; ++i)
            if (!blk[i % 12])
            {
                const float u0 = kw * (float) (widx[i % 12] + 7 * (i / 12));
                auto q = poly({ P(u0 + 0.004f, -0.25f, KH), P(u0 + kw - 0.004f, -0.25f, KH), P(u0 + kw - 0.004f, 0, KH), P(u0 + 0.004f, 0, KH) });
                g.setColour(ui::ink.withAlpha(0.30f)); g.fillPath(q);
                if (lvl[i] > 0.02f) { g.setColour(ui::accent.withAlpha(0.85f * lvl[i])); g.fillPath(q); }
            }
        for (int i = 0; i < 24; ++i)
            if (blk[i % 12])
            {
                const float u0 = kw * (float) (widx[i % 12] + 7 * (i / 12)) + kw * 0.68f;
                auto q = poly({ P(u0, -0.15f, KH + 0.8f), P(u0 + kw * 0.6f, -0.15f, KH + 0.8f), P(u0 + kw * 0.6f, 0, KH + 0.8f), P(u0, 0, KH + 0.8f) });
                g.setColour(juce::Colour(0xff0d0908)); g.fillPath(q);
                if (lvl[i] > 0.02f) { g.setColour(ui::accent.withAlpha(0.9f * lvl[i])); g.fillPath(q); }
            }
        // skeleton: seen from behind-left, sitting on a stool, facing the piano (to the left)
        g.setColour(line);
        const float bob = std::sin(phase) * 0.6f * act;
        const float sx = P(0.5f, -1.05f, 0).x + 14.f;
        const Pt pelvis(sx, 30.f), neck(sx - 2.f, 19.f + bob), skull(sx - 3.f, 12.f + bob);
        g.drawLine(sx - 6.f, 32.f, sx + 5.f, 32.f, 0.9f);                                          // stool seat
        g.drawLine(sx - 4.f, 32.f, sx - 5.f, 41.f, 0.6f); g.drawLine(sx + 3.f, 32.f, sx + 4.f, 41.f, 0.6f);
        g.drawEllipse(pelvis.x - 3.4f, pelvis.y - 2.2f, 6.8f, 3.6f, 0.7f);                         // pelvis
        juce::Path spine; spine.startNewSubPath(pelvis); spine.quadraticTo(sx + 1.f, 25.f, neck.x, neck.y);
        g.strokePath(spine, juce::PathStrokeType(0.9f));
        for (int i = 0; i < 3; ++i) g.drawLine(sx - 1.f - 3.2f + (float) i * 0.3f, 22.f + 2.6f * (float) i, sx - 1.f + 3.6f - (float) i * 0.3f, 21.f + 2.6f * (float) i - 0.3f, 0.55f);   // ribs
        const Pt shN(neck.x - 5.2f, neck.y + 1.4f), shF(neck.x + 5.f, neck.y - 1.f);               // near (left) and far (right) shoulder
        g.drawLine({ shN, shF }, 0.9f);
        g.drawEllipse(skull.x - 4.2f, skull.y - 4.2f, 8.4f, 8.4f, 0.8f);                           // skull seen from behind
        g.drawLine(skull.x - 1.5f, skull.y + 3.6f, skull.x + 1.5f, skull.y + 3.6f, 0.7f);
        g.drawLine(skull.x - 8.f, skull.y - 3.6f, skull.x + 7.f, skull.y - 3.9f, 0.9f);              // hat brim
        juce::Path crown; crown.startNewSubPath(skull.x - 3.4f, skull.y - 3.6f); crown.lineTo(skull.x - 3.f, skull.y - 8.f); crown.lineTo(skull.x + 3.f, skull.y - 8.2f); crown.lineTo(skull.x + 3.4f, skull.y - 3.8f);
        g.strokePath(crown, juce::PathStrokeType(0.8f));
        for (int side = 0; side < 2; ++side)                                                       // arms to the keys
        {
            const Pt sh = side ? shF : shN, hd = P(hand[side], -0.12f, KH);
            const Pt el((sh.x + hd.x) * 0.5f + (side ? 1.5f : -1.f), (sh.y + hd.y) * 0.5f + (side ? 0.f : 3.f));
            g.drawLine({ sh, el }, 0.9f); g.drawLine({ el, Pt(hd.x, hd.y - dip[side] * 0.f - 0.8f + dip[side] * 0.8f) }, 0.9f);
            g.fillEllipse(hd.x - 1.1f, hd.y - 1.5f, 2.2f, 2.2f); g.fillEllipse(el.x - 0.8f, el.y - 0.8f, 1.6f, 1.6f);
        }
        const Pt knee(sx - 13.f, 30.f);                                                            // legs forward to the pedals
        g.drawLine(pelvis.x - 1.f, pelvis.y, knee.x, knee.y, 0.9f); g.drawLine(knee.x, knee.y, knee.x - 1.f, 40.f, 0.9f); g.drawLine(knee.x - 1.f, 40.f, knee.x - 4.f, 40.f, 0.9f);
    }
private:
    void timerCallback() override
    {
        int lo = -1, hi = -1;
        std::array<float, 24> want {};
        for (int n = 0; n < 128; ++n)
            if (state.isNoteOnForChannels(0xffff, n)) { const int i = ((n - 36) % 24 + 24) % 24; want[(size_t) i] = 1.f; if (lo < 0 || i < lo) lo = i; if (hi < 0 || i > hi) hi = i; }
        for (int i = 0; i < 24; ++i) { glow[i] = want[(size_t) i] > 0.f ? 1.f : glow[i] * 0.84f; lvl[i] = glow[i] < 0.02f ? 0.f : glow[i]; }
        static const int widx[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
        auto keyU = [&](int semi) { return ((float) (widx[semi % 12] + 7 * (semi / 12)) + 0.5f) / 14.f; };
        const float tgt[2] = { lo >= 0 ? keyU(lo) : 0.3f, hi >= 0 ? keyU(hi) : 0.7f };
        for (int k = 0; k < 2; ++k) { hand[k] += (tgt[k] - hand[k]) * 0.3f; dip[k] += ((lo >= 0 ? 1.f : 0.f) - dip[k]) * 0.4f; }
        act += ((lo >= 0 ? 1.f : 0.f) - act) * 0.1f; phase += 0.2f;
        repaint();
    }
    juce::MidiKeyboardState& state;
    float lvl[24] {}, glow[24] {}, hand[2] { 0.3f, 0.7f }, dip[2] {}, act = 0.f, phase = 0.f;
};

namespace ui
{
// dim layer behind the slide-over drawer: click closes it
class DrawerScrim : public juce::Component
{
public:
    std::function<void()> onClick;
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colours::black.withAlpha(0.38f)); }
    void mouseDown(const juce::MouseEvent&) override { if (onClick) onClick(); }
};

// command palette: type to find presets or actions, arrows + enter
class CommandPalette : public juce::Component, private juce::ListBoxModel
{
public:
    struct Action { juce::String label, hint; std::function<void()> run; };
    explicit CommandPalette(HybridProcessor& p) : proc(p)
    {
        search.setTextToShowWhenEmpty("Search presets and actions", juce::Colour(0x70ffffff));
        search.setColour(juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
        search.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        search.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        search.setColour(juce::TextEditor::textColourId, juce::Colours::white);
        search.setFont(F(17.f, true));
        search.onTextChange = [this] { rebuild(); };
        search.onEscapeKey = [this] { close(); };
        search.onReturnKey = [this] { runSelected(); };
        search.setInputRestrictions(0);
        addAndMakeVisible(search);
        list.setModel(this); list.setRowHeight(38);
        list.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        list.setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        list.setWantsKeyboardFocus(false);
        addAndMakeVisible(list);
        setWantsKeyboardFocus(false);
        search.addKeyListener(&keys);
    }
    ~CommandPalette() override { search.removeKeyListener(&keys); }
    std::vector<Action> actions;
    std::function<void()> onClose;
    void setQuery(const juce::String& q) { search.setText(q, true); }
    void open() { search.setText("", false); rebuild(); setVisible(true); toFront(true); search.grabKeyboardFocus(); }
    void close() { setVisible(false); if (onClose) onClose(); }
    juce::Rectangle<int> panel() const { const int pw = juce::jmin(getWidth() - 40, 600); return juce::Rectangle<int>(pw, 62 + juce::jmax(1, (int) items.size()) * 38 + 10).withCentre({ getWidth() / 2, 0 }).withY(74); }
    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colours::black.withAlpha(0.50f));
        auto p = panel().toFloat();
        for (int i = 0; i < 8; ++i) { g.setColour(juce::Colours::black.withAlpha(0.10f)); g.fillRoundedRectangle(p.expanded((float) i * 2.5f).translated(0.f, (float) i * 1.5f), 16.f + (float) i); }
        g.setColour(juce::Colour(0xff17110f)); g.fillRoundedRectangle(p, 16.f);
        g.setColour(juce::Colours::white.withAlpha(0.12f)); g.drawRoundedRectangle(p.reduced(0.5f), 16.f, 1.f);
        g.drawHorizontalLine((int) p.getY() + 54, p.getX() + 14.f, p.getRight() - 14.f);
        // magnifier
        const float mx = p.getX() + 26.f, my = p.getY() + 28.f;
        g.setColour(juce::Colours::white.withAlpha(0.5f)); g.drawEllipse(mx - 7.f, my - 7.f, 12.f, 12.f, 1.6f); g.drawLine(mx + 3.f, my + 3.f, mx + 8.f, my + 8.f, 1.8f);
        g.setFont(M(11.5f * ui::uiScale)); g.setColour(juce::Colours::white.withAlpha(0.4f));
        g.drawText("ESC", juce::Rectangle<float>(p.getRight() - 56.f, p.getY() + 18.f, 42.f, 20.f), juce::Justification::centredRight, false);
    }
    void resized() override
    {
        auto p = panel();
        search.setBounds(p.getX() + 44, p.getY() + 10, p.getWidth() - 110, 36);
        list.setBounds(p.getX() + 8, p.getY() + 60, p.getWidth() - 16, p.getHeight() - 66);
    }
    void mouseDown(const juce::MouseEvent& e) override { if (! panel().contains(e.getPosition())) close(); }
    void moveSel(int d) { if (items.empty()) return; sel = juce::jlimit(0, (int) items.size() - 1, sel + d); list.selectRow(sel); }
    void runSelected() { if (sel >= 0 && sel < (int) items.size()) { auto it = items[(size_t) sel]; close(); it(); } }

private:
    struct Keys : juce::KeyListener
    {
        CommandPalette& o; explicit Keys(CommandPalette& p) : o(p) {}
        bool keyPressed(const juce::KeyPress& k, juce::Component*) override
        {
            if (k == juce::KeyPress::downKey) { o.moveSel(1); return true; }
            if (k == juce::KeyPress::upKey) { o.moveSel(-1); return true; }
            return false;
        }
    } keys { *this };

    void rebuild()
    {
        items.clear(); labels.clear(); hints.clear(); kinds.clear();
        const auto q = search.getText().trim().toLowerCase();
        const auto toks = juce::StringArray::fromTokens(q, " ", "");
        auto add = [&](const juce::String& l, const juce::String& hnt, int kind, std::function<void()> fn) { labels.add(l); hints.add(hnt); kinds.push_back(kind); items.push_back(std::move(fn)); };
        for (auto& a : actions)
        {
            bool ok = true; const auto hay = a.label.toLowerCase();
            for (auto& t : toks) if (! hay.contains(t)) ok = false;
            if (ok && (q.isNotEmpty() || labels.size() < 6)) add(a.label, a.hint, 1, a.run);
        }
        if (q.isNotEmpty())
        {
            std::vector<std::pair<int, int>> hits;
            for (int i = 0; i < (int) proc.lib.presets.size(); ++i)
            {
                const auto& p = proc.lib.presets[(size_t) i];
                const auto nm = p.name.toLowerCase(); const auto hay = nm + " " + p.type.toLowerCase() + " " + p.tags.toLowerCase().replace("_", " ");
                bool ok = true; for (auto& t : toks) if (! hay.contains(t)) ok = false;
                if (! ok) continue;
                hits.push_back({ nm.startsWith(q) ? 0 : nm.contains(q) ? 1 : 2, i });
            }
            std::sort(hits.begin(), hits.end());
            for (size_t k = 0; k < hits.size() && k < 7; ++k)
            { const int i = hits[k].second; add(proc.lib.presets[(size_t) i].name, proc.lib.presets[(size_t) i].type, 0, [this, i] { proc.loadPreset(i); }); }
        }
        sel = items.empty() ? -1 : 0;
        list.updateContent(); if (sel >= 0) list.selectRow(0);
        resized(); repaint();
    }
    int getNumRows() override { return (int) items.size(); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        if (row >= (int) items.size()) return;
        if (selected) { g.setColour(juce::Colours::white.withAlpha(0.09f)); g.fillRoundedRectangle(2.f, 1.f, (float) w - 4.f, (float) h - 2.f, 10.f); }
        const bool act = kinds[(size_t) row] == 1;
        g.setColour(act ? juce::Colour(0xfff4d9b6) : juce::Colour(0xffd8693a)); g.setFont(M(11.f * ui::uiScale));
        g.drawText(act ? "ACTION" : "PRESET", 14, 0, 62, h, juce::Justification::centredLeft, false);
        g.setColour(juce::Colours::white); g.setFont(F(15.f, true));
        ui::dt(g, labels[row], 86, 0, w - 86 - 130, h, juce::Justification::centredLeft, true);
        g.setColour(juce::Colours::white.withAlpha(0.45f)); g.setFont(M(11.5f * ui::uiScale));
        g.drawText(hints[row].toUpperCase(), w - 124, 0, 112, h, juce::Justification::centredRight, true);
    }
    void listBoxItemClicked(int row, const juce::MouseEvent&) override { sel = row; runSelected(); }
    void selectedRowsChanged(int row) override { if (row >= 0) sel = row; }

    HybridProcessor& proc;
    juce::TextEditor search; juce::ListBox list;
    std::vector<std::function<void()>> items; juce::StringArray labels, hints; std::vector<int> kinds; int sel = -1;
};

} // namespace ui

class HybridEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit HybridEditor(HybridProcessor&);
    void setTab(int t);
    ~HybridEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void showBrowser(bool show);
    void testStep() { timerCallback(); }
    void testPalette(const juce::String& q) { openPalette(); palette->setQuery(q); }
    void testFxMenu(int slot) { setTab(0); fxTypeMenu(slot); }
    void testPoolMenu() { setTab(0); rndMenu(&poolBtn); }
    void testClosePicker() { picker->close(); }
    void testClosePalette() { palette->setVisible(false); }       // used by the headless UI test

private:
    struct SecRect { juce::String title; float x, y, w, h; int tab = 0; };
    struct PedalUi
    {
        ui::Knob* knobs[6] = {};
        ui::ChoiceStrip* strips[2] = {};
        ui::FootSwitch* foot = nullptr;
        ui::FootSwitch* foot2 = nullptr;
        ui::DipBank* dip = nullptr;
        ui::ChoiceStrip* in = nullptr;
        ui::LedToggle* tog = nullptr;
        ui::DiceButton* dice = nullptr;
        ui::HitArea* nameHit = nullptr;
        int shownType = -1;
        float x = 0, y = 0, w = 0, h = 0;
    };

    void timerCallback() override;
    ui::LfoScope* lfoScope = nullptr;
    void place(juce::Component* c, float x, float y, float w, float h);
    void place(const juce::String& id, float x, float y, float w, float h);
    ui::Knob* knob(const juce::String& id, const juce::String& text);
    ui::LedToggle* toggle(const juce::String& id, const juce::String& text);
    ui::ChoiceStrip* strip(const juce::String& id, juce::StringArray o, juce::Colour bg = juce::Colour(0x22000000), juce::Colour tc = ui::ink);
    void randomisePedal(int slot, bool newType);
    void applyPedalType(int slot, bool resetValues);
    void layoutPedal(int slot);
    void pedalDiceMenu(int slot);
    // FX section: five slots that hold any effect of the catalogue
    struct FxUi
    {
        ui::Knob* knobs[6] = {};
        ui::ChoiceStrip* strips[2] = {};
        ui::LedToggle *tog = nullptr, *fz = nullptr;
        ui::PowerLed* on = nullptr;
        ui::HitArea* nameHit = nullptr;
        int shownType = -1;
        float x = 0, y = 0, w = 0, h = 0;
    };
    void applyFxType(int slot, bool resetValues);
    void layoutFx(int slot);
    void fxTypeMenu(int slot);
    void swapFx(int a, int b);
    void randomiseFx(int slot, bool newType);
    void randomAllFx();
    FxUi fx[5];
    ui::PanelLNF fxLnf[5];
    ui::PanelButton* rndFxBtn = nullptr;
    ui::PanelButton *bounceA = nullptr, *bounceB = nullptr;
    ui::ChoiceStrip* bounceLen = nullptr;
    void rndMenu(juce::Component* target);
    void openSaveDialog();

    HybridProcessor& proc;
    ui::PanelLNF lnf, wheelLnf, pedalLnf[3];
    std::map<juce::String, juce::Component*> comp;
    juce::OwnedArray<juce::Component> owned;
    std::vector<SecRect> sections;
    PedalUi pedals[3];
    juce::Slider pitch, mod;
    juce::MidiKeyboardComponent keys;
    SkelPiano skel;
    juce::ComponentBoundsConstrainer constrainer;
    float s = 0.75f;
    ui::SoundPicker *pickA = nullptr, *pickB = nullptr;
    ui::DiceButton *diceA = nullptr, *diceB = nullptr;
    juce::TextButton rndBothBtn { "RND  A + B" };
    juce::TextButton poolBtn { "All sounds" };          // which sounds RND may pick from
    void updatePoolBtn();
    ui::XYPad* xy = nullptr;
    juce::TextButton soundsBtn { "+ Add folder" }, addBtn { "+ Add sounds" };
    int scanTick = 0, addedNote = 0; bool installShown = false;
    juce::String addedMsg;
    void addSounds(const juce::Array<juce::File>& f);
public:
    bool isInterestedInFileDrag(const juce::StringArray& files) override
    { for (auto& f : files) { juce::File x(f); if (x.isDirectory() || x.hasFileExtension("zip") || hps::SampleBank::isAudio(x)) return true; } return false; }
    void filesDropped(const juce::StringArray& files, int, int) override
    {
        juce::Array<juce::File> a;
        for (auto& f : files)
        {
            juce::File x(f);
            if (x.existsAsFile() && x.hasFileExtension("zip")) { proc.installSoundsZip(x); return; }
            if (x.isDirectory()) { for (auto& c : x.findChildFiles(juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac")) a.add(c); }
            else a.add(x);
        }
        addSounds(a);
    }
private:
    std::unique_ptr<juce::FileChooser> chooser;
    int seenBank = -1, seenPreset = -1;
    ui::ArpSteps* arpSteps = nullptr;
    float arpX = 0.f, arpW = 0.f, arpY = 0.f;
    juce::Rectangle<float> statusR;
    juce::Component pageSample, pagePedals, *curPage = nullptr;
    ui::TabBar* tabBar = nullptr;
    int tab = 0;
    void applyTab();
    ui::PresetDisplay* display = nullptr;
    ui::LibraryBrowser* browser = nullptr;
    juce::TextButton updateBtn { "Update" }, updateX { "x" };
    bool updateShown = false; int updateTick = 0;
    juce::TextButton browseBtn { "Browse" }, saveBtn { "Save" }, mutateBtn { "Mutate" };
    void mutateMenu();
    void refreshLearnMarks();
    int seenLearn = -1;
    ui::FilterScope* filterScope = nullptr;
    ui::CommandPalette* palette = nullptr;
    ui::DrawerScrim* scrim = nullptr;
    bool drawerOpen = false;
    void openPalette();
    struct KeyHook : juce::KeyListener { HybridEditor& o; explicit KeyHook(HybridEditor& e) : o(e) {} bool keyPressed(const juce::KeyPress& k, juce::Component*) override { if (k == juce::KeyPress('k', juce::ModifierKeys::commandModifier, 0)) { o.openPalette(); return true; } return false; } } keyHook { *this };
    ui::EnvScope* envScope = nullptr;
    ui::PickerOverlay* picker = nullptr;
    ui::LooperScope* looperScope = nullptr;
};
