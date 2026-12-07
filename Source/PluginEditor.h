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

struct PanelLNF : juce::LookAndFeel_V4
{
    juce::Colour cap { 0xfff6f4ef };
    float scale = 1.f;

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override
    {
        auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h);
        const float d = juce::jmin(b.getWidth(), b.getHeight()) * 0.78f;
        auto c = b.getCentre();
        auto r = juce::Rectangle<float>(d, d).withCentre(c);
        // ticks
        g.setColour(ink.withAlpha(0.55f));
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
        g.setColour(ink);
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
        slider.setScrollWheelEnabled(false);
        addAndMakeVisible(slider);
        att = std::make_unique<juce::SliderParameterAttachment>(*a.getParameter(id), slider, nullptr);
        slider.setDoubleClickReturnValue(true, (double) a.getParameter(id)->getDefaultValue());
    }
    void resized() override { slider.setBounds(getLocalBounds().removeFromTop((int) (getHeight() * 0.72f))); }
    void paint(juce::Graphics& g) override
    {
        g.setColour(textCol);
        g.setFont(F(getHeight() * 0.145f, true));
        g.drawText(label, getLocalBounds().removeFromBottom((int) (getHeight() * 0.27f)), juce::Justification::centred, false);
    }
    juce::Colour textCol = ink;
    juce::Slider slider;
private:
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
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const float cw = r.getWidth() / (float) options.size();
        g.setColour(bg);
        g.fillRoundedRectangle(r, r.getHeight() * 0.25f);
        for (int i = 0; i < options.size(); ++i)
        {
            auto cell = juce::Rectangle<float>(r.getX() + cw * (float) i, r.getY(), cw, r.getHeight()).reduced(1.5f);
            if (i == cur) { g.setColour(ink); g.fillRoundedRectangle(cell, cell.getHeight() * 0.25f); }
            g.setColour(i == cur ? juce::Colour(0xfff6f4ef) : tc);
            g.setFont(F(r.getHeight() * 0.52f, true));
            g.drawText(options[i], cell, juce::Justification::centred, false);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const int i = juce::jlimit(0, options.size() - 1, (int) (e.position.x / ((float) getWidth() / (float) options.size())));
        att->setValueAsCompleteGesture((float) i);
    }
private:
    juce::RangedAudioParameter& param;
    juce::StringArray options;
    juce::Colour bg, tc;
    int cur = 0;
    std::unique_ptr<juce::ParameterAttachment> att;
};

class SoundPicker : public juce::Component
{
public:
    SoundPicker(HybridProcessor& p, const juce::String& id, const juce::String& t, juce::Colour acc)
        : proc(p), tag(t), accent(acc), param(*p.apvts.getParameter(id))
    {
        att = std::make_unique<juce::ParameterAttachment>(param, [this](float v) { cur = juce::roundToInt(v * 127.f); repaint(); });
        att->sendInitialUpdate();
    }
    void set(int i)
    {
        const int n = proc.bank() ? proc.bank()->size() : 0;
        if (n == 0) return;
        i = ((i % n) + n) % n;
        att->setValueAsCompleteGesture((float) i / 127.f);
    }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto lcd = r.removeFromTop(r.getHeight() - 24.f);
        g.setColour(juce::Colour(0xff140a06)); g.fillRoundedRectangle(lcd, 5.f);
        g.setColour(ink.withAlpha(0.8f)); g.drawRoundedRectangle(lcd, 5.f, 1.2f);
        const auto* b = proc.bank();
        const hps::Sample* s = b ? b->get(cur) : nullptr;
        if (s != nullptr && ! s->thumb.empty())
        {
            auto wf = lcd.reduced(10.f, 8.f).withTrimmedTop(24.f).withTrimmedBottom(14.f);
            juce::Path path; const int n = (int) s->thumb.size();
            for (int i = 0; i < n; ++i)
            {
                const float x = wf.getX() + wf.getWidth() * (float) i / (float) (n - 1), h = s->thumb[(size_t) i] * wf.getHeight() * 0.5f;
                path.addRectangle(x, wf.getCentreY() - h, juce::jmax(1.f, wf.getWidth() / (float) n - 0.6f), juce::jmax(1.f, 2.f * h));
            }
            g.setColour(accent.withAlpha(0.85f)); g.fillPath(path);
            if (s->loop)
            {
                const float x0 = wf.getX() + wf.getWidth() * (float) (s->loopS / s->len), x1 = wf.getX() + wf.getWidth() * (float) (s->loopE / s->len);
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
            g.drawText(juce::String(s->len / s->sr, 1) + " s  |  ROOT " + juce::MidiMessage::getMidiNoteName((int) std::round(s->root), true, true, 3) + (s->loop ? "  |  LOOP" : ""),
                       lcd.reduced(10.f, 6.f).removeFromBottom(12.f), juce::Justification::centredLeft, false);
        }
        // arrow bar
        auto bar = juce::Rectangle<float>(0.f, lcd.getBottom() + 4.f, r.getWidth(), 20.f);
        g.setColour(juce::Colour(0x22000000)); g.fillRoundedRectangle(bar, 5.f);
        g.setColour(ink);
        auto tri = [&](float cx, float dir) { juce::Path t; t.addTriangle(cx - 5.f * dir, bar.getCentreY(), cx + 4.f * dir, bar.getCentreY() - 5.f, cx + 4.f * dir, bar.getCentreY() + 5.f); g.fillPath(t); };
        tri(bar.getX() + 18.f, 1.f); tri(bar.getRight() - 18.f, -1.f);
        g.setFont(F(10.f, true));
        g.drawText(b ? juce::String(cur + 1) + " / " + juce::String(b->size()) : juce::String(), bar, juce::Justification::centred, false);
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto* b = proc.bank(); if (b == nullptr || b->size() == 0) return;
        if (e.y > getHeight() - 24 && e.x < getWidth() / 4) { set(cur - 1); return; }
        if (e.y > getHeight() - 24 && e.x > getWidth() * 3 / 4) { set(cur + 1); return; }
        juce::PopupMenu m; juce::PopupMenu sub; juce::String lastCat;
        for (int i = 0; i < b->size(); ++i) m.addItem(i + 1, b->get(i)->name, true, i == cur);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMinimumNumColumns(4).withMaximumNumColumns(5), [this](int r) { if (r > 0) set(r - 1); });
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
    struct PedalSet { std::vector<juce::Component*> comps; };

    void timerCallback() override;
    void place(juce::Component* c, float x, float y, float w, float h);
    void place(const juce::String& id, float x, float y, float w, float h);
    ui::Knob* knob(const juce::String& id, const juce::String& text);
    ui::LedToggle* toggle(const juce::String& id, const juce::String& text);
    ui::ChoiceStrip* strip(const juce::String& id, juce::StringArray o, juce::Colour bg = juce::Colour(0x22000000), juce::Colour tc = ui::ink);
    void cyclePedal();
    int pedalMode() const;

    HybridProcessor& proc;
    ui::PanelLNF lnf, wheelLnf, pedalLnf;
    std::map<juce::String, juce::Component*> comp;
    juce::OwnedArray<juce::Component> owned;
    std::vector<SecRect> sections;
    PedalSet pedals[3];
    juce::TextButton modeBtn { "MODE" }, rndBtn { "RND" };
    void randomisePedal();
    juce::Array<juce::Component*> progBtns;
    juce::Component *bankBtn = nullptr, *presetBtn = nullptr, *recBtn = nullptr, *tuneBtn = nullptr, *a440Btn = nullptr;
    bool bankArmed = false, recArmed = false;
    juce::Slider pitch, mod;
    juce::MidiKeyboardComponent keys;
    juce::ComponentBoundsConstrainer constrainer;
    float s = 0.75f;
    int shownPedal = -1;
    ui::SoundPicker *pickA = nullptr, *pickB = nullptr;
    ui::XYPad* xy = nullptr;
    juce::TextButton soundsBtn { "SOUNDS..." };
    std::unique_ptr<juce::FileChooser> chooser;
    int seenBank = -1;
    ui::ChoiceStrip* pdest = nullptr;
    float pedEx = 0, pedEy = 0, pedEw = 0, pedEh = 0, busX = 0, busW_ = 0;
    juce::String progText;
};
