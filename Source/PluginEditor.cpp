#include "PluginEditor.h"
#include "Presets.h"

static constexpr float W = 1480.f, H = 786.f, CHEEK = 54.f, PANEL_H = 580.f;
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
             { "l_rate", "RATE" }, { "l_delay", "DELAY" }, { "w_mix", "LFO/NSE" }, { "w_amt", "AMOUNT" },
             { "w_auto", "AUTO" }, { "s_start", "START" }, { "s_tune", "TUNE B" }, { "s_lvl", "SAMPLE" }, { "m_vol", "VOLUME" }, { "m_tune", "TUNE" }, { "m_glide", "GLIDE" }, { "m_drift", "DRIFT" }, { "m_drive", "DRIVE" },
             { "fx_space", "SPACE" }, { "p_tone", "TONE" }, { "p_rate", "RATE" }, { "p_depth", "DEPTH" } })
        knob(id, t);

    for (auto [id, t] : std::initializer_list<std::pair<const char*, const char*>> {
             { "pm_f1", "FREQ A" }, { "pm_f2", "FREQ B" }, { "pm_p1", "PW A" }, { "pm_p2", "PW B" }, { "pm_filt", "FILTER" },
             { "o1_saw", "SAW" }, { "o1_pulse", "PULSE" }, { "o1_sync", "SYNC" },
             { "o2_saw", "SAW" }, { "o2_tri", "TRI" }, { "o2_pulse", "PULSE" }, { "o2_lo", "LO FREQ" }, { "o2_kbd", "KBD" },
             { "l_tri", "TRI" }, { "l_saw", "SAW" }, { "l_sq", "SQR" },
             { "w_f1", "FREQ A" }, { "w_f2", "FREQ B" }, { "w_p1", "PW A" }, { "w_p2", "PW B" }, { "w_filt", "FILTER" },
             { "s_kbd", "KEYS" }, { "s_rev", "REV" }, { "s_loop", "LOOP" } })
        toggle(id, t);

    // ---- sample section
    pickA = new ui::SoundPicker(proc, "s_a", "A", juce::Colour(0xffff8a5c));
    pickB = new ui::SoundPicker(proc, "s_b", "B", juce::Colour(0xff7fd6d0));
    xy = new ui::XYPad(proc.apvts);
    for (juce::Component* k : { (juce::Component*) pickA, (juce::Component*) pickB, (juce::Component*) xy }) { owned.add(k); addAndMakeVisible(k); }
    soundsBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a1a1a));
    soundsBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff6f4ef));
    soundsBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser>("Choose the folder with your WAV sounds", hps::SampleBank::findFolder(), "*.wav");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                             [this](const juce::FileChooser& fc)
                             {
                                 auto f = fc.getResult();
                                 if (f.isDirectory()) { hps::SampleBank::rememberFolder(f); proc.loadSounds(f); }
                             });
    };
    addAndMakeVisible(soundsBtn);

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
    const std::vector<KD> pk[3] = {
        { { "d_time", "TIME" }, { "d_rep", "REPEAT" }, { "d_wob", "WOBBLE" }, { "d_mix", "MIX" } },
        { { "gr_size", "SIZE" }, { "gr_dens", "DENSITY" }, { "gr_scat", "SCATTER" }, { "gr_mix", "MIX" } },
        { { "sh_pitch", "PITCH" }, { "sh_time", "ECHO" }, { "sh_rep", "REPEAT" }, { "sh_glide", "GLIDE" }, { "sh_ramp", "RAMP" }, { "sh_mix", "MIX" } } };
    for (int i = 0; i < 3; ++i)
        for (auto& k : pk[i])
        {
            auto* kn = knob(k.id, k.t);
            pedals[i].comps.push_back(kn);
        }
    pdest = strip("p_dest", { "Mix", "Pitch", "Tone", "Space" }, juce::Colour(0x22000000), ui::ink);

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
    constrainer.setSizeLimits(740, 393, 1850, 983);
    setConstrainer(&constrainer);
    setResizable(true, true);
    setSize(1110, 590);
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
    if (proc.bankVersion.load() != seenBank) { seenBank = proc.bankVersion.load(); repaint(); }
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

    const float yA = 12.f, yB = 202.f, yC = 380.f, g = 10.f;

    // ---- row A: SAMPLE | FILTER | AMP
    {
        const float fw = secW(4), sw = IW - 2 * fw - 4.f * g;
        float xs = X0 + g;
        place(pickA, xs + 10.f, yA + 26.f, 300.f, 148.f);
        place(pickB, xs + 318.f, yA + 26.f, 300.f, 148.f);
        const float kx = xs + 636.f;
        place("s_start", kx, yA + 24.f, CELL, KH); place("s_tune", kx + CELL, yA + 24.f, CELL, KH);
        place("s_kbd", kx, yA + 104.f, CELL, TH - 4.f); place("s_rev", kx + CELL, yA + 104.f, CELL, TH - 4.f); place("s_loop", kx + 2 * CELL, yA + 104.f, CELL, TH - 4.f);
        place(&soundsBtn, kx + 2.f, yA + 138.f, 3 * CELL - 4.f, 26.f);
        sections.push_back({ "SAMPLE", xs, yA, sw, 182.f });
        xs += sw + g;
        section("FILTER", xs, yA, 4, { { "f_cut", "f_res", "f_env", "f_kbd" }, { "f_a", "f_d", "f_s", "f_r" } }, {}); xs += fw + g;
        section("AMPLIFIER", xs, yA, 4, { { "a_a", "a_d", "a_s", "a_r" } }, {});
    }

    // ---- row B: OSC A | OSC B | MIXER | POLY-MOD | LFO / WHEEL-MOD
    const int cB[] = { 3, 4, 4, 3, 5 };
    float sumB = 0; for (int cc : cB) sumB += secW(cc);
    const float gB = (IW - sumB) / 6.f;
    float x = X0 + gB;
    section("OSCILLATOR A", x, yB, 3, { { "o1_freq", "o1_pw" } }, { { "o1_saw", "o1_pulse", "o1_sync" } }); x += secW(3) + gB;
    section("OSCILLATOR B", x, yB, 4, { { "o2_freq", "o2_fine", "o2_pw" } }, { { "o2_saw", "o2_tri", "o2_pulse", "o2_lo" }, { "o2_kbd" } }); x += secW(4) + gB;
    section("MIXER", x, yB, 4, { { "mx_o1", "mx_o2", "mx_noise", "s_lvl" } }, {}); x += secW(4) + gB;
    section("POLY-MOD", x, yB, 3, { { "pm_env", "pm_osc" } }, { { "pm_f1", "pm_f2", "pm_p1" }, { "pm_p2", "pm_filt" } }); x += secW(3) + gB;

    // ---- LFO + wheel-mod merged
    const float modW = secW(5);
    {
        float yy = yB + 22.f;
        const char* kn[5] = { "l_rate", "l_delay", "w_mix", "w_amt", "w_auto" };
        for (int i = 0; i < 5; ++i) place(kn[i], x + PAD + (float) i * CELL, yy, CELL, KH);
        yy += KH;
        const char* sh[3] = { "l_tri", "l_saw", "l_sq" };
        for (int i = 0; i < 3; ++i) place(sh[i], x + PAD + (float) i * CELL, yy + 2.f, CELL, TH - 4.f);
        yy += TH + 12.f;
        const char* ds[5] = { "w_f1", "w_f2", "w_p1", "w_p2", "w_filt" };
        for (int i = 0; i < 5; ++i) place(ds[i], x + PAD + (float) i * CELL, yy + 2.f, CELL, TH - 4.f);
        yy += TH;
        sections.push_back({ "LFO / WHEEL-MOD", x, yB, modW, (yy - yB) + 8.f });
    }

    // ---- row C: PROGRAMMER | MASTER | MORPH XY | PEDAL
    const float y2 = yC, g2 = 10.f;
    const float progW = secW(4), mastW = secW(3), xyW = 214.f;
    const float pedW = IW - 5.f * g2 - progW - mastW - xyW;
    x = X0 + g2;
    {
        const float bw8 = (progW - 2 * PAD) / 8.f;
        for (int i = 0; i < 8; ++i) place(progBtns[i], x + PAD + (float) i * bw8, y2 + 64.f, bw8 - 3.f, 28.f);
        const float bw3 = (progW - 2 * PAD - 2 * 4.f) / 3.f;
        juce::Component* r1[] = { bankBtn, presetBtn, recBtn };
        for (int i = 0; i < 3; ++i) place(r1[i], x + PAD + (float) i * (bw3 + 4.f), y2 + 96.f, bw3, 26.f);
        const float bw2 = (progW - 2 * PAD - 4.f) / 2.f;
        place(tuneBtn, x + PAD, y2 + 126.f, bw2, 26.f);
        place(a440Btn, x + PAD + bw2 + 4.f, y2 + 126.f, bw2, 26.f);
        sections.push_back({ "PROGRAMMER", x, y2, progW, 22.f + 140.f + 8.f });
        x += progW + g2;
    }
    section("MASTER", x, y2, 3, { { "m_vol", "m_tune", "m_glide" }, { "m_drift", "m_drive" } }, {}); x += mastW + g2;
    place(xy, x + 10.f, y2 + 26.f, xyW - 20.f, 150.f);
    sections.push_back({ "MORPH  A / B  x  FX", x, y2, xyW, 190.f });
    x += xyW + g2;

    // pedal: enclosure + knobs (left), FX bus (right)
    {
        const float ph = 190.f;
        const float ex = x + PAD, ey = y2 + 22.f, inner = pedW - 2 * PAD;
        const float busW = 156.f, ew = inner - busW - 8.f, eh = 92.f;
        pedEx = ex; pedEy = ey; pedEw = ew; pedEh = eh; busX = ex + ew + 8.f; busW_ = busW;
        place(&modeBtn, ex + 138.f, ey + 8.f, 58.f, 22.f);
        place(&rndBtn, ex + 200.f, ey + 8.f, 58.f, 22.f);
        const float stripX = ex + ew - 124.f;
        for (int i = 0; i < 3; ++i)
        {
            int si = 0, fi = 0;
            for (auto* cc : pedals[i].comps)
            {
                if (dynamic_cast<ui::ChoiceStrip*>(cc)) { place(cc, stripX, ey + 10.f + (float) si * 26.f, 114.f, 20.f); ++si; }
                else if (dynamic_cast<ui::LedToggle*>(cc)) { place(cc, ex + 12.f + (float) fi * 86.f, ey + 62.f, 82.f, 24.f); ++fi; }
            }
        }
        for (int i = 0; i < 3; ++i)
        {
            int n = 0; for (auto* cc : pedals[i].comps) if (dynamic_cast<ui::Knob*>(cc)) ++n;
            const float slot = ew / 6.f, off = (6 - n) * slot * 0.5f;
            int ki = 0;
            for (auto* cc : pedals[i].comps)
                if (dynamic_cast<ui::Knob*>(cc)) { place(cc, ex + off + (float) ki * slot, ey + eh + 4.f, slot, ph - 22.f - eh - 10.f); ++ki; }
        }
        // FX bus: SPACE TONE / RATE DEPTH + destination strip
        const float kw = busW / 2.f, kh = 60.f;
        place("fx_space", busX + 0.f, ey + 12.f, kw, kh);
        place("p_tone", busX + kw, ey + 12.f, kw, kh);
        place("p_rate", busX + 0.f, ey + 84.f, kw, kh);
        place("p_depth", busX + kw, ey + 84.f, kw, kh);
        place(pdest, busX + 8.f, ey + 146.f, busW - 16.f, 16.f);
        sections.push_back({ "PEDAL", x, y2, pedW, ph });
    }

    // ---- lower: wheels + keys
    place(&pitch, CHEEK + 10.f, PANEL_H + 40.f, 20.f, 118.f);
    place(&mod, CHEEK + 36.f, PANEL_H + 40.f, 20.f, 118.f);
    keys.setBounds(juce::Rectangle<float>((CHEEK + 66.f) * s, (PANEL_H + 44.f) * s, (IW - 66.f) * s, (H - PANEL_H - 44.f) * s).toNearestInt());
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
    g.drawText("PITCH", juce::Rectangle<float>((CHEEK + 2.f) * s, (PANEL_H + 164.f) * s, 36.f * s, 12.f * s), juce::Justification::centred, false);
    g.drawText("MOD", juce::Rectangle<float>((CHEEK + 28.f) * s, (PANEL_H + 164.f) * s, 36.f * s, 12.f * s), juce::Justification::centred, false);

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

    // pedal enclosure + fx bus
    for (auto& sec : sections)
        if (sec.title == "PEDAL")
        {
            const int m = juce::jlimit(0, 2, shownPedal);
            auto e = juce::Rectangle<float>(pedEx * s, pedEy * s, pedEw * s, pedEh * s);
            g.setColour(juce::Colours::black.withAlpha(0.3f)); g.fillRoundedRectangle(e.translated(0, 2 * s), 8.f * s);
            g.setGradientFill(juce::ColourGradient(juce::Colour(kPedalCol[m]).brighter(0.15f), e.getX(), e.getY(), juce::Colour(kPedalCol[m]).darker(0.12f), e.getX(), e.getBottom(), false));
            g.fillRoundedRectangle(e, 8.f * s);
            g.setColour(ui::ink); g.drawRoundedRectangle(e, 8.f * s, 1.2f * s);
            auto d = juce::Rectangle<float>((pedEx + 10.f) * s, (pedEy + 8.f) * s, 120.f * s, 26.f * s);
            g.setColour(juce::Colour(0xff111111)); g.fillRoundedRectangle(d, 3.f * s);
            g.setColour(juce::Colour(0xffff6a3d));
            g.setFont(ui::F(14.f * s, true));
            g.drawText(kPedalNames[m], d.withTrimmedLeft(8.f * s), juce::Justification::centredLeft, false);
            g.setFont(ui::F(8.5f * s, true));
            g.drawText(kPedalTag[m], d.withTrimmedRight(6.f * s), juce::Justification::centredRight, false);

            // bus block
            auto bus = juce::Rectangle<float>(busX * s, pedEy * s, busW_ * s, (sec.h - 22.f - 4.f) * s);
            g.setColour(ui::ink.withAlpha(0.35f)); g.drawRoundedRectangle(bus, 6.f * s, 1.f * s);
            g.setColour(ui::ink); g.setFont(ui::F(8.5f * s, true));
            g.drawText("BUS", bus.withHeight(12.f * s).withTrimmedLeft(8.f * s), juce::Justification::centredLeft, false);
            g.drawText("MOTION", juce::Rectangle<float>(busX * s, (pedEy + 72.f) * s, busW_ * s, 11.f * s), juce::Justification::centred, false);
        }

    // sample bank status
    for (auto& sec : sections)
        if (sec.title == "SAMPLE")
        {
            const auto* b = proc.bank();
            g.setColour(ui::ink.withAlpha(0.8f)); g.setFont(ui::F(9.f * s, true));
            g.drawText(b ? juce::String(b->size()) + " SOUNDS LOADED" : (proc.loadingSounds.load() ? "LOADING SOUNDS..." : "NO SOUNDS FOLDER - CLICK SOUNDS..."),
                       juce::Rectangle<float>((sec.x + 636.f) * s, (sec.y + 168.f) * s, 180.f * s, 12.f * s), juce::Justification::centred, false);
        }

    // caption rows inside the merged LFO / WHEEL-MOD section
    for (auto& sec : sections)
        if (sec.title == "LFO / WHEEL-MOD")
        {
            g.setColour(ui::ink.withAlpha(0.75f)); g.setFont(ui::F(8.5f * s, true));
            g.drawText("LFO WAVE", juce::Rectangle<float>((sec.x + 9.f + 3 * 58.f) * s, (sec.y + 22.f + 76.f + 2.f) * s, 116.f * s, 22.f * s), juce::Justification::centred, false);
            g.drawText("WHEEL / AUTO  DESTINATION", juce::Rectangle<float>((sec.x + 9.f) * s, (sec.y + 22.f + 76.f + 26.f) * s, 290.f * s, 12.f * s), juce::Justification::centred, false);
        }
}
