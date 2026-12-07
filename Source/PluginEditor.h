#pragma once
#include "PluginProcessor.h"
#include <map>

namespace ui
{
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
        g.setFont(juce::Font(juce::FontOptions(r.getHeight() * 0.40f, juce::Font::bold)));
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
        g.setFont(juce::Font(juce::FontOptions(getHeight() * 0.145f, juce::Font::bold)));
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
            g.setFont(juce::Font(juce::FontOptions(r.getHeight() * 0.52f, juce::Font::bold)));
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
    juce::TextButton modeBtn { "MODE" };
    juce::Slider pitch, mod;
    juce::MidiKeyboardComponent keys;
    juce::ComponentBoundsConstrainer constrainer;
    float s = 0.75f;
    int shownPedal = -1;
    juce::String progText;
};
