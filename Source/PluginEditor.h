#pragma once
#include "PluginProcessor.h"
#include <map>
#include <array>
#include <functional>
#include <BinaryData.h>

namespace ui
{
inline juce::Typeface::Ptr typeface(bool bold)
{
    static juce::Typeface::Ptr sb = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedMedium_ttf, (size_t) BinaryData::BarlowCondensedMedium_ttfSize);
    static juce::Typeface::Ptr rg = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedRegular_ttf, (size_t) BinaryData::BarlowCondensedRegular_ttfSize);
    return bold ? sb : rg;
}
// Barlow Condensed runs small for its height: scale so sizes keep their optical weight
inline juce::Font F(float h, bool bold = false) { return juce::Font(juce::FontOptions(typeface(bold)).withHeight(h * 1.12f)); }
// Sancreek: logo and section titles only
inline juce::Font D(float h)
{
    static juce::Typeface::Ptr d = juce::Typeface::createSystemTypefaceFor(BinaryData::SancreekRegular_ttf, (size_t) BinaryData::SancreekRegular_ttfSize);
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

// one look for everything that is not a custom-drawn control: Barlow Condensed everywhere (buttons, menus, dialogs), pill buttons, dark popups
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
    juce::Font getTextButtonFont(juce::TextButton&, int h) override { return F(juce::jlimit(9.f, 15.f, (float) h * 0.5f), true); }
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
        const float rad = juce::jmin(6.f, r.getHeight() * 0.3f);
        auto c = bg.withMultipliedAlpha(b.isEnabled() ? 1.f : 0.5f);
        if (down) c = c.darker(0.2f); else if (over) c = c.brighter(0.10f);
        g.setColour(c); g.fillRoundedRectangle(r, rad);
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
inline OutfitLNF& sharedLnf() { static OutfitLNF l; return l; }

struct PanelLNF : OutfitLNF
{
    juce::Colour arc { 0xffd8693a };
    juce::Colour cap { 0xfff6f4ef }, tick { 0xffd8693a };      // tick = colour of the value arc
    float scale = 1.f;
    PanelLNF() { setColour(juce::ToggleButton::textColourId, juce::Colours::white); }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& sl) override
    {
        auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h);
        // primary controls read bigger, trims smaller
        const auto nm = sl.getName();
        const float sz = (nm == "f_cut" || nm == "m_vol" || nm == "s_morph") ? 0.94f
                       : (nm.endsWith("_pw") || nm == "o2_fine" || nm == "f_kbd" || nm == "l_delay" || nm == "m_drift" || nm == "m_tune" || nm == "s_tune") ? 0.68f : 0.78f;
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
        const float d = juce::jmin(r.getHeight() * 0.42f, 11.f * scale);
        auto lr = juce::Rectangle<float>(d, d).withCentre({ r.getX() + d * 0.8f, r.getCentreY() });
        const bool on = b.getToggleState();
        g.setColour(on ? led : juce::Colours::white.withAlpha(0.08f)); g.fillEllipse(lr);
        g.setColour(on ? led.brighter(0.3f) : juce::Colours::white.withAlpha(0.35f)); g.drawEllipse(lr, 1.f * scale);
        g.setColour(b.findColour(juce::ToggleButton::textColourId).withAlpha(on ? 1.f : 0.8f));
        g.setFont(F(r.getHeight() * 0.40f, true));
        ui::dt(g, b.getButtonText(), r.withTrimmedLeft(d * 1.9f), juce::Justification::centredLeft, false);
    }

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
        const float rad = juce::jmin(5.f, r.getHeight() * 0.3f);
        juce::Colour base = orng ? accent : juce::Colours::white.withAlpha(0.09f);
        if (down) base = base.darker(0.25f); else if (over) base = orng ? base.brighter(0.12f) : juce::Colours::white.withAlpha(0.16f);
        g.setColour(base); g.fillRoundedRectangle(r, rad);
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
        g.setFont(F(h * (led ? 0.30f : 0.38f), true));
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
        slider.addMouseListener(this, false);
    }
    void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu() && onContext) onContext(*this); }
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
        g.setColour(textCol);
        g.setFont(F(getHeight() * 0.145f, true));
        ui::dt(g, label, getLocalBounds().removeFromBottom((int) (getHeight() * 0.27f)), juce::Justification::centred, false);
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
    juce::Slider slider;
private:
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
        g.setColour(juce::Colours::black.withAlpha(0.34f));
        g.fillRoundedRectangle(r, r.getHeight() * 0.28f);
        g.setColour(juce::Colours::white.withAlpha(0.10f)); g.drawRoundedRectangle(r.reduced(0.5f), r.getHeight() * 0.28f, 1.f);
        for (int i = 0; i < options.size(); ++i)
        {
            auto cell = juce::Rectangle<float>(r.getX() + cw * (float) i, r.getY(), cw, r.getHeight()).reduced(1.5f);
            if (i == cur) { g.setColour(selFill); g.fillRoundedRectangle(cell, cell.getHeight() * 0.28f); }
            g.setColour(i == cur ? selText : tc.withAlpha(0.72f));
            g.setFont(F(r.getHeight() * 0.52f, true));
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
            g.setFont(F(c.getHeight() * 0.42f, true));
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

class SoundPicker : public juce::Component
{
public:
    SoundPicker(HybridProcessor& p, const juce::String& id, const juce::String& t, juce::Colour acc)
        : proc(p), tag(t), accent(acc), param(*p.apvts.getParameter(id))
    {
        att = std::make_unique<juce::ParameterAttachment>(param, [this](float v) { cur = juce::roundToInt(v * hps::kSampleDiv); if (auto* b = proc.bank()) if (cur < hps::kBounceA) b->request(cur); repaint(); });
        att->sendInitialUpdate();
    }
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
        g.setColour(accent); g.setFont(F(15.f, true));
        ui::dt(g, tag, lcd.reduced(10.f, 6.f).removeFromTop(20.f).removeFromLeft(18.f), juce::Justification::centredLeft, false);
        g.setColour(juce::Colour(0xffffffff)); g.setFont(F(14.f, true));
        ui::dt(g, s ? s->name : juce::String(b == nullptr ? (proc.loadingSounds.load() ? "LOADING..." : "NO SOUNDS FOLDER") : "-"),
                   lcd.reduced(34.f, 6.f).removeFromTop(20.f), juce::Justification::centredLeft, true);
        if (s != nullptr)
        {
            g.setColour(juce::Colour(0x99ffffff)); g.setFont(F(9.5f, true));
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
        g.setFont(F(10.f, true));
        ui::dt(g, cur >= hps::kBounceA ? juce::String("RESAMPLED") : b ? juce::String(cur + 1) + " / " + juce::String(b->size()) : juce::String(), bar, juce::Justification::centred, false);
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto* b = proc.bank(); if (b == nullptr || b->size() == 0) return;
        if (e.y > getHeight() - 24 && e.x < getWidth() / 4) { set(cur - 1); return; }
        if (e.y > getHeight() - 24 && e.x > getWidth() * 3 / 4) { set(cur + 1); return; }
        if (e.y <= getHeight() - 24 && e.x > getWidth() - 40 && e.y < 36) return;   // dice sits here
        // family > category > sound
        std::map<juce::String, std::map<juce::String, std::vector<int>>> tree;
        for (int i = 0; i < b->size(); ++i) tree[b->meta(i)->fam.isEmpty() ? "Sounds" : b->meta(i)->fam][b->meta(i)->cat.isEmpty() ? "All" : b->meta(i)->cat].push_back(i);
        juce::PopupMenu m;
        for (auto& [fam, cats] : tree)
        {
            juce::PopupMenu fm;
            for (auto& [cat, ids] : cats)
            {
                juce::PopupMenu cm;
                for (int i : ids) cm.addItem(i + 1, b->meta(i)->name, true, i == cur);
                fm.addSubMenu(cat + "  (" + juce::String((int) ids.size()) + ")", cm);
            }
            m.addSubMenu(fam, fm);
        }
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [this](int r) { if (r > 0) set(r - 1); });
    }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { set(cur + (w.deltaY > 0 ? -1 : 1)); }
private:
    HybridProcessor& proc; juce::String tag; juce::Colour accent; juce::RangedAudioParameter& param;
    std::unique_ptr<juce::ParameterAttachment> att; int cur = 0;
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
        auto r = getLocalBounds().toFloat();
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
        g.setColour(juce::Colours::white.withAlpha(0.45f)); g.setFont(F(8.5f, true));
        ui::dt(g, "DRY", r.reduced(7.f, 5.f), juce::Justification::bottomLeft, false);
        ui::dt(g, "FX WET", r.reduced(7.f, 5.f), juce::Justification::centredBottom, false);
    }
    void mouseDown(const juce::MouseEvent& e) override { ax->beginGesture(); ay->beginGesture(); mouseDrag(e); }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        auto r = getLocalBounds().toFloat();
        ax->setValueAsPartOfGesture(juce::jlimit(0.f, 1.f, (e.position.x - 8.f) / (r.getWidth() - 16.f)));
        ay->setValueAsPartOfGesture(juce::jlimit(0.f, 1.f, 1.f - (e.position.y - 8.f) / (r.getHeight() - 16.f)));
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
        g.setColour(juce::Colours::black.withAlpha(0.35f)); g.fillEllipse(c.translated(0, 1.8f).expanded(1.f));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff4a423d), c.getX(), c.getY(), juce::Colour(0xff1a1411), c.getX(), c.getBottom(), false));
        g.fillEllipse(c);
        g.setColour(juce::Colours::white.withAlpha(over ? 0.5f : 0.28f)); g.drawEllipse(c.reduced(0.5f), 1.2f);
        auto in = c.reduced(d * 0.26f).translated(0, down ? 1.f : 0.f);
        g.setColour(juce::Colours::white.withAlpha(0.10f)); g.fillEllipse(in);
        g.setColour(juce::Colours::white.withAlpha(0.28f)); g.drawEllipse(in, 1.f);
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
        const float d = juce::jmin(r.getWidth(), r.getHeight()) - 2.f;
        auto c = juce::Rectangle<float>(d, d).withCentre(r.getCentre());
        const bool on = getToggleState();
        g.setColour(on ? led.withMultipliedBrightness(0.85f + 0.15f * breath()) : juce::Colours::black.withAlpha(0.35f)); g.fillEllipse(c);
        g.setColour(juce::Colours::white.withAlpha(on ? 0.6f : 0.35f)); g.drawEllipse(c, 1.1f);
        if (over) { g.setColour(juce::Colours::white.withAlpha(0.35f)); g.drawEllipse(c.expanded(1.5f), 1.f); }
    }
private:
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
            g.setColour(on ? juce::Colours::white : juce::Colour(0xff1a1410)); g.setFont(F(c.getHeight() * 0.5f, true));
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
            g.setColour(juce::Colour(0x99ffffff)); g.setFont(F(9.5f, true));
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
        for (auto& t : proc.lib.tagsByCount(44))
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
        g.setColour(juce::Colour(0xff0e0908)); g.fillRoundedRectangle(r, 8.f);
        g.setColour(juce::Colour(0xffd8693a)); g.drawRoundedRectangle(r.reduced(1.f), 8.f, 1.6f);
        g.setFont(F(11.f, true)); g.setColour(juce::Colour(0x99ffffff));
        ui::dt(g, "TYPE", juce::Rectangle<float>(14.f, 54.f, 150.f, 16.f), juce::Justification::centredLeft, false);
        ui::dt(g, juce::String((int) rows.size()) + " / " + juce::String((int) proc.lib.presets.size()) + " PRESETS",
                   juce::Rectangle<float>(getWidth() - 360.f, 14.f, 250.f, 24.f), juce::Justification::centredRight, false);
        g.setColour(juce::Colour(0xff4a3a30)); g.drawVerticalLine(184, 50.f, r.getBottom() - 12.f);
    }
    void resized() override
    {
        const int w = getWidth(), h = getHeight();
        search.setBounds(196, 12, 330, 28);
        closeBtn.setBounds(w - 98, 12, 84, 28);
        allBtn.setBounds(14, 12, 80, 28); favBtn.setBounds(100, 12, 74, 28);
        int y = 74;
        for (auto* b : typeBtns) { b->setBounds(14, y, 160, 26); y += 30; }
        // tag chips, wrapped
        int x = 196, ty = 48; const int chipH = 24, maxX = w - 14;
        clearBtn.setBounds(w - 130, 12, 0, 0);
        for (auto* b : tagBtns)
        {
            juce::GlyphArrangement ga; ga.addLineOfText(F(12.f, true), b->getButtonText(), 0.f, 0.f);
            const int bw = 22 + (int) ga.getBoundingBox(0, -1, true).getWidth();
            if (x + bw > maxX) { x = 196; ty += chipH + 4; }
            b->setBounds(x, ty, bw, chipH); x += bw + 5;
        }
        clearBtn.setBounds(w - 214, 12, 106, 28);
        list.setBounds(194, ty + chipH + 10, w - 194 - 10, h - (ty + chipH + 10) - 10);
    }
    bool keyPressed(const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; } return false; }

private:
    HybridProcessor& proc;
    juce::ListBox list;
    juce::TextEditor search;
    juce::TextButton allBtn { "All" }, favBtn { "Favs" }, closeBtn { "Close" }, clearBtn { "Clear tags" };
    juce::OwnedArray<juce::TextButton> typeBtns, tagBtns;
    std::vector<int> rows;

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
        ui::dt(g, p.name, 44, 0, 250, h, juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffd8693a)); g.setFont(F(11.f, true));
        ui::dt(g, p.type.toUpperCase() + (p.user ? "  (USER)" : ""), 300, 0, 120, h, juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0x80ffffff)); g.setFont(F(11.f));
        ui::dt(g, p.tags.replace("_", " "), 424, 0, w - 430, h, juce::Justification::centredLeft, true);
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

class HybridEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit HybridEditor(HybridProcessor&);
    ~HybridEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void showBrowser(bool show);
    void testStep() { timerCallback(); }       // used by the headless UI test

private:
    struct SecRect { juce::String title; float x, y, w, h; };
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
    ui::XYPad* xy = nullptr;
    juce::TextButton soundsBtn { "Folder..." }, addBtn { "+ Add sounds" };
    int scanTick = 0, addedNote = 0;
    juce::String addedMsg;
    void addSounds(const juce::Array<juce::File>& f);
public:
    bool isInterestedInFileDrag(const juce::StringArray& files) override
    { for (auto& f : files) if (hps::SampleBank::isAudio(juce::File(f))) return true; return false; }
    void filesDropped(const juce::StringArray& files, int, int) override
    { juce::Array<juce::File> a; for (auto& f : files) a.add(juce::File(f)); addSounds(a); }
private:
    std::unique_ptr<juce::FileChooser> chooser;
    int seenBank = -1, seenPreset = -1;
    ui::ArpSteps* arpSteps = nullptr;
    float arpX = 0.f, arpW = 0.f;
    ui::PresetDisplay* display = nullptr;
    ui::LibraryBrowser* browser = nullptr;
    juce::TextButton browseBtn { "Browse" }, saveBtn { "Save" }, mutateBtn { "Mutate" };
    void mutateMenu();
    void refreshLearnMarks();
    int seenLearn = -1;
    ui::PanelButton* a440Btn = nullptr;
};
