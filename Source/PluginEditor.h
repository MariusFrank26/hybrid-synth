#pragma once
#include "PluginProcessor.h"
#include <map>
#include <functional>
#include <BinaryData.h>

namespace ui
{
inline juce::Typeface::Ptr typeface(bool bold)
{
    static juce::Typeface::Ptr sb = juce::Typeface::createSystemTypefaceFor(BinaryData::OutfitSemiBold_ttf, (size_t) BinaryData::OutfitSemiBold_ttfSize);
    static juce::Typeface::Ptr rg = juce::Typeface::createSystemTypefaceFor(BinaryData::OutfitRegular_ttf, (size_t) BinaryData::OutfitRegular_ttfSize);
    return bold ? sb : rg;
}
inline juce::Font F(float h, bool bold = false) { return juce::Font(juce::FontOptions(typeface(bold)).withHeight(h)); }
static const juce::Colour ink { 0xff111111 };
static const juce::Colour led { 0xffe5220f };

// one look for everything that is not a custom-drawn control: Outfit everywhere (buttons, menus, dialogs), pill buttons, dark popups
struct OutfitLNF : juce::LookAndFeel_V4
{
    OutfitLNF()
    {
        setDefaultSansSerifTypeface(typeface(true));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff1c0f09));
        setColour(juce::PopupMenu::textColourId, juce::Colour(0xfff0a37c));
        setColour(juce::PopupMenu::headerTextColourId, juce::Colour(0xffa8461f));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xffe8782a));
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::AlertWindow::backgroundColourId, juce::Colour(0xff1c0f09));
        setColour(juce::AlertWindow::textColourId, juce::Colour(0xfff0a37c));
        setColour(juce::AlertWindow::outlineColourId, juce::Colour(0xff5b3520));
        setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff120a06));
        setColour(juce::TextEditor::textColourId, juce::Colour(0xfff0a37c));
        setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff5b3520));
        setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xffe8782a));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff2a1710));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xfff0a37c));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff5b3520));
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
        const float rad = juce::jmin(7.f, r.getHeight() * 0.3f);
        auto c = bg.withMultipliedAlpha(b.isEnabled() ? 1.f : 0.5f);
        if (down) c = c.darker(0.2f); else if (over) c = c.brighter(0.12f);
        g.setColour(juce::Colours::black.withAlpha(0.28f)); g.fillRoundedRectangle(r.translated(0.f, 1.2f), rad);
        g.setGradientFill(juce::ColourGradient(c.brighter(0.10f), 0.f, r.getY(), c.darker(0.12f), 0.f, r.getBottom(), false));
        g.fillRoundedRectangle(r, rad);
        g.setColour(juce::Colours::white.withAlpha(down ? 0.04f : 0.14f)); g.drawLine(r.getX() + rad, r.getY() + 0.8f, r.getRight() - rad, r.getY() + 0.8f, 1.f);
        g.setColour(juce::Colours::black.withAlpha(0.45f)); g.drawRoundedRectangle(r, rad, 1.f);
    }
    void drawPopupMenuBackground(juce::Graphics& g, int w, int h) override
    {
        g.fillAll(findColour(juce::PopupMenu::backgroundColourId));
        g.setColour(juce::Colour(0xff5b3520)); g.drawRect(0, 0, w, h, 1);
    }
};
inline OutfitLNF& sharedLnf() { static OutfitLNF l; return l; }

struct PanelLNF : OutfitLNF
{
    juce::Colour arc { 0xffe8782a };
    juce::Colour cap { 0xfff6f4ef }, tick { 0xff111111 };
    float scale = 1.f;
    PanelLNF() { setColour(juce::ToggleButton::textColourId, juce::Colour(0xff111111)); }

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
        // ticks
        g.setColour(tick.withAlpha(0.6f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.f;
            const float r0 = d * 0.5f + 2.f * scale, r1 = d * 0.5f + (i % 5 == 0 ? 5.f : 3.5f) * scale;
            g.drawLine(c.x + std::sin(a) * r0, c.y - std::cos(a) * r0, c.x + std::sin(a) * r1, c.y - std::cos(a) * r1, 1.f * scale);
        }
        g.setColour(juce::Colours::black.withAlpha(0.28f));
        g.fillEllipse(r.translated(0.f, 1.6f * scale).expanded(0.5f));
        g.setGradientFill(juce::ColourGradient(cap.brighter(0.2f), r.getX(), r.getY(), cap.darker(0.25f), r.getRight(), r.getBottom(), false));
        g.fillEllipse(r);
        g.setColour(juce::Colours::black.withAlpha(0.25f));
        g.drawEllipse(r, 0.8f * scale);
        {   // lit top edge + value arc on the rim
            juce::Path hi; hi.addCentredArc(c.x, c.y, d * 0.5f - 0.7f * scale, d * 0.5f - 0.7f * scale, 0.f, -1.15f, 1.15f, true);
            g.setColour(juce::Colours::white.withAlpha(0.55f)); g.strokePath(hi, juce::PathStrokeType(1.f * scale));
            const float vp = a0 + pos * (a1 - a0);
            if (pos > 0.004f)
            {
                juce::Path va; va.addCentredArc(c.x, c.y, d * 0.5f - 2.4f * scale, d * 0.5f - 2.4f * scale, 0.f, a0, vp, true);
                g.setColour((cap.getBrightness() > 0.5f ? arc : juce::Colours::white).withAlpha(0.9f));
                g.strokePath(va, juce::PathStrokeType(1.8f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }
        auto in = r.reduced(d * 0.17f);
        g.setGradientFill(juce::ColourGradient(cap.darker(0.12f), in.getX(), in.getY(), cap.brighter(0.15f), in.getRight(), in.getBottom(), false));
        g.fillEllipse(in);
        const float a = a0 + pos * (a1 - a0);
        const float p0 = d * 0.16f, p1 = d * 0.48f;
        const bool dark = cap.getBrightness() > 0.5f;
        g.setColour(dark ? ink : juce::Colours::white);
        g.drawLine(c.x + std::sin(a) * p0, c.y - std::cos(a) * p0, c.x + std::sin(a) * p1, c.y - std::cos(a) * p1, 2.2f * scale);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        const float d = juce::jmin(r.getHeight() * 0.42f, 11.f * scale);
        auto lr = juce::Rectangle<float>(d, d).withCentre({ r.getX() + d * 0.8f, r.getCentreY() });
        const bool on = b.getToggleState();
        if (on) { g.setColour(led.withAlpha(0.35f)); g.fillEllipse(lr.expanded(d * 0.35f)); }
        g.setColour(on ? led : juce::Colour(0xff3a2a22));
        g.fillEllipse(lr);
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.drawEllipse(lr, 0.8f * scale);
        g.setColour(b.findColour(juce::ToggleButton::textColourId));
        g.setFont(F(r.getHeight() * 0.40f, true));
        g.drawText(b.getButtonText(), r.withTrimmedLeft(d * 1.9f), juce::Justification::centredLeft, false);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s) override
    {
        auto r = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1b1b1b), r.getX(), 0, juce::Colour(0xff3a3a3a), r.getCentreX(), 0, true));
        g.fillRoundedRectangle(r, 4.f * scale);
        g.setColour(juce::Colours::white.withAlpha(0.09f));
        for (float yy = r.getY() + 6 * scale; yy < r.getBottom(); yy += 6 * scale)
            g.drawHorizontalLine((int) yy, r.getX() + 2, r.getRight() - 2);
        const float ty = pos;
        g.setColour(juce::Colour(0xfff0ece4));
        g.fillRoundedRectangle(r.getX() - 1, ty - 3 * scale, r.getWidth() + 2, 6 * scale, 2.f * scale);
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
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(r.translated(0, 1.5f), 3.f);
        const juce::Colour base = orng ? juce::Colour(0xffe8782a) : juce::Colour(0xffc8c4bb);
        g.setGradientFill(juce::ColourGradient((down ? base.darker(0.25f) : base.brighter(0.18f)), r.getX(), r.getY(), base.darker(0.2f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, 3.f);
        g.setColour(juce::Colours::black.withAlpha(over ? 0.7f : 0.5f));
        g.drawRoundedRectangle(r, 3.f, 1.f);
        const float h = r.getHeight();
        if (led)
        {
            const bool on = lit && lit();
            auto lr = juce::Rectangle<float>(h * 0.2f, h * 0.2f).withCentre({ r.getCentreX(), r.getY() + h * 0.24f });
            if (on) { g.setColour(led_.withAlpha(0.35f)); g.fillEllipse(lr.expanded(h * 0.1f)); }
            g.setColour(on ? led_ : juce::Colour(0xff3a2a22));
            g.fillEllipse(lr);
        }
        g.setColour(orng ? juce::Colours::white : ink);
        g.setFont(F(h * (led ? 0.30f : 0.38f), true));
        g.drawText(getButtonText(), r.withTrimmedTop(led ? h * 0.38f : 0.f), juce::Justification::centred, false);
    }
private:
    bool led, orng;
    juce::Colour led_ { 0xffe5220f };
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
    }
    // Snap to evenly spaced markers (steps = number of intervals over the full range) when the mouse is
    // released within `reach` of a marker (fraction of one interval). centreOnly: just the 0.5 marker, reach is a fraction of the range.
    void setSnap(int steps, float reach = 0.34f, std::function<bool()> en = nullptr) { snapSteps = steps; snapReach = reach; snapEnabled = std::move(en); }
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
        g.drawText(label, getLocalBounds().removeFromBottom((int) (getHeight() * 0.27f)), juce::Justification::centred, false);
    }
    void setLabel(const juce::String& t) { label = t; repaint(); }
    juce::Colour textCol = ink;
    juce::Slider slider;
private:
    juce::RangedAudioParameter* par = nullptr;
    int snapSteps = 0; float snapReach = 0.34f; bool centreOnly = false; std::function<bool()> snapEnabled;
    juce::String label;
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
        g.setColour(bg);
        g.fillRoundedRectangle(r, r.getHeight() * 0.25f);
        for (int i = 0; i < options.size(); ++i)
        {
            auto cell = juce::Rectangle<float>(r.getX() + cw * (float) i, r.getY(), cw, r.getHeight()).reduced(1.5f);
            if (i == cur) { g.setColour(selFill); g.fillRoundedRectangle(cell, cell.getHeight() * 0.25f); }
            g.setColour(i == cur ? selText : tc);
            g.setFont(F(r.getHeight() * 0.52f, true));
            g.drawText(options[i], cell, juce::Justification::centred, false);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (options.isEmpty()) return;
        const int i = juce::jlimit(0, options.size() - 1, (int) (e.position.x / ((float) getWidth() / (float) options.size())));
        att->setValueAsCompleteGesture((float) i);
    }
    juce::Colour selFill = ink, selText { 0xfff6f4ef };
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
            g.setColour(juce::Colours::black.withAlpha(0.25f)); g.fillRoundedRectangle(c.translated(0.f, 1.f), 4.f);
            g.setGradientFill(juce::ColourGradient(on[i] ? juce::Colour(0xfff08a3c) : juce::Colour(0x33000000), 0.f, c.getY(),
                                                   on[i] ? juce::Colour(0xffd0661c) : juce::Colour(0x22000000), 0.f, c.getBottom(), false));
            g.fillRoundedRectangle(c, 4.f);
            if (on[i]) { g.setColour(juce::Colours::white.withAlpha(0.28f)); g.drawLine(c.getX() + 4.f, c.getY() + 1.f, c.getRight() - 4.f, c.getY() + 1.f, 1.f); }
            g.setColour(hot ? juce::Colours::white : juce::Colours::black.withAlpha(0.45f));
            g.drawRoundedRectangle(c, 4.f, hot ? 2.f : 1.f);
            g.setColour(on[i] ? juce::Colours::white.withAlpha(0.9f) : ink.withAlpha(0.55f));
            g.setFont(F(c.getHeight() * 0.42f, true));
            g.drawText(juce::String(i + 1), c, juce::Justification::centred, false);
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
        g.setColour(juce::Colour(0xff140a06)); g.fillRoundedRectangle(lcd, 5.f);
        g.setColour(ink.withAlpha(0.8f)); g.drawRoundedRectangle(lcd, 5.f, 1.2f);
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
        g.drawText(tag, lcd.reduced(10.f, 6.f).removeFromTop(20.f).removeFromLeft(18.f), juce::Justification::centredLeft, false);
        g.setColour(juce::Colour(0xffff8a5c)); g.setFont(F(14.f, true));
        g.drawText(s ? s->name : juce::String(b == nullptr ? (proc.loadingSounds.load() ? "LOADING..." : "NO SOUNDS FOLDER") : "-"),
                   lcd.reduced(34.f, 6.f).removeFromTop(20.f), juce::Justification::centredLeft, true);
        if (s != nullptr)
        {
            g.setColour(juce::Colour(0xffa8461f)); g.setFont(F(9.5f, true));
            g.drawText((s->ready() ? juce::String() : juce::String("LOADING  |  ")) + s->fam.toUpperCase() + "  |  " + s->cat.toUpperCase() + "  |  " + juce::String(s->dur, 1) + " s  |  ROOT "
                           + juce::MidiMessage::getMidiNoteName((int) std::round(s->root), true, true, 3) + (s->loopMeta ? "  |  LOOP" : ""),
                       lcd.reduced(10.f, 6.f).removeFromBottom(12.f), juce::Justification::centredLeft, false);
        }
        // arrow bar
        auto bar = juce::Rectangle<float>(0.f, lcd.getBottom() + 4.f, r.getWidth(), 20.f);
        g.setColour(juce::Colour(0x22000000)); g.fillRoundedRectangle(bar, 5.f);
        g.setColour(ink);
        auto tri = [&](float cx, float dir) { juce::Path t; t.addTriangle(cx - 5.f * dir, bar.getCentreY(), cx + 4.f * dir, bar.getCentreY() - 5.f, cx + 4.f * dir, bar.getCentreY() + 5.f); g.fillPath(t); };
        tri(bar.getX() + 18.f, 1.f); tri(bar.getRight() - 18.f, -1.f);
        g.setFont(F(10.f, true));
        g.drawText(cur >= hps::kBounceA ? juce::String("RESAMPLED") : b ? juce::String(cur + 1) + " / " + juce::String(b->size()) : juce::String(), bar, juce::Justification::centred, false);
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
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3b1d10), r.getX(), 0.f, juce::Colour(0xff0f2f33), r.getRight(), 0.f, false));
        g.fillRoundedRectangle(r, 6.f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        for (int i = 1; i < 4; ++i) { g.drawVerticalLine((int) (r.getX() + r.getWidth() * i / 4.f), r.getY(), r.getBottom()); g.drawHorizontalLine((int) (r.getY() + r.getHeight() * i / 4.f), r.getX(), r.getRight()); }
        g.setColour(ink); g.drawRoundedRectangle(r, 6.f, 1.4f);
        const float px = r.getX() + 8.f + x * (r.getWidth() - 16.f), py = r.getBottom() - 8.f - y * (r.getHeight() - 16.f);
        g.setColour(juce::Colours::white.withAlpha(0.18f)); g.drawHorizontalLine((int) py, r.getX(), r.getRight()); g.drawVerticalLine((int) px, r.getY(), r.getBottom());
        g.setColour(juce::Colour(0xffff6a3d).withAlpha(0.35f)); g.fillEllipse(px - 14.f, py - 14.f, 28.f, 28.f);
        g.setColour(juce::Colour(0xfff6f4ef)); g.fillEllipse(px - 7.f, py - 7.f, 14.f, 14.f);
        g.setFont(F(11.f, true)); g.setColour(juce::Colour(0xffff8a5c)); g.drawText("A", r.reduced(7.f, 5.f), juce::Justification::topLeft, false);
        g.setColour(juce::Colour(0xff7fd6d0)); g.drawText("B", r.reduced(7.f, 5.f), juce::Justification::topRight, false);
        g.setColour(juce::Colours::white.withAlpha(0.45f)); g.setFont(F(8.5f, true));
        g.drawText("DRY", r.reduced(7.f, 5.f), juce::Justification::bottomLeft, false);
        g.drawText("FX WET", r.reduced(7.f, 5.f), juce::Justification::centredBottom, false);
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
        g.setColour(juce::Colours::black.withAlpha(0.35f)); g.fillRoundedRectangle(r.translated(0, 1.2f), d * 0.22f);
        g.setColour(down ? col.darker(0.3f) : (over ? col.brighter(0.15f) : col));
        g.fillRoundedRectangle(r, d * 0.22f);
        g.setColour(juce::Colours::black.withAlpha(0.6f)); g.drawRoundedRectangle(r, d * 0.22f, 1.f);
        g.setColour(ink);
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
    HitArea() { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void mouseDown(const juce::MouseEvent&) override { if (onClick) onClick(); }
};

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
        if (on) { g.setColour(ledc.withAlpha(0.35f)); g.fillEllipse(lr.expanded(ld * 0.5f)); }
        g.setColour(on ? ledc : juce::Colour(0xff2b1a17)); g.fillEllipse(lr);
        g.setColour(juce::Colours::black.withAlpha(0.6f)); g.drawEllipse(lr, 0.8f);
        const float d = juce::jmin(r.getWidth(), r.getHeight() - ld * 1.8f) * 0.98f;
        auto c = juce::Rectangle<float>(d, d).withCentre({ r.getCentreX(), r.getBottom() - d * 0.5f - 1.f });
        g.setColour(juce::Colours::black.withAlpha(0.4f)); g.fillEllipse(c.translated(0, 1.8f).expanded(1.f));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff4f4f2), c.getX(), c.getY(), juce::Colour(0xff7d8085), c.getRight(), c.getBottom(), false));
        g.fillEllipse(c);
        auto in = c.reduced(d * 0.17f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff8d9095), in.getX(), in.getY(), juce::Colour(0xffe9e9e6), in.getRight(), in.getBottom(), false));
        g.fillEllipse(in.translated(0, down ? 1.f : 0.f));
        g.setColour(juce::Colours::black.withAlpha(over ? 0.7f : 0.45f)); g.drawEllipse(c, 1.f);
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
        if (on) { g.setColour(juce::Colour(0xffff3a22).withAlpha(0.35f)); g.fillEllipse(c.expanded(d * 0.28f)); }
        g.setColour(juce::Colour(0xff0d0d10)); g.fillEllipse(c.expanded(1.5f));
        g.setGradientFill(juce::ColourGradient(on ? juce::Colour(0xffff8a6a) : juce::Colour(0xff4a3c38), c.getX(), c.getY(), on ? juce::Colour(0xffe5220f) : juce::Colour(0xff241a17), c.getX(), c.getBottom(), false));
        g.fillEllipse(c);
        g.setColour(juce::Colours::white.withAlpha(on ? 0.5f : 0.15f)); g.fillEllipse(c.reduced(d * 0.3f).translated(-d * 0.08f, -d * 0.12f).withSizeKeepingCentre(d * 0.28f, d * 0.2f));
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
            g.setColour(juce::Colour(0xff0d0d10)); g.fillRoundedRectangle(c, 1.5f);
            const float lh = c.getHeight() * 0.5f;
            auto lever = juce::Rectangle<float>(c.getX() + 1.f, on ? c.getY() + 0.5f : c.getBottom() - lh - 0.5f, c.getWidth() - 2.f, lh);
            g.setGradientFill(juce::ColourGradient(on ? juce::Colour(0xffffb347) : juce::Colour(0xffe9e9e6), lever.getX(), lever.getY(),
                                                   on ? juce::Colour(0xffe8741c) : juce::Colour(0xff8d9095), lever.getX(), lever.getBottom(), false));
            g.fillRoundedRectangle(lever, 1.2f);
            juce::String t = i < 6 ? juce::String(i + 1) : i == 6 ? (on ? "-" : "+") : (on ? "E" : "L");
            g.setColour(juce::Colour(0xff1a1410).withAlpha(0.8f)); g.setFont(F(c.getHeight() * 0.5f, true));
            g.drawText(t, lever, juce::Justification::centred, false);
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
        g.setColour(juce::Colour(0xff140a06)); g.fillRoundedRectangle(r, 6.f);
        g.setColour(ink.withAlpha(0.85f)); g.drawRoundedRectangle(r, 6.f, 1.3f);
        const int i = proc.currentIndex();
        const hps::Preset* pr = i >= 0 ? &proc.lib.presets[(size_t) i] : nullptr;
        g.setColour(juce::Colour(0xffa8461f));
        auto tri = [&](float cx, float dir) { juce::Path t; t.addTriangle(cx - 5.f * dir, r.getCentreY(), cx + 4.f * dir, r.getCentreY() - 6.f, cx + 4.f * dir, r.getCentreY() + 6.f); g.fillPath(t); };
        tri(18.f, 1.f); tri(r.getRight() - 54.f, -1.f);
        g.setColour(juce::Colour(0xffff8a5c)); g.setFont(F(17.f, true));
        g.drawText(pr ? pr->name : (proc.currentPreset.isNotEmpty() ? proc.currentPreset : juce::String("-")),
                   juce::Rectangle<float>(40.f, 2.f, r.getWidth() - 100.f, r.getHeight() * 0.58f), juce::Justification::centred, true);
        if (pr != nullptr)
        {
            g.setColour(juce::Colour(0xffa8461f)); g.setFont(F(9.5f, true));
            g.drawText((pr->type + (pr->user ? "  |  USER" : "") + (pr->tags.isNotEmpty() ? "  |  " + pr->tags.replace("_", " ") : juce::String())).toUpperCase(),
                       juce::Rectangle<float>(40.f, r.getHeight() * 0.58f, r.getWidth() - 100.f, r.getHeight() * 0.36f), juce::Justification::centred, true);
            const bool fav = proc.lib.isFav(pr->name);
            auto st = starPath(r.getRight() - 24.f, r.getCentreY(), 9.5f);
            g.setColour(fav ? juce::Colour(0xffffc83d) : juce::Colour(0xff5b3520));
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
        search.setTextToShowWhenEmpty("search name, type, tag ...", juce::Colour(0xff7a4a30));
        search.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff1c0f09));
        search.setColour(juce::TextEditor::textColourId, juce::Colour(0xffff8a5c));
        search.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff5b3520));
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
        for (auto* b : typeBtns) b->setColour(juce::TextButton::buttonColourId, b->getButtonText() == proc.filter.type ? juce::Colour(0xffe8782a) : juce::Colour(0xff2a1710));
        for (auto* b : tagBtns) b->setColour(juce::TextButton::buttonColourId, proc.filter.tags.contains(b->getButtonText().replace(" ", "_")) ? juce::Colour(0xffe8782a) : juce::Colour(0xff2a1710));
        favBtn.setColour(juce::TextButton::buttonColourId, proc.filter.favOnly ? juce::Colour(0xffe8782a) : juce::Colour(0xff2a1710));
        repaint();
    }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff140a06)); g.fillRoundedRectangle(r, 8.f);
        g.setColour(juce::Colour(0xffe8782a)); g.drawRoundedRectangle(r.reduced(1.f), 8.f, 1.6f);
        g.setFont(F(11.f, true)); g.setColour(juce::Colour(0xffa8461f));
        g.drawText("TYPE", juce::Rectangle<float>(14.f, 54.f, 150.f, 16.f), juce::Justification::centredLeft, false);
        g.drawText(juce::String((int) rows.size()) + " / " + juce::String((int) proc.lib.presets.size()) + " PRESETS",
                   juce::Rectangle<float>(getWidth() - 360.f, 14.f, 250.f, 24.f), juce::Justification::centredRight, false);
        g.setColour(juce::Colour(0xff5b3520)); g.drawVerticalLine(184, 50.f, r.getBottom() - 12.f);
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
    juce::TextButton allBtn { "ALL" }, favBtn { "FAVS" }, closeBtn { "CLOSE" }, clearBtn { "CLEAR TAGS" };
    juce::OwnedArray<juce::TextButton> typeBtns, tagBtns;
    std::vector<int> rows;

    static void style(juce::TextButton& b)
    {
        b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a1710));
        b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffff8a5c));
        b.setColour(juce::TextButton::textColourOnId, juce::Colour(0xffff8a5c));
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
        g.setColour(proc.lib.isFav(p.name) ? juce::Colour(0xffffc83d) : juce::Colour(0xff5b3520));
        if (proc.lib.isFav(p.name)) g.fillPath(st); else g.strokePath(st, juce::PathStrokeType(1.3f));
        g.setColour(cur ? juce::Colours::white : juce::Colour(0xffff8a5c)); g.setFont(F(15.f, true));
        g.drawText(p.name, 44, 0, 250, h, juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffe8782a)); g.setFont(F(11.f, true));
        g.drawText(p.type.toUpperCase() + (p.user ? "  (USER)" : ""), 300, 0, 120, h, juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xff9a5a38)); g.setFont(F(11.f));
        g.drawText(p.tags.replace("_", " "), 424, 0, w - 430, h, juce::Justification::centredLeft, true);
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

class HybridEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HybridEditor(HybridProcessor&);
    ~HybridEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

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
    void randomiseFx(int slot, bool newType);
    void randomAllFx();
    FxUi fx[5];
    ui::PanelLNF fxLnf[5];
    ui::PanelButton* rndFxBtn = nullptr;
    ui::PanelButton *bounceA = nullptr, *bounceB = nullptr;
    ui::ChoiceStrip* bounceLen = nullptr;
    void rndMenu(juce::Component* target);
    void openSaveDialog();
    void showBrowser(bool show);

    HybridProcessor& proc;
    ui::PanelLNF lnf, wheelLnf, pedalLnf[3];
    std::map<juce::String, juce::Component*> comp;
    juce::OwnedArray<juce::Component> owned;
    std::vector<SecRect> sections;
    PedalUi pedals[3];
    juce::Slider pitch, mod;
    juce::MidiKeyboardComponent keys;
    juce::ComponentBoundsConstrainer constrainer;
    float s = 0.75f;
    ui::SoundPicker *pickA = nullptr, *pickB = nullptr;
    ui::DiceButton *diceA = nullptr, *diceB = nullptr;
    juce::TextButton rndBothBtn { "RND  A + B" };
    ui::XYPad* xy = nullptr;
    juce::TextButton soundsBtn { "SOUNDS..." };
    std::unique_ptr<juce::FileChooser> chooser;
    int seenBank = -1, seenPreset = -1;
    ui::ArpSteps* arpSteps = nullptr;
    float arpX = 0.f, arpW = 0.f;
    ui::PresetDisplay* display = nullptr;
    ui::LibraryBrowser* browser = nullptr;
    juce::TextButton browseBtn { "BROWSE" }, saveBtn { "SAVE" };
    ui::PanelButton* a440Btn = nullptr;
};
