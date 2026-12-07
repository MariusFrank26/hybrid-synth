#include "PluginEditor.h"
#include "Presets.h"

static constexpr float W = 1480.f, H = 646.f, CHEEK = 54.f, PANEL_H = 384.f;
static const char* kPedalNames[3] = { "DRIFT", "GRAIN", "SHIFT" };
static const char* kPedalTag[3] = { "TAPE DELAY", "GRANULAR", "PITCH ECHO" };
static const juce::uint32 kPedalCol[3] = { 0xff86c1b0, 0xffb9a3e3, 0xffe9d36f };

ui::Knob* HybridEditor::knob(const juce::String& id, const juce::String& text)
{
    auto* k = new ui::Knob(proc.apvts, id, text);
    owned.add(k); comp[id] = k; addAndMakeVisible(k); return k;
}
ui::LedToggle* HybridEditor::toggle(const juce::String& id, const juce::String& text)
{
    auto* t = new ui::LedToggle(proc.apvts, id, text);
    owned.add(t); comp[id] = t; addAndMakeVisible(t); return t;
}
ui::ChoiceStrip* HybridEditor::strip(const juce::String& id, juce::StringArray o, juce::Colour bg, juce::Colour tc)
{
    auto* c = new ui::ChoiceStrip(proc.apvts, id, o, bg, tc);
    owned.add(c); comp[id] = c; addAndMakeVisible(c); return c;
}

HybridEditor::HybridEditor(HybridProcessor& p)
    : AudioProcessorEditor(&p), proc(p),
      keys(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    lnf.cap = juce::Colour(0xfff6f4ef);
    wheelLnf.cap = lnf.cap;
    pedalLnf.cap = juce::Colour(0xfff6f4ef);

    // ---- panel controls
    for (auto [id, t] : std::initializer_list<std::pair<const char*, const char*>> {
             { "pm_env", "FILT ENV" }, { "pm_osc", "OSC B" },
             { "o1_freq", "FREQ" }, { "o1_pw", "PW" },
             { "o2_freq", "FREQ" }, { "o2_fine", "FINE" }, { "o2_pw", "PW" },
             { "mx_o1", "OSC A" }, { "mx_o2", "OSC B" }, { "mx_noise", "NOISE" },
             { "f_cut", "CUTOFF" }, { "f_res", "RESO" }, { "f_env", "ENV AMT" }, { "f_kbd", "KBD" },
             { "f_a", "ATTACK" }, { "f_d", "DECAY" }, { "f_s", "SUSTAIN" }, { "f_r", "RELEASE" },
             { "a_a", "ATTACK" }, { "a_d", "DECAY" }, { "a_s", "SUSTAIN" }, { "a_r", "RELEASE" },
             { "l_rate", "RATE" }, { "l_delay", "DELAY" }, { "w_mix", "LFO/NOISE" }, { "w_amt", "AMOUNT" },
             { "m_vol", "VOLUME" }, { "m_tune", "TUNE" }, { "m_glide", "GLIDE" }, { "fx_space", "SPACE" } })
        knob(id, t);

    for (auto [id, t] : std::initializer_list<std::pair<const char*, const char*>> {
             { "pm_f1", "FREQ A" }, { "pm_f2", "FREQ B" }, { "pm_p1", "PW A" }, { "pm_p2", "PW B" }, { "pm_filt", "FILTER" },
             { "o1_saw", "SAW" }, { "o1_pulse", "PULSE" }, { "o1_sync", "SYNC" },
             { "o2_saw", "SAW" }, { "o2_tri", "TRI" }, { "o2_pulse", "PULSE" }, { "o2_lo", "LO FREQ" }, { "o2_kbd", "KBD" },
             { "l_tri", "TRI" }, { "l_saw", "SAW" }, { "l_sq", "SQR" },
             { "w_f1", "FREQ A" }, { "w_f2", "FREQ B" }, { "w_p1", "PW A" }, { "w_p2", "PW B" }, { "w_filt", "FILTER" } })
        toggle(id, t);

    // ---- programmer (Prophet-5 style)
    for (int i = 0; i < 8; ++i)
    {
        auto* b = new ui::PanelButton(juce::String(i + 1), true);
        b->lit = [this, i] { return (int) proc.apvts.getRawParameterValue("prog_num")->load() == i; };
        b->onClick = [this, i]
        {
            const int bank = (int) proc.apvts.getRawParameterValue("prog_bank")->load();
            if (bankArmed) { if (i < 5) proc.selectProgram(i, (int) proc.apvts.getRawParameterValue("prog_num")->load()); bankArmed = false; }
            else if (recArmed) { proc.recordProgram(bank, i); recArmed = false; }
            else proc.selectProgram(bank, i);
            repaint();
        };
        owned.add(b); progBtns.add(b); addAndMakeVisible(b);
    }
    auto mk = [this](const char* t, bool led, bool orange, std::function<bool()> lit, std::function<void()> click)
    {
        auto* b = new ui::PanelButton(t, led, orange);
        b->lit = std::move(lit);
        b->onClick = [this, click] { click(); repaint(); };
        owned.add(b); addAndMakeVisible(b); return b;
    };
    bankBtn = mk("BANK", false, false, nullptr, [this] { bankArmed = ! bankArmed; recArmed = false; });
    presetBtn = mk("PRESET", true, false, [this] { return proc.apvts.getRawParameterValue("prog_manual")->load() < 0.5f; },
                   [this]
                   {
                       auto* p = proc.apvts.getParameter("prog_manual");
                       p->setValueNotifyingHost(proc.apvts.getRawParameterValue("prog_manual")->load() > 0.5f ? 0.f : 1.f);
                   });
    recBtn = mk("RECORD", true, true, [this] { return recArmed; }, [this] { recArmed = ! recArmed; bankArmed = false; });
    tuneBtn = mk("TUNE", true, false, [this] { return false; },
                 [this] { if (auto* p = proc.apvts.getParameter("m_tune")) p->setValueNotifyingHost(0.5f); });
    a440Btn = mk("A-440", true, false, [this] { return proc.a440.load(); }, [this] { proc.a440 = ! proc.a440.load(); });

    // ---- pedals: 3 sets
    struct KD { const char* id; const char* t; };
    const KD pk[3][4] = {
        { { "d_time", "TIME" }, { "d_rep", "REPEAT" }, { "d_wob", "WOBBLE" }, { "d_mix", "MIX" } },
        { { "gr_size", "SIZE" }, { "gr_dens", "DENSITY" }, { "gr_scat", "SCATTER" }, { "gr_mix", "MIX" } },
        { { "sh_pitch", "PITCH" }, { "sh_time", "ECHO" }, { "sh_rep", "REPEAT" }, { "sh_mix", "MIX" } } };
    for (int i = 0; i < 3; ++i)
        for (auto& k : pk[i])
        {
            auto* kn = knob(k.id, k.t);
            pedals[i].comps.push_back(kn);
        }

    auto addStrip = [&](int i, const char* id, juce::StringArray o)
    {
        auto* c = strip(id, o, juce::Colour(0x33000000), ui::ink);
        pedals[i].comps.push_back(c);
    };
    addStrip(0, "d_wave", { "Sine", "Tri", "Rand" });
    addStrip(0, "d_tail", { "Cut", "Trail", "Frz" });
    addStrip(1, "gr_pitch", { "-Oct", "Uni", "5th", "+Oct" });
    addStrip(1, "gr_dir", { "Fwd", "Rev", "Rand" });
    addStrip(2, "sh_range", { "-Oct", "5th", "+Oct" });
    addStrip(2, "sh_sweep", { "Up", "Both", "Dn" });

    auto addFoot = [&](int i, const char* id, const char* t)
    {
        auto* b = toggle(id, t);
        pedals[i].comps.push_back(b);
    };
    addFoot(0, "d_on", "ON");
    addFoot(1, "gr_on", "ON");
    addFoot(1, "gr_hold", "FREEZE");
    addFoot(2, "sh_on", "ON");
    addFoot(2, "sh_rampon", "RAMP");

    modeBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a1a1a));
    modeBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff6f4ef));
    modeBtn.onClick = [this] { cyclePedal(); };
    addAndMakeVisible(modeBtn);
    rndBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a1a1a));
    rndBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff6f4ef));
    rndBtn.onClick = [this] { randomisePedal(); };
    addAndMakeVisible(rndBtn);

    // ---- wheels
    pitch.setSliderStyle(juce::Slider::LinearVertical);
    pitch.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    pitch.setRange(-1.0, 1.0); pitch.setValue(0.0);
    pitch.setLookAndFeel(&wheelLnf);
    pitch.onValueChange = [this] { proc.pitchWheel = (float) pitch.getValue(); };
    pitch.onDragEnd = [this] { pitch.setValue(0.0, juce::sendNotificationSync); };
    mod.setSliderStyle(juce::Slider::LinearVertical);
    mod.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    mod.setRange(0.0, 1.0); mod.setValue(0.0);
    mod.setLookAndFeel(&wheelLnf);
    mod.onValueChange = [this] { proc.modWheel = (float) mod.getValue(); };
    addAndMakeVisible(pitch); addAndMakeVisible(mod);

    // ---- keys
    keys.setAvailableRange(36, 96);
    keys.setLowestVisibleKey(36);
    keys.setScrollButtonsVisible(false);
    keys.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour(0xfff4efe6));
    keys.setColour(juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour(0xff161616));
    keys.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour(0x55000000));
    keys.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour(0x88f2ac80));
    keys.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour(0x33f2ac80));
    keys.setMidiChannel(1);
    addAndMakeVisible(keys);

    for (auto* c : owned)
        if (dynamic_cast<ui::ChoiceStrip*>(c) == nullptr) c->setLookAndFeel(&lnf);

    constrainer.setFixedAspectRatio((double) (W / H));
    constrainer.setSizeLimits(740, 323, 1850, 807);
    setConstrainer(&constrainer);
    setResizable(true, true);
    setSize(1110, 485);
    startTimerHz(20);
    timerCallback();
}

HybridEditor::~HybridEditor()
{
    stopTimer();
    pitch.setLookAndFeel(nullptr); mod.setLookAndFeel(nullptr);
    for (auto* c : owned) c->setLookAndFeel(nullptr);
}

int HybridEditor::pedalMode() const { return (int) proc.apvts.getRawParameterValue("ped_mode")->load(); }

void HybridEditor::cyclePedal()
{
    auto* p = proc.apvts.getParameter("ped_mode");
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1((float) ((pedalMode() + 1) % 3)));
    p->endChangeGesture();
}

void HybridEditor::randomisePedal()
{
    static const char* knobs[3][4] = { { "d_time", "d_rep", "d_wob", "d_mix" }, { "gr_size", "gr_dens", "gr_scat", "gr_mix" }, { "sh_pitch", "sh_time", "sh_rep", "sh_mix" } };
    static const char* strips[3][2] = { { "d_wave", "d_tail" }, { "gr_pitch", "gr_dir" }, { "sh_range", "sh_sweep" } };
    const int m = pedalMode();
    juce::Random rnd;
    for (int i = 0; i < 4; ++i)
        if (auto* p = proc.apvts.getParameter(knobs[m][i]))
        {
            float v = rnd.nextFloat();
            if (i == 3) v = 0.25f + 0.4f * v;            // keep MIX usable
            if (i == 2 && m != 1) v = juce::jmin(v, 0.7f); // tame feedback
            p->setValueNotifyingHost(v);
        }
    for (auto* id : strips[m])
        if (auto* p = proc.apvts.getParameter(id))
        {
            auto* c = dynamic_cast<juce::AudioParameterChoice*>(p);
            p->setValueNotifyingHost(p->convertTo0to1((float) rnd.nextInt(c->choices.size())));
        }
}

void HybridEditor::timerCallback()
{
    const int m = pedalMode();
    if (m != shownPedal)
    {
        shownPedal = m;
        for (int i = 0; i < 3; ++i)
            for (auto* c : pedals[i].comps) c->setVisible(i == m);
        repaint();
    }
    const int slot = (int) proc.apvts.getRawParameterValue("prog_bank")->load() * 8 + (int) proc.apvts.getRawParameterValue("prog_num")->load();
    const bool manual = proc.apvts.getRawParameterValue("prog_manual")->load() > 0.5f;
    auto t = (manual ? juce::String("MANUAL ") : juce::String()) + proc.programName(slot) + (recArmed ? "!" : "") + (bankArmed ? "?" : "");
    if (t != progText) { progText = t; repaint(); }
    if (! pitch.isMouseButtonDown() && std::abs(proc.pitchWheel.load() - (float) pitch.getValue()) > 0.01f)
        pitch.setValue(proc.pitchWheel.load(), juce::dontSendNotification);
    if (! mod.isMouseButtonDown() && std::abs(proc.modWheel.load() - (float) mod.getValue()) > 0.01f)
        mod.setValue(proc.modWheel.load(), juce::dontSendNotification);
}

void HybridEditor::place(juce::Component* c, float x, float y, float w, float h)
{
    c->setBounds(juce::Rectangle<float>(x * s, y * s, w * s, h * s).toNearestInt());
}
void HybridEditor::place(const juce::String& id, float x, float y, float w, float h)
{
    place(comp.at(id), x, y, w, h);
}

void HybridEditor::resized()
{
    s = (float) getWidth() / W;
    lnf.scale = wheelLnf.scale = pedalLnf.scale = s;
    sections.clear();

    const float X0 = CHEEK, IW = W - 2 * CHEEK, CELL = 58.f, PAD = 9.f;
    const float KH = 76.f, TH = 26.f;

    auto secW = [&](int cols) { return cols * CELL + 2 * PAD; };

    // generic section: title, knobs (cols per row), toggles (cols per row)
    auto section = [&](const juce::String& title, float sx, float sy, int cols,
                       std::vector<std::vector<juce::String>> knobRows, std::vector<std::vector<juce::String>> togRows,
                       float extraH = 0.f)
    {
        float y = sy + 22.f;
        for (auto& row : knobRows)
        {
            for (size_t i = 0; i < row.size(); ++i) place(row[i], sx + PAD + (float) i * CELL, y, CELL, KH);
            y += KH;
        }
        for (auto& row : togRows)
        {
            for (size_t i = 0; i < row.size(); ++i) place(row[i], sx + PAD + (float) i * CELL, y + 2.f, CELL, TH - 4.f);
            y += TH;
        }
        sections.push_back({ title, sx, sy, secW(cols), (y - sy) + 8.f + extraH });
    };

    // ---- row 1
    const int c1[] = { 3, 3, 4, 3, 4, 4 };
    float sum1 = 0; for (int c : c1) sum1 += secW(c);
    const float g1 = (IW - sum1) / 7.f;
    float x = X0 + g1; const float y1 = 12.f;
    section("POLY-MOD", x, y1, 3, { { "pm_env", "pm_osc" } }, { { "pm_f1", "pm_f2", "pm_p1" }, { "pm_p2", "pm_filt" } }); x += secW(3) + g1;
    section("OSCILLATOR A", x, y1, 3, { { "o1_freq", "o1_pw" } }, { { "o1_saw", "o1_pulse", "o1_sync" } }); x += secW(3) + g1;
    section("OSCILLATOR B", x, y1, 4, { { "o2_freq", "o2_fine", "o2_pw" } }, { { "o2_saw", "o2_tri", "o2_pulse", "o2_lo" }, { "o2_kbd" } }); x += secW(4) + g1;
    section("MIXER", x, y1, 3, { { "mx_o1", "mx_o2", "mx_noise" } }, {}); x += secW(3) + g1;
    section("FILTER", x, y1, 4, { { "f_cut", "f_res", "f_env", "f_kbd" }, { "f_a", "f_d", "f_s", "f_r" } }, {}); x += secW(4) + g1;
    section("AMPLIFIER", x, y1, 4, { { "a_a", "a_d", "a_s", "a_r" } }, {});

    // ---- row 2
    const int c2[] = { 3, 3, 5, 6, 4 };
    float sum2 = 0; for (int c : c2) sum2 += secW(c);
    const float g2 = (IW - sum2) / 6.f;
    x = X0 + g2; const float y2 = 198.f;
    section("LFO", x, y2, 3, { { "l_rate", "l_delay" } }, { { "l_tri", "l_saw", "l_sq" } }); x += secW(3) + g2;
    section("WHEEL-MOD", x, y2, 3, { { "w_mix", "w_amt" } }, { { "w_f1", "w_f2", "w_p1" }, { "w_p2", "w_filt" } }); x += secW(3) + g2;

    // programmer
    {
        const float pw = secW(5);
        for (int i = 0; i < 8; ++i) place(progBtns[i], x + PAD + (float) i * 35.5f, y2 + 66.f, 31.f, 30.f);
        const float bw = (pw - 2 * PAD - 4 * 4.f) / 5.f;
        juce::Component* row[] = { bankBtn, presetBtn, recBtn, tuneBtn, a440Btn };
        for (int i = 0; i < 5; ++i) place(row[i], x + PAD + (float) i * (bw + 4.f), y2 + 104.f, bw, 30.f);
        sections.push_back({ "PROGRAMMER", x, y2, pw, 148.f });
        x += pw + g2;
    }
    // pedal section
    {
        const float pw = secW(6);
        const float ex = x + PAD, ey = y2 + 22.f, ew = pw - 2 * PAD, eh = 92.f;
        // enclosure contents
        place(&modeBtn, ex + ew - 66.f, ey + 8.f, 58.f, 22.f);
        place(&rndBtn, ex + ew - 66.f, ey + 34.f, 58.f, 22.f);
        // strips (2 per pedal) + footswitches
        for (int i = 0; i < 3; ++i)
        {
            int si = 0, fi = 0;
            for (auto* c : pedals[i].comps)
            {
                if (dynamic_cast<ui::ChoiceStrip*>(c)) { place(c, ex + 92.f + (float) si * 92.f, ey + 40.f, 84.f, 18.f); ++si; }
                else if (dynamic_cast<ui::LedToggle*>(c)) { place(c, ex + 12.f + (float) fi * 76.f, ey + 66.f, 80.f, 22.f); ++fi; }
            }
        }
        for (int i = 0; i < 3; ++i)
        {
            int ki = 0;
            for (auto* c : pedals[i].comps)
                if (dynamic_cast<ui::Knob*>(c)) { place(c, ex + (float) ki * ((ew) / 4.f), ey + eh + 4.f, ew / 4.f, KH - 8.f); ++ki; }
        }
        sections.push_back({ "PEDAL", x, y2, pw, 22.f + eh + KH - 4.f });
        x += pw + g2;
    }
    section("MASTER", x, y2, 4, { { "m_vol", "m_tune", "m_glide", "fx_space" } }, {});

    // ---- lower: wheels + keys
    place(&pitch, CHEEK + 10.f, PANEL_H + 62.f, 20.f, 120.f);
    place(&mod, CHEEK + 36.f, PANEL_H + 62.f, 20.f, 120.f);
    keys.setBounds(juce::Rectangle<float>((CHEEK + 66.f) * s, (H - 214.f) * s, (IW - 66.f) * s, 214.f * s).toNearestInt());
    keys.setKeyWidth(keys.getWidth() / 36.f);
    repaint();
}

void HybridEditor::paint(juce::Graphics& g)
{
    // wood cheeks (painted black)
    g.fillAll(juce::Colour(0xff121212));
    for (int side = 0; side < 2; ++side)
    {
        auto r = juce::Rectangle<float>(side == 0 ? 0.f : (W - CHEEK) * s, 0.f, CHEEK * s, H * s);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1d1d1d), r.getX(), 0.f, juce::Colour(0xff0c0c0c), r.getRight(), 0.f, false));
        g.fillRect(r);
    }
    // panel
    auto panel = juce::Rectangle<float>(CHEEK * s, 0.f, (W - 2 * CHEEK) * s, PANEL_H * s);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff9c3a0), 0.f, 0.f, juce::Colour(0xfff2ac80), 0.f, PANEL_H * s, false));
    g.fillRect(panel);
    auto lower = juce::Rectangle<float>(CHEEK * s, PANEL_H * s, (W - 2 * CHEEK) * s, (H - PANEL_H) * s);
    g.setColour(juce::Colour(0xfff2ac80));
    g.fillRect(lower);
    g.setColour(juce::Colours::black.withAlpha(0.25f));
    g.fillRect(lower.withHeight(2.f * s));

    // brand strip
    g.setColour(ui::ink);
    g.setFont(ui::F(20.f * s, true));
    g.drawText("HYBRID POLY", juce::Rectangle<float>((CHEEK + 70.f) * s, (PANEL_H + 10.f) * s, 300.f * s, 28.f * s), juce::Justification::centredLeft, false);
    g.setFont(ui::F(11.f * s));
    g.drawText("8-VOICE ANALOG-STYLE SYNTHESIZER  |  61 KEYS  |  3 PEDALS", juce::Rectangle<float>((CHEEK + 250.f) * s, (PANEL_H + 12.f) * s, 600.f * s, 24.f * s), juce::Justification::centredLeft, false);
    g.setFont(ui::F(9.f * s, true));
    g.drawText("PITCH", juce::Rectangle<float>((CHEEK + 2.f) * s, (PANEL_H + 190.f) * s, 36.f * s, 12.f * s), juce::Justification::centred, false);
    g.drawText("MOD", juce::Rectangle<float>((CHEEK + 28.f) * s, (PANEL_H + 190.f) * s, 36.f * s, 12.f * s), juce::Justification::centred, false);

    // sections
    for (auto& sec : sections)
    {
        auto r = juce::Rectangle<float>(sec.x * s, sec.y * s, sec.w * s, sec.h * s);
        g.setColour(ui::ink.withAlpha(0.8f));
        g.drawRoundedRectangle(r, 4.f * s, 1.1f * s);
        g.setFont(ui::F(11.5f * s, true));
        g.drawText(sec.title, r.withHeight(20.f * s), juce::Justification::centred, false);
        g.drawHorizontalLine((int) (r.getY() + 20.f * s), r.getX() + 6 * s, r.getRight() - 6 * s);
    }

    // programmer display (red 7-segment, bank / program)
    for (auto& sec : sections)
        if (sec.title == "PROGRAMMER")
        {
            auto d = juce::Rectangle<float>((sec.x + 9.f) * s, (sec.y + 24.f) * s, (sec.w - 18.f) * s, 34.f * s);
            g.setColour(juce::Colour(0xff160805)); g.fillRoundedRectangle(d, 3.f * s);
            const int bank = (int) proc.apvts.getRawParameterValue("prog_bank")->load();
            const int num = (int) proc.apvts.getRawParameterValue("prog_num")->load();
            auto seg = [&](juce::Rectangle<float> r, int digit)
            {
                static const int m[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
                const float t = r.getWidth() * 0.16f, w = r.getWidth(), h = r.getHeight();
                const juce::Rectangle<float> sg[7] = {
                    { r.getX() + t, r.getY(), w - 2 * t, t }, { r.getRight() - t, r.getY() + t, t, h / 2 - t * 1.2f },
                    { r.getRight() - t, r.getCentreY() + t * 0.2f, t, h / 2 - t * 1.2f }, { r.getX() + t, r.getBottom() - t, w - 2 * t, t },
                    { r.getX(), r.getCentreY() + t * 0.2f, t, h / 2 - t * 1.2f }, { r.getX(), r.getY() + t, t, h / 2 - t * 1.2f },
                    { r.getX() + t, r.getCentreY() - t / 2, w - 2 * t, t } };
                for (int i = 0; i < 7; ++i)
                {
                    const bool on = (m[digit] >> i) & 1;
                    g.setColour(on ? juce::Colour(0xffff3a1a) : juce::Colour(0xff2a0f09));
                    g.fillRect(sg[i]);
                }
            };
            const float dh = 24.f * s, dw = 14.f * s, y0 = d.getY() + 5.f * s;
            seg({ d.getX() + 12.f * s, y0, dw, dh }, bank + 1);
            seg({ d.getX() + 34.f * s, y0, dw, dh }, num + 1);
            g.setColour(juce::Colour(0xffff6a3d));
            g.setFont(ui::F(11.5f * s, true));
            g.drawText(progText, juce::Rectangle<float>(d.getX() + 62.f * s, d.getY(), d.getWidth() - 68.f * s, 18.f * s), juce::Justification::centredRight, false);
            g.setColour(juce::Colour(0xffa8461f));
            g.setFont(ui::F(9.f * s));
            g.drawText(juce::String(hps::bankNames(bank)).toUpperCase(), juce::Rectangle<float>(d.getX() + 62.f * s, d.getY() + 17.f * s, d.getWidth() - 68.f * s, 14.f * s), juce::Justification::centredRight, false);
        }

    // pedal enclosure
    for (auto& sec : sections)
        if (sec.title == "PEDAL")
        {
            const int m = juce::jlimit(0, 2, shownPedal);
            const float ex = sec.x + 9.f, ey = sec.y + 22.f, ew = sec.w - 18.f, eh = 92.f;
            auto e = juce::Rectangle<float>(ex * s, ey * s, ew * s, eh * s);
            g.setColour(juce::Colours::black.withAlpha(0.3f)); g.fillRoundedRectangle(e.translated(0, 2 * s), 8.f * s);
            g.setGradientFill(juce::ColourGradient(juce::Colour(kPedalCol[m]).brighter(0.15f), e.getX(), e.getY(), juce::Colour(kPedalCol[m]).darker(0.12f), e.getX(), e.getBottom(), false));
            g.fillRoundedRectangle(e, 8.f * s);
            g.setColour(ui::ink); g.drawRoundedRectangle(e, 8.f * s, 1.2f * s);
            auto d = juce::Rectangle<float>((ex + 10.f) * s, (ey + 8.f) * s, 120.f * s, 26.f * s);
            g.setColour(juce::Colour(0xff111111)); g.fillRoundedRectangle(d, 3.f * s);
            g.setColour(juce::Colour(0xffff6a3d));
            g.setFont(ui::F(14.f * s, true));
            g.drawText(kPedalNames[m], d.withTrimmedLeft(8.f * s), juce::Justification::centredLeft, false);
            g.setFont(ui::F(8.5f * s, true));
            g.drawText(kPedalTag[m], d.withTrimmedRight(6.f * s), juce::Justification::centredRight, false);
        }
}
