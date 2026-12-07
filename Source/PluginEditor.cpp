#include "PluginEditor.h"

static constexpr float W = 1480.f, H = 864.f, CHEEK = 54.f, PANEL_H = 674.f, HDR = 44.f;

struct PedalStyle { const char* name; const char* tag; juce::uint32 body, print, tick; };
static const PedalStyle kPedal[3] = {
    { "DRIFT", "TAPE DELAY",  0xff14a89c, 0xfffaf6ec, 0xfff6f4ef },
    { "GRAIN", "GRANULAR",    0xff8a5cf0, 0xfffaf6ec, 0xfff6f4ef },
    { "SHIFT", "PITCH ECHO",  0xfff3b82d, 0xff1a1410, 0xff111111 } };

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
    for (int i = 0; i < 3; ++i) { pedalLnf[i].cap = juce::Colour(0xff222226); pedalLnf[i].tick = juce::Colour(kPedal[i].tick); }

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

    // ---- sample section (two layers, randomise, sounds folder)
    pickA = new ui::SoundPicker(proc, "s_a", "A", juce::Colour(0xffff8a5c));
    pickB = new ui::SoundPicker(proc, "s_b", "B", juce::Colour(0xff7fd6d0));
    xy = new ui::XYPad(proc.apvts);
    for (juce::Component* k : { (juce::Component*) pickA, (juce::Component*) pickB, (juce::Component*) xy }) { owned.add(k); addAndMakeVisible(k); }
    diceA = new ui::DiceButton(juce::Colour(0xffff8a5c)); diceB = new ui::DiceButton(juce::Colour(0xff7fd6d0));
    for (auto* d : { diceA, diceB }) { owned.add(d); addAndMakeVisible(d); }
    diceA->onClick = [this] { proc.randomiseSamples(0); };
    diceB->onClick = [this] { proc.randomiseSamples(1); };
    diceA->onContext = [this] { rndMenu(diceA); };
    diceB->onContext = [this] { rndMenu(diceB); };
    for (auto* b : { &soundsBtn, &rndBothBtn, &browseBtn, &saveBtn })
    {
        b->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a1a1a));
        b->setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff6f4ef));
        addAndMakeVisible(b);
    }
    rndBothBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xffe8782a));
    rndBothBtn.onClick = [this] { proc.randomiseSamples(2); };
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

    // ---- header: preset display + library browser
    display = new ui::PresetDisplay(proc);
    owned.add(display); addAndMakeVisible(display);
    display->onBrowse = [this] { showBrowser(browser == nullptr || ! browser->isVisible()); };
    browseBtn.onClick = [this] { showBrowser(browser == nullptr || ! browser->isVisible()); };
    saveBtn.onClick = [this] { openSaveDialog(); };
    a440Btn = new ui::PanelButton("A-440", true);
    a440Btn->lit = [this] { return proc.a440.load(); };
    a440Btn->onClick = [this] { proc.a440 = ! proc.a440.load(); a440Btn->repaint(); };
    owned.add(a440Btn); addAndMakeVisible(a440Btn);

    // ---- pedals: three always-visible stomp boxes
    struct KD { const char* id; const char* t; };
    const std::vector<KD> pk[3] = {
        { { "d_time", "TIME" }, { "d_rep", "REPEAT" }, { "d_wob", "WOBBLE" }, { "d_mix", "MIX" } },
        { { "gr_size", "SIZE" }, { "gr_dens", "DENSITY" }, { "gr_scat", "SCATTER" }, { "gr_mix", "MIX" } },
        { { "sh_pitch", "PITCH" }, { "sh_time", "ECHO" }, { "sh_rep", "REPEAT" }, { "sh_glide", "GLIDE" }, { "sh_ramp", "RAMP" }, { "sh_mix", "MIX" } } };
    struct SD { const char* id; juce::StringArray o; };
    const std::vector<SD> ps[3] = {
        { { "d_wave", { "Sine", "Tri", "Rand" } }, { "d_tail", { "Cut", "Trail", "Frz" } } },
        { { "gr_pitch", { "-Oct", "Uni", "5th", "+Oct" } }, { "gr_dir", { "Fwd", "Rev", "Rand" } } },
        { { "sh_range", { "-Oct", "5th", "+Oct" } }, { "sh_sweep", { "Up", "Both", "Dn" } } } };
    const char* footId[3] = { "d_on", "gr_on", "sh_on" };
    for (int i = 0; i < 3; ++i)
    {
        auto& pu = pedals[i];
        for (auto& k : pk[i])
        {
            auto* kn = knob(k.id, k.t);
            kn->textCol = juce::Colour(kPedal[i].print);
            pu.knobs.push_back(kn); pu.knobIds.push_back(k.id);
        }
        for (auto& sd : ps[i])
        {
            auto* st = strip(sd.id, sd.o, juce::Colour(0x66000000), juce::Colour(0xfff0eee8));
            st->selFill = juce::Colour(0xfff6f4ef); st->selText = ui::ink;
            pu.strips.push_back(st); pu.stripIds.push_back(sd.id);
        }
        pu.foot = new ui::FootSwitch(proc.apvts, footId[i], juce::Colour(0xffff2a1a));
        owned.add(pu.foot); addAndMakeVisible(pu.foot);
        pu.dice = new ui::DiceButton(juce::Colour(0xfff6f4ef));
        pu.dice->onClick = [this, i] { randomisePedal(i); };
        owned.add(pu.dice); addAndMakeVisible(pu.dice);
    }
    pedals[1].extra = toggle("gr_hold", "FREEZE");
    pedals[2].extra = toggle("sh_rampon", "RAMP");
    pedals[1].extra->setColour(juce::ToggleButton::textColourId, juce::Colour(kPedal[1].print));
    pdest = strip("p_dest", { "Mix", "Pitch", "Tone", "Space" }, juce::Colour(0x22000000), ui::ink);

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
        if (dynamic_cast<ui::ChoiceStrip*>(c) == nullptr && dynamic_cast<ui::DiceButton*>(c) == nullptr
            && dynamic_cast<ui::FootSwitch*>(c) == nullptr && dynamic_cast<ui::PresetDisplay*>(c) == nullptr) c->setLookAndFeel(&lnf);
    for (int i = 0; i < 3; ++i)
    {
        for (auto* k : pedals[i].knobs) k->setLookAndFeel(&pedalLnf[i]);
        if (pedals[i].extra) pedals[i].extra->setLookAndFeel(&pedalLnf[i]);
    }
    pedals[0].extra = nullptr;

    browser = new ui::LibraryBrowser(proc);
    owned.add(browser); addChildComponent(browser);
    browser->onClose = [this] { showBrowser(false); };

    constrainer.setFixedAspectRatio((double) (W / H));
    constrainer.setSizeLimits(740, 432, 1850, 1081);
    setConstrainer(&constrainer);
    setResizable(true, true);
    setSize(1110, 648);
    startTimerHz(20);
    timerCallback();
}

HybridEditor::~HybridEditor()
{
    stopTimer();
    pitch.setLookAndFeel(nullptr); mod.setLookAndFeel(nullptr);
    for (auto* c : owned) c->setLookAndFeel(nullptr);
}

void HybridEditor::showBrowser(bool show)
{
    if (show) { browser->refresh(); browser->setVisible(true); browser->toFront(true); browser->grabKeyboardFocus(); }
    else browser->setVisible(false);
    resized();
}

void HybridEditor::rndMenu(juce::Component* target)
{
    auto* b = proc.bank(); if (b == nullptr) return;
    std::set<juce::String> cats, fams;
    for (int i = 0; i < b->size(); ++i) { cats.insert(b->meta(i)->cat); fams.insert(b->meta(i)->fam); }
    juce::PopupMenu m; m.addSectionHeader("RANDOMISE FROM");
    int id = 1; std::map<int, juce::String> ids;
    auto add = [&](const juce::String& label, const juce::String& pool)
    { ids[id] = pool; m.addItem(id, label, true, proc.lib.rndPool == pool); ++id; };
    add("All sounds", "");
    m.addSeparator();
    for (auto& c : cats) if (c.isNotEmpty()) add("Category: " + c, "cat:" + c);
    m.addSeparator();
    for (auto& f : fams) if (f.isNotEmpty()) add("Instrument: " + f, "fam:" + f);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target), [this, ids](int r)
    {
        auto it = ids.find(r);
        if (it != ids.end()) { proc.lib.rndPool = it->second; proc.lib.save(); repaint(); }
    });
}

void HybridEditor::openSaveDialog()
{
    auto* w = new juce::AlertWindow("Save preset", "Give it a name, pick a type and add tags (space separated).", juce::MessageBoxIconType::NoIcon, this);
    const int ci = proc.currentIndex();
    const hps::Preset* cur = ci >= 0 ? &proc.lib.presets[(size_t) ci] : nullptr;
    juce::StringArray types = hps::Library::typeOrder();
    w->addTextEditor("name", cur ? (cur->user ? cur->name : "My " + cur->name) : juce::String("My Preset"), "Name:");
    w->addComboBox("type", types, "Type:");
    if (cur) w->getComboBoxComponent("type")->setText(cur->type, juce::dontSendNotification);
    else w->getComboBoxComponent("type")->setSelectedItemIndex(0);
    w->addTextEditor("tags", cur ? cur->tags : juce::String(), "Tags:");
    w->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int r)
    {
        if (r == 1)
        {
            auto name = w->getTextEditorContents("name").trim();
            if (name.isNotEmpty())
                proc.saveUserPreset(name, w->getComboBoxComponent("type")->getText(), w->getTextEditorContents("tags"));
        }
    }), true);
}

void HybridEditor::randomisePedal(int m)
{
    juce::Random rnd;
    auto& pu = pedals[m];
    for (auto* id : pu.knobIds)
        if (auto* p = proc.apvts.getParameter(id))
        {
            const juce::String s(id);
            float v = rnd.nextFloat();
            if (s.endsWith("_mix")) v = 0.25f + 0.4f * v;     // keep MIX usable
            if (s.endsWith("_rep")) v = juce::jmin(v, 0.7f);  // tame feedback
            p->beginChangeGesture(); p->setValueNotifyingHost(v); p->endChangeGesture();
        }
    for (auto* id : pu.stripIds)
        if (auto* p = proc.apvts.getParameter(id))
        {
            auto* c = dynamic_cast<juce::AudioParameterChoice*>(p);
            p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float) rnd.nextInt(c->choices.size()))); p->endChangeGesture();
        }
}

void HybridEditor::timerCallback()
{
    bool dirty = false;
    if (proc.bankVersion.load() != seenBank) { seenBank = proc.bankVersion.load(); dirty = true; }
    if (proc.presetVersion.load() != seenPreset)
    {
        seenPreset = proc.presetVersion.load(); dirty = true;
        if (browser != nullptr && browser->isVisible()) browser->rebuild();
    }
    if (dirty) { display->repaint(); repaint(); }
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
    lnf.scale = wheelLnf.scale = s;
    for (auto& l : pedalLnf) l.scale = s;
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

    const float yA = 50.f, yB = 244.f, yC = 422.f, ROWC = 244.f, g = 10.f;

    // ---- header: brand | preset display | browse | save
    {
        const float dw = 560.f, dx = (W - dw) / 2.f;
        place(display, dx, 6.f, dw, 34.f);
        place(&browseBtn, dx + dw + 10.f, 9.f, 92.f, 28.f);
        place(&saveBtn, dx + dw + 108.f, 9.f, 70.f, 28.f);
    }

    // ---- row A: SAMPLE | FILTER | AMP
    {
        const float fw = secW(4), sw = IW - 2 * fw - 4.f * g;
        float xs = X0 + g;
        place(pickA, xs + 10.f, yA + 26.f, 300.f, 148.f);
        place(pickB, xs + 318.f, yA + 26.f, 300.f, 148.f);
        place(diceA, xs + 10.f + 300.f - 34.f, yA + 31.f, 28.f, 28.f);
        place(diceB, xs + 318.f + 300.f - 34.f, yA + 31.f, 28.f, 28.f);
        const float kx = xs + 636.f;
        place("s_start", kx, yA + 24.f, CELL, KH); place("s_tune", kx + CELL, yA + 24.f, CELL, KH);
        place("s_kbd", kx, yA + 104.f, CELL, TH - 4.f); place("s_rev", kx + CELL, yA + 104.f, CELL, TH - 4.f); place("s_loop", kx + 2 * CELL, yA + 104.f, CELL, TH - 4.f);
        place(&rndBothBtn, kx + 2.f, yA + 130.f, 3 * CELL - 4.f, 22.f);
        place(&soundsBtn, kx + 2.f, yA + 155.f, 3 * CELL - 4.f, 20.f);
        sections.push_back({ "SAMPLE", xs, yA, sw, 186.f });
        xs += sw + g;
        section("FILTER", xs, yA, 4, { { "f_cut", "f_res", "f_env", "f_kbd" }, { "f_a", "f_d", "f_s", "f_r" } }, {}, 4.f); xs += fw + g;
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
    {
        const float modW = secW(5);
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

    // ---- row C: MASTER | MORPH XY | FX BUS | PEDALS
    const float g2 = 10.f, mastW = secW(3), xyW = 214.f, busW = secW(2);
    x = X0 + g2;
    {
        const char* r1[3] = { "m_vol", "m_tune", "m_glide" };
        for (int i = 0; i < 3; ++i) place(r1[i], x + PAD + (float) i * CELL, yC + 22.f, CELL, KH);
        place("m_drift", x + PAD, yC + 22.f + KH, CELL, KH); place("m_drive", x + PAD + CELL, yC + 22.f + KH, CELL, KH);
        place(a440Btn, x + PAD, yC + 22.f + 2.f * KH + 14.f, 3.f * CELL, 30.f);
        sections.push_back({ "MASTER", x, yC, mastW, ROWC });
        x += mastW + g2;
    }
    place(xy, x + 10.f, yC + 26.f, xyW - 20.f, ROWC - 26.f - 12.f);
    sections.push_back({ "MORPH  A / B  x  FX", x, yC, xyW, ROWC });
    x += xyW + g2;
    {
        place("fx_space", x + PAD, yC + 22.f, CELL, KH); place("p_tone", x + PAD + CELL, yC + 22.f, CELL, KH);
        place("p_rate", x + PAD, yC + 22.f + KH + 14.f, CELL, KH); place("p_depth", x + PAD + CELL, yC + 22.f + KH + 14.f, CELL, KH);
        place(pdest, x + 8.f, yC + 22.f + 2.f * KH + 22.f, busW - 16.f, 18.f);
        busX = x;
        sections.push_back({ "FX BUS", x, yC, busW, ROWC });
        x += busW + g2;
    }
    {
        const float pedW = X0 + IW - g2 - x, gp = 10.f;
        const float pw = (pedW - 2.f * PAD - 2.f * gp) / 3.f, eh = ROWC - 22.f - 2.f - 8.f;
        const float cw = (pw - 24.f) / 3.f, kh = 56.f;
        for (int i = 0; i < 3; ++i)
        {
            auto& pu = pedals[i];
            const float ex = x + PAD + (float) i * (pw + gp), ey = yC + 24.f;
            pu.x = ex; pu.y = ey; pu.w = pw; pu.h = eh;
            place(pu.dice, ex + pw - 36.f, ey + 8.f, 26.f, 26.f);
            for (size_t k = 0; k < pu.knobs.size(); ++k)
            {
                const int col = (int) k % 3, row = (int) k / 3;
                place(pu.knobs[k], ex + 12.f + (float) col * cw, ey + 42.f + (float) row * kh, cw, kh);
            }
            if (pu.knobs.size() == 4)
            {
                place(pu.strips[0], ex + 12.f + cw + 4.f, ey + 108.f, 2.f * cw - 4.f, 20.f);
                place(pu.strips[1], ex + 12.f + cw + 4.f, ey + 134.f, 2.f * cw - 4.f, 20.f);
            }
            else
            {
                const float sw2 = (pw - 24.f - 8.f) / 2.f;
                place(pu.strips[0], ex + 12.f, ey + 156.f, sw2, 18.f);
                place(pu.strips[1], ex + 12.f + sw2 + 8.f, ey + 156.f, sw2, 18.f);
            }
            place(pu.foot, ex + pw * 0.5f - 24.f, ey + eh - 44.f, 48.f, 38.f);
            if (pu.extra) place(pu.extra, ex + 12.f, ey + eh - 32.f, 76.f, 22.f);
        }
        sections.push_back({ "PEDALS", x, yC, pedW, ROWC });
    }

    // ---- lower: wheels + keys
    place(&pitch, CHEEK + 10.f, PANEL_H + 40.f, 20.f, 118.f);
    place(&mod, CHEEK + 36.f, PANEL_H + 40.f, 20.f, 118.f);
    keys.setBounds(juce::Rectangle<float>((CHEEK + 66.f) * s, (PANEL_H + 20.f) * s, (IW - 66.f) * s, (H - PANEL_H - 20.f) * s).toNearestInt());
    keys.setKeyWidth(keys.getWidth() / 36.f);
    if (browser != nullptr) place(browser, X0 + 6.f, HDR + 4.f, IW - 12.f, PANEL_H - HDR - 10.f);
    repaint();
}

static void silkWave(juce::Graphics& g, juce::Rectangle<float> r, int kind, juce::Colour c, float sc)
{
    g.setColour(c.withAlpha(0.85f));
    juce::Path p;
    if (kind == 0)      // tape: sine
    {
        for (int i = 0; i <= 40; ++i)
        {
            const float t = (float) i / 40.f, px = r.getX() + t * r.getWidth(), py = r.getCentreY() + std::sin(t * 12.566f) * r.getHeight() * 0.35f;
            if (i == 0) p.startNewSubPath(px, py); else p.lineTo(px, py);
        }
        g.strokePath(p, juce::PathStrokeType(1.6f * sc));
    }
    else if (kind == 1) // grain: scattered dots
    {
        juce::Random rn(7);
        for (int i = 0; i < 16; ++i) g.fillEllipse(r.getX() + rn.nextFloat() * r.getWidth(), r.getY() + rn.nextFloat() * r.getHeight(), (1.2f + rn.nextFloat() * 2.4f) * sc, (1.2f + rn.nextFloat() * 2.4f) * sc);
    }
    else                // shift: stepped arrows
    {
        for (int i = 0; i < 4; ++i)
        {
            const float px = r.getX() + (float) i * r.getWidth() / 4.f, h = r.getHeight() * (0.3f + 0.2f * (float) i);
            g.fillRect(px, r.getBottom() - h, r.getWidth() / 5.f, h);
        }
    }
}

void HybridEditor::paint(juce::Graphics& g)
{
    // black cheeks
    g.fillAll(juce::Colour(0xff121212));
    for (int side = 0; side < 2; ++side)
    {
        auto r = juce::Rectangle<float>(side == 0 ? 0.f : (W - CHEEK) * s, 0.f, CHEEK * s, H * s);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1d1d1d), r.getX(), 0.f, juce::Colour(0xff0c0c0c), r.getRight(), 0.f, false));
        g.fillRect(r);
    }
    auto panel = juce::Rectangle<float>(CHEEK * s, 0.f, (W - 2 * CHEEK) * s, PANEL_H * s);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff9c3a0), 0.f, 0.f, juce::Colour(0xfff2ac80), 0.f, PANEL_H * s, false));
    g.fillRect(panel);
    auto lower = juce::Rectangle<float>(CHEEK * s, PANEL_H * s, (W - 2 * CHEEK) * s, (H - PANEL_H) * s);
    g.setColour(juce::Colour(0xfff2ac80));
    g.fillRect(lower);
    g.setColour(juce::Colours::black.withAlpha(0.25f));
    g.fillRect(lower.withHeight(2.f * s));

    // header: brand + rule
    g.setColour(ui::ink);
    g.setFont(ui::F(19.f * s, true));
    g.drawText("HYBRID POLY", juce::Rectangle<float>((CHEEK + 14.f) * s, 4.f * s, 260.f * s, 22.f * s), juce::Justification::centredLeft, false);
    g.setFont(ui::F(8.5f * s, true));
    g.setColour(ui::ink.withAlpha(0.7f));
    g.drawText("SAMPLE-BASED HYBRID SYNTHESIZER", juce::Rectangle<float>((CHEEK + 14.f) * s, 24.f * s, 260.f * s, 14.f * s), juce::Justification::centredLeft, false);
    g.setColour(ui::ink.withAlpha(0.35f));
    g.drawHorizontalLine((int) ((HDR + 2.f) * s), (CHEEK + 10.f) * s, (W - CHEEK - 10.f) * s);

    g.setColour(ui::ink);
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

    // stomp boxes
    for (int i = 0; i < 3; ++i)
    {
        const auto& pu = pedals[i]; const auto& st = kPedal[i];
        const juce::Colour body(st.body), print(st.print);
        auto e = juce::Rectangle<float>(pu.x * s, pu.y * s, pu.w * s, pu.h * s);
        const float rad = 11.f * s;
        // jacks on the sides
        for (int side = 0; side < 2; ++side)
            for (float jy : { 62.f, 92.f })
            {
                auto j = juce::Rectangle<float>(side == 0 ? e.getX() - 4.f * s : e.getRight() - 1.f * s, e.getY() + jy * s, 5.f * s, 15.f * s);
                g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe9e9e6), j.getX(), 0.f, juce::Colour(0xff6c6f74), j.getRight(), 0.f, false));
                g.fillRoundedRectangle(j, 1.5f * s);
            }
        g.setColour(juce::Colours::black.withAlpha(0.38f)); g.fillRoundedRectangle(e.translated(0.f, 3.f * s), rad);
        g.setGradientFill(juce::ColourGradient(body.brighter(0.22f), e.getX(), e.getY(), body.darker(0.28f), e.getRight(), e.getBottom(), false));
        g.fillRoundedRectangle(e, rad);
        // powder-coat gloss
        {
            juce::Path clip; clip.addRoundedRectangle(e, rad);
            g.saveState(); g.reduceClipRegion(clip);
            g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.22f), e.getX(), e.getY(), juce::Colours::white.withAlpha(0.f), e.getX() + e.getWidth() * 0.5f, e.getY() + e.getHeight() * 0.55f, false));
            g.fillRect(e);
            juce::Random sp(11 + i);
            g.setColour(juce::Colours::white.withAlpha(0.05f));
            for (int k = 0; k < 140; ++k) g.fillRect(e.getX() + sp.nextFloat() * e.getWidth(), e.getY() + sp.nextFloat() * e.getHeight(), 1.2f * s, 1.2f * s);
            g.restoreState();
        }
        g.setColour(juce::Colours::black.withAlpha(0.55f)); g.drawRoundedRectangle(e, rad, 1.3f * s);
        // silkscreen
        g.setColour(print.withAlpha(0.55f));
        g.drawRoundedRectangle(e.reduced(5.f * s), rad - 3.f * s, 1.f * s);
        g.setColour(print);
        g.setFont(ui::F(19.f * s, true));
        g.drawText(st.name, juce::Rectangle<float>(e.getX() + 14.f * s, e.getY() + 8.f * s, 110.f * s, 22.f * s), juce::Justification::centredLeft, false);
        g.setFont(ui::F(8.f * s, true));
        g.drawText(st.tag, juce::Rectangle<float>(e.getX() + 15.f * s, e.getY() + 28.f * s, 110.f * s, 11.f * s), juce::Justification::centredLeft, false);
        silkWave(g, juce::Rectangle<float>(e.getX() + 112.f * s, e.getY() + 12.f * s, (pu.w - 164.f) * s, 18.f * s), i, print, s);
        g.setFont(ui::F(7.5f * s, true)); g.setColour(print.withAlpha(0.8f));
        g.drawText("BYPASS", juce::Rectangle<float>(e.getX() + e.getWidth() * 0.5f + 26.f * s, e.getBottom() - 22.f * s, 50.f * s, 10.f * s), juce::Justification::centredLeft, false);
    }

    // FX bus captions
    g.setColour(ui::ink); g.setFont(ui::F(8.5f * s, true));
    g.drawText("MOTION LFO", juce::Rectangle<float>(busX * s, (422.f + 22.f + 76.f + 1.f) * s, (2 * 58.f + 18.f) * s, 12.f * s), juce::Justification::centred, false);

    // sample bank status
    for (auto& sec : sections)
        if (sec.title == "SAMPLE")
        {
            const auto* b = proc.bank();
            const auto pool = proc.lib.rndPool.isEmpty() ? juce::String("ALL") : proc.lib.rndPool.fromFirstOccurrenceOf(":", false, false).toUpperCase();
            g.setColour(ui::ink.withAlpha(0.8f)); g.setFont(ui::F(8.5f * s, true));
            g.drawText(b ? juce::String(b->size()) + " SOUNDS  |  RND: " + pool : (proc.loadingSounds.load() ? "LOADING SOUNDS..." : "NO SOUNDS FOLDER - CLICK SOUNDS..."),
                       juce::Rectangle<float>((sec.x + 636.f) * s, (sec.y + 174.f) * s, 180.f * s, 11.f * s), juce::Justification::centred, false);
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
