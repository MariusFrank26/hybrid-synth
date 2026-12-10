#include "PluginEditor.h"
#include "Art.h"

static constexpr float W = 1480.f, H = 1000.f, CHEEK = 54.f, PANEL_H = 810.f, HDR = 44.f;

ui::Knob* HybridEditor::knob(const juce::String& id, const juce::String& text)
{
    auto* k = new ui::Knob(proc.apvts, id, text);
    // tuning knobs: snap to semitone markers on mouse release (48 st over full range)
    if (id == "o1_freq") k->setSnap(48);
    else if (id == "s_tune") k->setStepped(48);              // Tune B: whole semitones, +/- 24
    else if (id == "m_tune") k->setStepped(24);              // master tune: whole semitones, +/- 12
    else if (id == "o2_freq") k->setSnap(48, 0.34f, [this] { return proc.apvts.getRawParameterValue("o2_lo")->load() < 0.5f; });
    else if (id == "o2_fine") k->setSnapCentre();
    k->onContext = [this](ui::Knob& kk)
    {
        const auto pid = kk.paramId(); const int cc = proc.ccFor(pid);
        juce::PopupMenu m; m.addItem(1, "MIDI learn  (then move a controller)");
        if (cc >= 0) m.addItem(2, "Clear MIDI mapping (CC " + juce::String(cc) + ")");
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&kk), [this, pid](int r)
        { if (r == 1) proc.startLearn(pid); else if (r == 2) proc.clearLearn(pid); refreshLearnMarks(); });
    };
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
      keys(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard), skel(p.keyboardState)
{
    setLookAndFeel(&ui::sharedLnf());
    lnf.cap = juce::Colour(0xfff6f4ef); lnf.tick = ui::accent;
    wheelLnf.cap = lnf.cap;
    for (int i = 0; i < 3; ++i) { pedalLnf[i].cap = juce::Colour(0xff222226); pedalLnf[i].tick = juce::Colour(hps::kPedals[hps::kFixedPedal[i]].tick); }
    for (auto& l : fxLnf) l.cap = juce::Colour(0xff222226);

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
             { "w_auto", "AUTO" }, { "s_start", "START" }, { "s_tune", "TUNE B" }, { "s_lvl", "SAMPLE" }, { "m_vol", "VOLUME" }, { "m_tune", "TUNE" }, { "m_glide", "GLIDE" }, { "m_drift", "DRIFT" }, { "m_drive", "DRIVE" }, { "m_velo", "VELOCITY" }, { "s_var", "HUMANIZE" } })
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
    pickA = new ui::SoundPicker(proc, "s_a", "A", ui::accent.brighter(0.25f));
    pickB = new ui::SoundPicker(proc, "s_b", "B", juce::Colour(0xff7fd6d0));
    xy = new ui::XYPad(proc.apvts);
    for (juce::Component* k : { (juce::Component*) pickA, (juce::Component*) pickB, (juce::Component*) xy }) { owned.add(k); addAndMakeVisible(k); }
    diceA = new ui::DiceButton(ui::accent.brighter(0.25f)); diceB = new ui::DiceButton(juce::Colour(0xff7fd6d0));
    for (auto* d : { diceA, diceB }) { owned.add(d); addAndMakeVisible(d); }
    diceA->onClick = [this] { proc.randomiseSamples(0); };
    diceB->onClick = [this] { proc.randomiseSamples(1); };
    diceA->onContext = [this] { rndMenu(diceA); };
    diceB->onContext = [this] { rndMenu(diceB); };
    for (auto* b : { &soundsBtn, &addBtn, &rndBothBtn, &browseBtn, &saveBtn, &mutateBtn })
    {
        b->setColour(juce::TextButton::buttonColourId, juce::Colour(0x1affffff));
        b->setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff6f4ef));
        addAndMakeVisible(b);
    }
    rndBothBtn.setColour(juce::TextButton::buttonColourId, ui::accent);
    rndBothBtn.onClick = [this] { proc.randomiseSamples(2); };
    addBtn.setTooltip("Add your own one-shots (wav, aif, flac). They are copied into the sounds folder and appear in the library under User. Drag and drop onto the plugin works too.");
    addBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser>("Choose one-shots to add to the library", juce::File::getSpecialLocation(juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
                             [this](const juce::FileChooser& fc) { addSounds(fc.getResults()); });
    };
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
    mutateBtn.onClick = [this] { mutateMenu(); };
    a440Btn = new ui::PanelButton("A-440", true);
    a440Btn->lit = [this] { return proc.a440.load(); };
    a440Btn->onClick = [this] { proc.a440 = ! proc.a440.load(); a440Btn->repaint(); };
    owned.add(a440Btn); addAndMakeVisible(a440Btn);

    // ---- pedals: three slots, each can hold any of the catalogue pedals
    for (int i = 0; i < 3; ++i)
    {
        auto& pu = pedals[i];
        const juce::String pre = "p" + juce::String(i + 1) + "_";
        for (int k = 0; k < 6; ++k) pu.knobs[k] = knob(pre + "k" + juce::String(k + 1), "");
        for (int k = 0; k < 2; ++k)
        {
            pu.strips[k] = strip(pre + "c" + juce::String(k + 1), { "-", "-" }, juce::Colour(0x66000000), juce::Colour(0xfff0eee8));
            pu.strips[k]->selFill = juce::Colour(0x4dffffff); pu.strips[k]->selText = ui::ink;
        }
        pu.tog = toggle(pre + "t", "");
        pu.foot = new ui::FootSwitch(proc.apvts, pre + "on", juce::Colour(0xffff2a1a));
        owned.add(pu.foot); addAndMakeVisible(pu.foot);
        pu.foot2 = new ui::FootSwitch(proc.apvts, pre + "fz", juce::Colour(0xffffb020));
        owned.add(pu.foot2); addChildComponent(pu.foot2);
        pu.in = strip(pre + "in", { "MIX", "A", "B", "X" }, juce::Colour(0x44000000), juce::Colour(0xfff6f4ef));
        pu.dip = new ui::DipBank(proc.apvts, pre, juce::Colour(0xfff6f4ef));
        owned.add(pu.dip); addAndMakeVisible(pu.dip);
        pu.dice = new ui::DiceButton(juce::Colour(0xfff6f4ef));
        pu.dice->onClick = [this, i] { randomisePedal(i, false); };
        pu.dice->onContext = [this, i] { pedalDiceMenu(i); };
        owned.add(pu.dice); addAndMakeVisible(pu.dice);
        pu.nameHit = nullptr;
    }
    // ---- FX section: five slots
    for (int i = 0; i < 5; ++i)
    {
        auto& f = fx[i];
        const juce::String pre = "x" + juce::String(i + 1) + "_";
        for (int k = 0; k < 6; ++k) f.knobs[k] = knob(pre + "k" + juce::String(k + 1), "");
        for (int k = 0; k < 2; ++k)
        {
            f.strips[k] = strip(pre + "c" + juce::String(k + 1), { "-", "-" }, juce::Colour(0x66000000), juce::Colour(0xfff0eee8));
            f.strips[k]->selFill = juce::Colour(0x4dffffff); f.strips[k]->selText = ui::ink;
        }
        f.tog = toggle(pre + "t", ""); f.fz = toggle(pre + "fz", "");
        f.on = new ui::PowerLed(proc.apvts, pre + "on"); owned.add(f.on); addAndMakeVisible(f.on);
        f.nameHit = new ui::HitArea(); f.nameHit->onClick = [this, i] { fxTypeMenu(i); };
        f.nameHit->onDrop = [this, i](juce::Point<int> pt)      // drag a slot's name onto another slot: the two swap places
        {
            for (int o = 0; o < 5; ++o)
                if (o != i && juce::Rectangle<float>(fx[o].x * s, fx[o].y * s, fx[o].w * s, fx[o].h * s).contains(pt.toFloat())) { swapFx(i, o); return; }
        };
        owned.add(f.nameHit); addAndMakeVisible(f.nameHit);
    }
    rndFxBtn = new ui::PanelButton("Random FX", false);
    rndFxBtn->onClick = [this] { randomAllFx(); };
    owned.add(rndFxBtn); addAndMakeVisible(rndFxBtn);
    bounceLen = strip("bn_len", { "1s", "2s", "4s", "8s" }, juce::Colour(0x22000000), ui::ink);
    bounceA = new ui::PanelButton("Bounce > A", false); bounceA->onClick = [this] { proc.bounceTo(0, 1.f * (float) (1 << juce::roundToInt(proc.apvts.getRawParameterValue("bn_len")->load()))); };
    bounceB = new ui::PanelButton("Bounce > B", false); bounceB->onClick = [this] { proc.bounceTo(1, 1.f * (float) (1 << juce::roundToInt(proc.apvts.getRawParameterValue("bn_len")->load()))); };
    owned.add(bounceA); addAndMakeVisible(bounceA); owned.add(bounceB); addAndMakeVisible(bounceB);

    // ---- arpeggiator
    toggle("arp_on", "ARP ON"); toggle("arp_hold", "HOLD");
    strip("arp_mode", { "Up", "Down", "U/D", "Rnd", "Ord", "Chord" }, juce::Colour(0x22000000), ui::ink);
    strip("arp_rate", { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, juce::Colour(0x22000000), ui::ink);
    strip("arp_oct", { "1", "2", "3", "4" }, juce::Colour(0x22000000), ui::ink);
    knob("arp_gate", "GATE"); knob("arp_swing", "SWING");
    arpSteps = new ui::ArpSteps(proc.apvts);
    owned.add(arpSteps); addAndMakeVisible(arpSteps);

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
    keys.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour(0xffefe6d8));
    keys.setColour(juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour(0xff161616));
    keys.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour(0x55000000));
    keys.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour(0x88f2ac80));
    keys.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour(0x33f2ac80));
    keys.setMidiChannel(1);
    addAndMakeVisible(keys);
    addAndMakeVisible(skel);

    for (auto* c : owned)
        if (dynamic_cast<ui::ChoiceStrip*>(c) == nullptr && dynamic_cast<ui::DiceButton*>(c) == nullptr
            && dynamic_cast<ui::FootSwitch*>(c) == nullptr && dynamic_cast<ui::PresetDisplay*>(c) == nullptr) c->setLookAndFeel(&lnf);
    for (int i = 0; i < 3; ++i)
    {
        for (auto* k : pedals[i].knobs) k->setLookAndFeel(&pedalLnf[i]);
        pedals[i].tog->setLookAndFeel(&pedalLnf[i]);
        applyPedalType(i, false);
    }
    for (int i = 0; i < 5; ++i)
    {
        for (auto* k : fx[i].knobs) k->setLookAndFeel(&fxLnf[i]);
        fx[i].tog->setLookAndFeel(&fxLnf[i]); fx[i].fz->setLookAndFeel(&fxLnf[i]);
        applyFxType(i, false);
    }

    browser = new ui::LibraryBrowser(proc);
    owned.add(browser); addChildComponent(browser);
    browser->onClose = [this] { showBrowser(false); };

    constrainer.setFixedAspectRatio((double) (W / H));
    constrainer.setSizeLimits(740, 500, 1850, 1250);
    setConstrainer(&constrainer);
    setResizable(true, true);
    setSize(1110, 750);
    startTimerHz(20);
    timerCallback();
}

HybridEditor::~HybridEditor()
{
    stopTimer();
    pitch.setLookAndFeel(nullptr); mod.setLookAndFeel(nullptr); setLookAndFeel(nullptr);
    for (auto* c : owned) c->setLookAndFeel(nullptr);
}

void HybridEditor::addSounds(const juce::Array<juce::File>& f)
{
    if (f.isEmpty()) return;
    const int n = proc.importSounds(f);
    addedMsg = n > 0 ? "ADDED " + juce::String(n) + (n == 1 ? " SOUND" : " SOUNDS") : "NOTHING ADDED";
    addedNote = 100;       // shown for ~5 s in the status line
    repaint();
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
    w->setLookAndFeel(&ui::sharedLnf());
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

static void setNorm(juce::AudioProcessorValueTreeState& a, const juce::String& id, float v01)
{
    if (auto* p = a.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(juce::jlimit(0.f, 1.f, v01)); p->endChangeGesture(); }
}
static void setChoice(juce::AudioProcessorValueTreeState& a, const juce::String& id, int idx)
{
    if (auto* p = a.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float) idx)); p->endChangeGesture(); }
}
static int fxType(HybridProcessor& proc, int slot)
{
    const int t = juce::jlimit(0, hps::kNumPedals - 1, juce::roundToInt(proc.apvts.getRawParameterValue("x" + juce::String(slot + 1) + "_type")->load()));
    return hps::isFxType(t) ? t : 7;
}
static int slotType(HybridProcessor& proc, int slot)
{
    (void) proc; return hps::kFixedPedal[juce::jlimit(0, 2, slot)];
}

void HybridEditor::applyPedalType(int slot, bool resetValues)
{
    auto& pu = pedals[slot];
    const int t = slotType(proc, slot);
    const auto& d = hps::kPedals[t];
    const juce::String pre = "p" + juce::String(slot + 1) + "_";
    pu.shownType = t;
    if (resetValues)
    {
        for (int k = 0; k < 6; ++k) setNorm(proc.apvts, pre + "k" + juce::String(k + 1), d.k[k]);
        setChoice(proc.apvts, pre + "c1", d.c1); setChoice(proc.apvts, pre + "c2", d.c2);
        setNorm(proc.apvts, pre + "t", 0.f); setNorm(proc.apvts, pre + "fz", 0.f);
        for (int k = 1; k <= 8; ++k) setNorm(proc.apvts, pre + "d" + juce::String(k), 0.f);
    }
    pu.foot2->setVisible(d.fz != nullptr);
    for (int k = 0; k < 6; ++k)
    {
        pu.knobs[k]->setLabel(k < d.nKnobs ? d.knob[k] : "");
        pu.knobs[k]->textCol = juce::Colour(d.print);
        pu.knobs[k]->setVisible(k < d.nKnobs);
    }
    pu.strips[0]->setOptions(d.s1 ? juce::StringArray::fromTokens(d.s1, "|", "") : juce::StringArray());
    pu.strips[1]->setOptions(d.s2 ? juce::StringArray::fromTokens(d.s2, "|", "") : juce::StringArray());
    pu.tog->setButtonText(d.tog ? d.tog : "");
    pu.tog->setVisible(d.tog != nullptr);
    pu.tog->setColour(juce::ToggleButton::textColourId, juce::Colour(d.print));
    pu.dip->setInk(juce::Colour(d.print));
    pedalLnf[slot].tick = juce::Colour(d.tick);
    layoutPedal(slot);
    for (auto* k : pu.knobs) k->repaint();
    pu.tog->repaint();
    repaint();
}

void HybridEditor::layoutPedal(int slot)
{
    auto& pu = pedals[slot];
    if (pu.shownType < 0 || pu.w <= 0.f) return;
    const auto& d = hps::kPedals[pu.shownType];
    const float ex = pu.x, ey = pu.y, pw = pu.w;
    place(pu.dice, ex + pw - 33.f, ey + 8.f, 25.f, 25.f);
    const int cols = d.nKnobs > 4 ? 3 : 2;
    const float cw = (pw - 16.f) / (float) cols, kh = 50.f, ky = ey + 56.f;
    for (int k = 0; k < 6; ++k)
        if (k < d.nKnobs) place(pu.knobs[k], ex + 8.f + (float) (k % cols) * cw, ky + (float) (k / cols) * kh, cw, kh);
    float sy = ky + 2.f * kh + 2.f;
    for (int k = 0; k < 2; ++k)
        if (pu.strips[k]->isVisible()) { place(pu.strips[k], ex + 10.f, sy, pw - 20.f, 14.f); sy += 16.f; }
    place(pu.dip, ex + 14.f, ey + 41.f, pw - 28.f, 14.f);
    place(pu.in, ex + pw - 74.f, ey + 28.f, 64.f, 11.f);
    if (d.fz)
    {
        place(pu.foot, ex + 10.f, ey + pu.h - 32.f, 26.f, 28.f);
        place(pu.foot2, ex + pw * 0.5f + 4.f, ey + pu.h - 32.f, 26.f, 28.f);
    }
    else place(pu.foot, ex + pw * 0.5f - 15.f, ey + pu.h - 32.f, 30.f, 28.f);
    place(pu.tog, ex + 8.f, ey + pu.h - 30.f, 54.f, 22.f);
}

void HybridEditor::pedalDiceMenu(int slot)
{
    juce::PopupMenu m;
    m.addItem(1, "Randomise settings");
    m.addItem(2, "Reset to defaults");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(pedals[slot].dice),
        [this, slot](int r)
        {
            if (r == 1) randomisePedal(slot, false);
            else if (r == 2) applyPedalType(slot, true);
        });
}

// tame random settings: mixes, feedback and shimmer stay low
static void randomiseKnobs(juce::AudioProcessorValueTreeState& a, const juce::String& pre, const hps::PedalDef& d)
{
    juce::Random rnd;
    for (int k = 0; k < d.nKnobs; ++k)
    {
        const juce::String n(d.knob[k]);
        float v = rnd.nextFloat();
        if (n == "MIX" || n == "DEPTH" || n == "MOTION") v = 0.12f + 0.3f * v;
        else if (n == "REPEAT" || n == "FDBK" || n == "DECAY") v = juce::jmin(v, 0.6f);
        else if (n == "RES") v = juce::jmin(v, 0.6f);
        else if (n == "SHIMMER") v = v * 0.4f;
        else if (n == "LEVEL") v = 0.4f + 0.3f * v;
        else if (n == "BITS") v = 0.4f + 0.6f * v;
        else if (n == "SYNC") v = 0.f;
        setNorm(a, pre + "k" + juce::String(k + 1), v);
    }
    for (int k = 0; k < 2; ++k)
    {
        const char* o = k == 0 ? d.s1 : d.s2;
        if (o) setChoice(a, pre + "c" + juce::String(k + 1), rnd.nextInt(juce::StringArray::fromTokens(o, "|", "").size()));
    }
    if (d.tog) setNorm(a, pre + "t", rnd.nextFloat() < 0.3f ? 1.f : 0.f);
}

void HybridEditor::randomisePedal(int slot, bool)
{
    randomiseKnobs(proc.apvts, "p" + juce::String(slot + 1) + "_", hps::kPedals[slotType(proc, slot)]);
}

void HybridEditor::randomiseFx(int slot, bool newType)
{
    juce::Random rnd;
    const juce::String pre = "x" + juce::String(slot + 1) + "_";
    if (newType)
    {
        std::vector<int> pool;
        for (int t = 0; t < hps::kNumPedals; ++t)
        {
            bool used = false;
            for (int o = 0; o < 5; ++o) if (o != slot && fxType(proc, o) == t) used = true;
            if (hps::isFxType(t) && ! used) pool.push_back(t);
        }
        if (! pool.empty()) { setChoice(proc.apvts, pre + "type", pool[(size_t) rnd.nextInt((int) pool.size())]); applyFxType(slot, true); }
    }
    randomiseKnobs(proc.apvts, pre, hps::kPedals[fxType(proc, slot)]);
}

// a clean random chain: two effects at most, the rest off
void HybridEditor::randomAllFx()
{
    juce::Random rnd;
    int on = 0;
    for (int i = 0; i < 5; ++i)
    {
        const bool keep = on < 2 && rnd.nextFloat() < 0.5f;
        randomiseFx(i, true);
        setNorm(proc.apvts, "x" + juce::String(i + 1) + "_on", keep ? 1.f : 0.f);
        if (keep) ++on;
    }
}

void HybridEditor::applyFxType(int slot, bool resetValues)
{
    auto& f = fx[slot];
    const int t = fxType(proc, slot);
    const auto& d = hps::kPedals[t];
    const juce::String pre = "x" + juce::String(slot + 1) + "_";
    f.shownType = t;
    if (resetValues)
    {
        for (int k = 0; k < 6; ++k) setNorm(proc.apvts, pre + "k" + juce::String(k + 1), d.k[k]);
        setChoice(proc.apvts, pre + "c1", d.c1); setChoice(proc.apvts, pre + "c2", d.c2);
        setNorm(proc.apvts, pre + "t", 0.f); setNorm(proc.apvts, pre + "fz", 0.f);
    }
    for (int k = 0; k < 6; ++k)
    {
        f.knobs[k]->setLabel(k < d.nKnobs ? d.knob[k] : "");
        f.knobs[k]->textCol = juce::Colour(d.print);
        f.knobs[k]->setVisible(k < d.nKnobs);
    }
    f.strips[0]->setOptions(d.s1 ? juce::StringArray::fromTokens(d.s1, "|", "") : juce::StringArray());
    f.strips[1]->setOptions(d.s2 ? juce::StringArray::fromTokens(d.s2, "|", "") : juce::StringArray());
    f.strips[0]->setVisible(d.s1 != nullptr); f.strips[1]->setVisible(d.s2 != nullptr);
    f.tog->setButtonText(d.tog ? d.tog : ""); f.tog->setVisible(d.tog != nullptr);
    f.tog->setColour(juce::ToggleButton::textColourId, juce::Colour(d.print));
    f.fz->setButtonText(d.fz ? d.fz : ""); f.fz->setVisible(d.fz != nullptr && d.tog == nullptr);
    f.fz->setColour(juce::ToggleButton::textColourId, juce::Colour(d.print));
    fxLnf[slot].tick = juce::Colour(d.tick);
    layoutFx(slot);
    for (auto* k : f.knobs) k->repaint();
    repaint();
}

void HybridEditor::layoutFx(int slot)
{
    auto& f = fx[slot];
    if (f.shownType < 0 || f.w <= 0.f) return;
    const auto& d = hps::kPedals[f.shownType];
    place(f.on, f.x + 8.f, f.y + 6.f, 16.f, 16.f);
    place(f.nameHit, f.x + 28.f, f.y + 3.f, f.w - 100.f, 22.f);
    place(f.tog, f.x + f.w - 68.f, f.y + 4.f, 62.f, 20.f);
    place(f.fz, f.x + f.w - 68.f, f.y + 4.f, 62.f, 20.f);
    const float cw = (f.w - 12.f) / (float) d.nKnobs;
    for (int k = 0; k < d.nKnobs; ++k) place(f.knobs[k], f.x + 6.f + (float) k * cw, f.y + 28.f, cw, 50.f);
    const bool two = d.s1 != nullptr && d.s2 != nullptr;
    if (d.s1 || d.s2)
    {
        const float sw = two ? (f.w - 22.f) / 2.f : f.w - 16.f;
        float sx = f.x + 8.f;
        for (int k = 0; k < 2; ++k)
            if (f.strips[k]->isVisible()) { place(f.strips[k], sx, f.y + f.h - 20.f, sw, 14.f); sx += sw + 6.f; }
    }
}

void HybridEditor::swapFx(int a, int b)
{
    static const char* ids[] = { "type", "on", "k1", "k2", "k3", "k4", "k5", "k6", "c1", "c2", "t", "fz" };
    for (auto* id : ids)
    {
        auto* pa = proc.apvts.getParameter("x" + juce::String(a + 1) + "_" + id);
        auto* pb = proc.apvts.getParameter("x" + juce::String(b + 1) + "_" + id);
        if (pa == nullptr || pb == nullptr) continue;
        const float va = pa->getValue(), vb = pb->getValue();
        pa->beginChangeGesture(); pa->setValueNotifyingHost(vb); pa->endChangeGesture();
        pb->beginChangeGesture(); pb->setValueNotifyingHost(va); pb->endChangeGesture();
    }
    applyFxType(a, false); applyFxType(b, false);
}

void HybridEditor::fxTypeMenu(int slot)
{
    juce::PopupMenu m;
    const int cur = fxType(proc, slot);
    for (const char* grp : { "TIME", "DIRT", "MOD", "SPACE" })
    {
        m.addSectionHeader(grp);
        for (int t = 0; t < hps::kNumPedals; ++t)
            if (hps::isFxType(t) && juce::String(hps::kPedals[t].group) == grp)
                m.addItem(t + 1, juce::String(hps::kPedals[t].name) + "  -  " + hps::kPedals[t].tag, true, t == cur);
    }
    m.addSeparator();
    m.addItem(1000, "Reset slot to defaults");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(fx[slot].nameHit),
        [this, slot](int r)
        {
            if (r <= 0) return;
            if (r == 1000) { applyFxType(slot, true); return; }
            setChoice(proc.apvts, "x" + juce::String(slot + 1) + "_type", r - 1);
            applyFxType(slot, true);
        });
}

void HybridEditor::refreshLearnMarks()
{
    const auto lid = proc.learningId();
    for (auto& kv : comp)
        if (auto* k = dynamic_cast<ui::Knob*>(kv.second)) k->setLearn(kv.first == lid && lid.isNotEmpty(), proc.ccFor(kv.first));
}
void HybridEditor::mutateMenu()
{
    juce::PopupMenu m;
    m.addItem(1, "Mutate - subtle"); m.addItem(2, "Mutate - medium"); m.addItem(3, "Mutate - wild");
    m.addSeparator(); m.addItem(4, "Back to preset"); m.addItem(5, "Save 8 variants as user presets");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&mutateBtn), [this](int r)
    {
        if (r == 1) proc.mutate(0.06f); else if (r == 2) proc.mutate(0.14f); else if (r == 3) proc.mutate(0.3f);
        else if (r == 4) { const int i = proc.currentIndex(); if (i >= 0) proc.loadPreset(i); }
        else if (r == 5) { proc.makeVariants(8, 0.16f); if (browser != nullptr && browser->isVisible()) browser->refresh(); }
    });
}
void HybridEditor::timerCallback()
{
    bool dirty = false;
    if (proc.learnVersion.load() != seenLearn || ! proc.learningId().isEmpty()) { seenLearn = proc.learnVersion.load(); refreshLearnMarks(); }
    if (proc.bankVersion.load() != seenBank) { seenBank = proc.bankVersion.load(); dirty = true; }
    if (proc.presetVersion.load() != seenPreset)
    {
        seenPreset = proc.presetVersion.load(); dirty = true;
        if (browser != nullptr && browser->isVisible()) browser->rebuild();
    }
    if (++scanTick >= 60) { scanTick = 0; proc.checkSoundsFolder(); }
    if (addedNote > 0 && --addedNote == 0) repaint();
    for (int i = 0; i < 3; ++i) if (slotType(proc, i) != pedals[i].shownType) applyPedalType(i, false);
    for (int i = 0; i < 5; ++i) if (fxType(proc, i) != fx[i].shownType) applyFxType(i, false);
    if (arpSteps != nullptr) arpSteps->setPlayhead(proc.arp.currentStep());
    for (int i = 0; i < 3; ++i) if (pedals[i].foot != nullptr && pedals[i].foot->getToggleState()) pedals[i].foot->repaint();
    for (int i = 0; i < 5; ++i) if (fx[i].on != nullptr && fx[i].on->getToggleState()) fx[i].on->repaint();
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

    const float X0 = CHEEK, IW = W - 2 * CHEEK, CELL = 58.f, PAD = 8.f;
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

    const float yA = 50.f, yB = 244.f, yC = 422.f, ROWC = 244.f, yD = 676.f, g = 10.f;

    // ---- header: brand | preset display | browse | save
    {
        const float dw = 560.f, dx = (W - dw) / 2.f;
        place(display, dx, 6.f, dw, 34.f);
        place(&skel, 1214.f, 1.f, 210.f, 42.f);
        place(&browseBtn, dx + dw + 10.f, 9.f, 92.f, 28.f);
        place(&saveBtn, dx + dw + 108.f, 9.f, 70.f, 28.f);
        place(&mutateBtn, dx - 82.f, 9.f, 72.f, 28.f);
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
        place("s_start", kx, yA + 24.f, CELL, KH); place("s_tune", kx + CELL, yA + 24.f, CELL, KH); place("s_var", kx + 2.f * CELL, yA + 24.f, CELL, KH);
        place("s_kbd", kx, yA + 104.f, CELL, TH - 4.f); place("s_rev", kx + CELL, yA + 104.f, CELL, TH - 4.f); place("s_loop", kx + 2 * CELL, yA + 104.f, CELL, TH - 4.f);
        place(&rndBothBtn, kx + 2.f, yA + 130.f, 3 * CELL - 4.f, 22.f);
        place(&addBtn, kx + 2.f, yA + 155.f, 3 * CELL - 4.f - 62.f, 20.f);
        place(&soundsBtn, kx + 3 * CELL - 62.f, yA + 155.f, 60.f, 20.f);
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
        if (lfoScope == nullptr) { lfoScope = new ui::LfoScope(proc.apvts); addAndMakeVisible(lfoScope); }
        place(lfoScope, x + PAD + 3.f * CELL + 4.f, yy + 2.f, 2.f * CELL - 8.f, TH - 4.f);
        yy += TH + 12.f;
        const char* ds[5] = { "w_f1", "w_f2", "w_p1", "w_p2", "w_filt" };
        for (int i = 0; i < 5; ++i) place(ds[i], x + PAD + (float) i * CELL, yy + 2.f, CELL, TH - 4.f);
        yy += TH;
        sections.push_back({ "LFO / WHEEL-MOD", x, yB, modW, (yy - yB) + 8.f });
    }

    // ---- row C: MASTER | MORPH XY | PEDALS | ARP
    const float g2 = 10.f, mastW = secW(3), xyW = 214.f;
    x = X0 + g2;
    {
        const char* r1[3] = { "m_vol", "m_tune", "m_glide" };
        for (int i = 0; i < 3; ++i) place(r1[i], x + PAD + (float) i * CELL, yC + 22.f, CELL, KH);
        place("m_drift", x + PAD, yC + 22.f + KH, CELL, KH); place("m_drive", x + PAD + CELL, yC + 22.f + KH, CELL, KH); place("m_velo", x + PAD + 2.f * CELL, yC + 22.f + KH, CELL, KH);
        place(a440Btn, x + PAD, yC + 22.f + 2.f * KH + 14.f, 3.f * CELL, 30.f);
        sections.push_back({ "MASTER", x, yC, mastW, ROWC });
        x += mastW + g2;
    }
    place(xy, x + 10.f, yC + 26.f, xyW - 20.f, ROWC - 26.f - 12.f);
    sections.push_back({ "Morph  A / B  x  FX", x, yC, xyW, ROWC });
    x += xyW + g2;
    {
        const float gp = 12.f, pw = 170.f, tot = 3.f * pw + 2.f * gp;
        const float pedW = tot + 2.f * 14.f, arpW0 = X0 + IW - g2 - x - pedW - g2;
        const float x0 = x + (pedW - tot) * 0.5f;
        for (int i = 0; i < 3; ++i)
        {
            auto& pu = pedals[i];
            pu.x = x0 + (float) i * (pw + gp); pu.y = yC + 24.f; pu.w = pw; pu.h = ROWC - 30.f;
            layoutPedal(i);
        }
        place(bounceA, x + 10.f, yC + 3.f, 70.f, 16.f); place(bounceB, x + 84.f, yC + 3.f, 70.f, 16.f); place(bounceLen, x + 158.f, yC + 4.f, 52.f, 14.f);
        sections.push_back({ "PEDALS", x, yC, pedW, ROWC });
        x += pedW + g2;

        // arpeggiator in the space that is left
        arpX = x; arpW = arpW0;
        place("arp_on", x + 10.f, yC + 26.f, 92.f, 20.f); place("arp_hold", x + 112.f, yC + 26.f, 80.f, 20.f);
        place("arp_mode", x + 50.f, yC + 54.f, arpW - 60.f, 20.f);
        place("arp_rate", x + 50.f, yC + 80.f, arpW - 60.f, 20.f);
        place("arp_oct", x + 50.f, yC + 106.f, 104.f, 20.f);
        place("arp_gate", x + arpW - 2.f * CELL - 12.f, yC + 100.f, CELL, KH); place("arp_swing", x + arpW - CELL - 10.f, yC + 100.f, CELL, KH);
        place(arpSteps, x + 10.f, yC + ROWC - 46.f, arpW - 20.f, 30.f);
        sections.push_back({ "ARPEGGIATOR", x, yC, arpW, ROWC });
    }

    // ---- row D: FX section (five slots)
    {
        const float fxX = X0 + g2, fxW = IW - 2.f * g2, gs = 8.f, sw = (fxW - 12.f - 4.f * gs) / 5.f, sh = 100.f;
        for (int i = 0; i < 5; ++i)
        {
            auto& f = fx[i];
            f.x = fxX + 6.f + (float) i * (sw + gs); f.y = yD + 24.f; f.w = sw; f.h = sh;
            layoutFx(i);
        }
        place(rndFxBtn, fxX + fxW - 84.f, yD + 3.f, 76.f, 16.f);
        sections.push_back({ "FX", fxX, yD, fxW, 24.f + sh + 8.f });
    }

    // ---- lower: wheels + keys
    place(&pitch, CHEEK + 10.f, PANEL_H + 40.f, 20.f, 118.f);
    place(&mod, CHEEK + 36.f, PANEL_H + 40.f, 20.f, 118.f);
    keys.setBounds(juce::Rectangle<float>((CHEEK + 66.f) * s, (PANEL_H + 20.f) * s, (IW - 66.f) * s, (H - PANEL_H - 20.f) * s).toNearestInt());
    keys.setKeyWidth(keys.getWidth() / 36.f);
    if (browser != nullptr) place(browser, X0 + 6.f, HDR + 4.f, IW - 12.f, PANEL_H - HDR - 10.f);
    repaint();
}

// little silk-screen doodle per pedal type (id = PedalDef::doodle)
[[maybe_unused]] static void silkDoodle(juce::Graphics& g, juce::Rectangle<float> r, int id, juce::Colour c, float sc)
{
    g.setColour(c.withAlpha(0.85f));
    juce::Path p;
    const float x0 = r.getX(), w = r.getWidth(), cy = r.getCentreY(), h = r.getHeight();
    auto curve = [&](auto fn, int n = 48)
    {
        p.clear();
        for (int i = 0; i <= n; ++i) { const float t = (float) i / (float) n; const float px = x0 + t * w, py = fn(t); if (i == 0) p.startNewSubPath(px, py); else p.lineTo(px, py); }
        g.strokePath(p, juce::PathStrokeType(1.4f * sc));
    };
    const float tp = juce::MathConstants<float>::twoPi;
    switch (id)
    {
        case 0: curve([&](float t) { return cy + std::sin(t * tp * 2.f) * h * 0.38f * (1.f - 0.5f * t); }); break;               // tape delay: decaying sine
        case 1: { juce::Random rn(7); for (int i = 0; i < 18; ++i) g.fillEllipse(x0 + rn.nextFloat() * w, r.getY() + rn.nextFloat() * h, (1.2f + rn.nextFloat() * 2.f) * sc, (1.2f + rn.nextFloat() * 2.f) * sc); break; }
        case 2: for (int i = 0; i < 5; ++i) { const float bh = h * (0.25f + 0.15f * (float) i); g.fillRect(x0 + (float) i * w / 5.f, r.getBottom() - bh, w / 7.f, bh); } break;
        case 3: for (int k = 0; k < 2; ++k) { const float rr = h * 0.42f, cx = x0 + w * (0.3f + 0.4f * (float) k); g.drawEllipse(cx - rr, cy - rr, 2 * rr, 2 * rr, 1.3f * sc); g.fillEllipse(cx - 2.f * sc, cy - 2.f * sc, 4.f * sc, 4.f * sc); }
                g.drawLine(x0 + w * 0.3f, cy + h * 0.42f, x0 + w * 0.7f, cy + h * 0.42f, 1.f * sc); break;                      // cassette reels
        case 4: curve([&](float t) { return cy + std::sin(t * tp * 2.f) * h * 0.3f; });
                curve([&](float t) { return cy + std::sin(t * tp * 2.f + 1.2f) * h * 0.3f; }); break;                            // chorus: two offset sines
        case 5: for (int i = 1; i <= 3; ++i) { const float k = (float) i / 3.f; curve([&](float t) { return cy + h * 0.42f * k * std::sin(t * tp * 1.5f + (float) i); }, 36); } break;
        case 6: curve([&](float t) { return cy + std::sin(t * tp * 6.f) * h * 0.4f * (0.5f + 0.5f * std::sin(t * tp * 1.f)); }, 96); break; // trem
        case 7: curve([&](float t) { return cy - juce::jlimit(-0.3f, 0.3f, std::sin(t * tp * 2.f) * 0.8f) * h * 1.2f; }); break;       // clipped sine
        case 8: p.clear(); { float px = x0, lvl = 0.f; p.startNewSubPath(px, cy); for (int i = 0; i < 8; ++i) { lvl = (i % 2 ? 0.4f : -0.4f) * (1.f - 0.07f * (float) i); p.lineTo(px, cy + lvl * h); px += w / 8.f; p.lineTo(px, cy + lvl * h); } g.strokePath(p, juce::PathStrokeType(1.4f * sc)); } break; // crush: steps
        case 9: for (int i = 0; i < 7; ++i) { const float xx = x0 + (float) i * w / 7.f, hh = h * 0.9f * std::pow(0.72f, (float) i); g.fillRect(xx, cy - hh * 0.5f, 1.8f * sc, hh); } break; // reverb decay
        case 10: curve([&](float t) { return r.getBottom() - h * (t < 0.5f ? t * 2.f : (1.f - t) * 2.f) ; }, 2); // reverse: saw ramp backwards
                 p.clear(); p.startNewSubPath(x0, cy + h * 0.4f); p.lineTo(x0 + w * 0.45f, cy - h * 0.4f); p.lineTo(x0 + w * 0.45f, cy + h * 0.4f); p.lineTo(x0 + w * 0.9f, cy - h * 0.4f); g.strokePath(p, juce::PathStrokeType(1.4f * sc)); break;
        case 11: curve([&](float t) { return cy - h * 0.4f * (t < 0.55f ? 1.f : std::exp(-(t - 0.55f) * 9.f)) + (t < 0.55f ? 0.f : h * 0.0f) + (t > 0.45f && t < 0.6f ? -h * 0.1f * std::sin((t - 0.45f) / 0.15f * 3.14f) : 0.f); }); break; // low-pass with bump
        case 12: g.drawLine(x0, cy - h * 0.4f, x0 + w * 0.4f, cy - h * 0.4f, 1.4f * sc); g.drawLine(x0 + w * 0.4f, cy - h * 0.4f, x0 + w, cy - h * 0.05f, 1.4f * sc);
                 g.drawLine(x0, cy + h * 0.4f, x0 + w, cy + h * 0.4f, 0.8f * sc); break;                                         // compressor knee
        default: { const float rr = h * 0.46f, cx = r.getCentreX(); g.drawEllipse(cx - rr, cy - rr, 2 * rr, 2 * rr, 1.3f * sc); g.drawEllipse(cx - rr * 0.55f, cy - rr * 0.55f, rr * 1.1f, rr * 1.1f, 0.9f * sc); g.fillEllipse(cx - 1.5f * sc, cy - 1.5f * sc, 3.f * sc, 3.f * sc); } // vinyl
    }
}


void HybridEditor::paint(juce::Graphics& g)
{
    // dusk-desert backdrop: dark cheeks, warm sky gradient on the panel
    g.fillAll(juce::Colour(0xff120d0a));
    for (int side = 0; side < 2; ++side)
    {
        auto r = juce::Rectangle<float>(side == 0 ? 0.f : (W - CHEEK) * s, 0.f, CHEEK * s, H * s);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1b130f), r.getX(), 0.f, juce::Colour(0xff0b0807), r.getRight(), 0.f, false));
        g.fillRect(r);
    }
    auto panel = juce::Rectangle<float>(CHEEK * s, 0.f, (W - 2 * CHEEK) * s, PANEL_H * s);
    {
        juce::ColourGradient sky(juce::Colour(0xff201a17), 0.f, 0.f, juce::Colour(0xff161110), 0.f, PANEL_H * s, false);
        g.setGradientFill(sky); g.fillRect(panel);
    }
    auto lower = juce::Rectangle<float>(CHEEK * s, PANEL_H * s, (W - 2 * CHEEK) * s, (H - PANEL_H) * s);
    g.setColour(juce::Colour(0xff17100c));
    g.fillRect(lower);
    g.setColour(ui::sand.withAlpha(0.18f));
    g.fillRect(lower.withHeight(1.5f * s));

    // background: patchwork of tattoo-flash motifs (car, cowboy on horse, cacti ...), very faint, under every control
    art::drawBackdrop(g, s, W, H, ui::ink.withAlpha(0.55f));

    // header: brand + rule
    g.setColour(ui::ink);
    g.setFont(ui::D(27.f * s));
    g.drawText("Rodeo", juce::Rectangle<float>((CHEEK + 14.f) * s, 3.f * s, 260.f * s, 24.f * s), juce::Justification::centredLeft, false);
    g.setFont(ui::F(9.f * s, true));
    g.setColour(ui::ink.withAlpha(0.7f));
    g.drawText("by Newgen Circuits", juce::Rectangle<float>((CHEEK + 14.f) * s, 26.f * s, 260.f * s, 14.f * s), juce::Justification::centredLeft, false);
    g.setColour(ui::sand.withAlpha(0.30f));
    g.drawHorizontalLine((int) ((HDR + 2.f) * s), (CHEEK + 10.f) * s, (W - CHEEK - 10.f) * s);

    g.setColour(ui::ink);
    g.setFont(ui::F(9.f * s, true));
    ui::dt(g, "PITCH", juce::Rectangle<float>((CHEEK + 2.f) * s, (PANEL_H + 164.f) * s, 36.f * s, 12.f * s), juce::Justification::centred, false);
    ui::dt(g, "MOD", juce::Rectangle<float>((CHEEK + 28.f) * s, (PANEL_H + 164.f) * s, 36.f * s, 12.f * s), juce::Justification::centred, false);

    // sections
    for (auto& sec : sections)
    {
        auto r = juce::Rectangle<float>(sec.x * s, sec.y * s, sec.w * s, sec.h * s);
        g.setColour(juce::Colours::black.withAlpha(0.14f)); g.fillRoundedRectangle(r, 6.f * s);
        g.setColour(ui::sand.withAlpha(0.20f)); g.drawRoundedRectangle(r, 6.f * s, 1.f * s);
        g.setColour(ui::ink);
        g.setFont(ui::D(11.5f * s));
        ui::dt(g, sec.title, r.withHeight(20.f * s), juce::Justification::centred, false);
        g.setColour(ui::sand.withAlpha(0.22f));
        g.drawHorizontalLine((int) (r.getY() + 20.f * s), r.getX() + 8 * s, r.getRight() - 8 * s);
    }

    // stomp boxes
    for (int i = 0; i < 3; ++i)
    {
        const auto& pu = pedals[i];
        if (pu.shownType < 0) continue;
        const auto& st = hps::kPedals[pu.shownType];
        const juce::Colour body(st.body), print(st.print);
        auto e = juce::Rectangle<float>(pu.x * s, pu.y * s, pu.w * s, pu.h * s);
        const float rad = 11.f * s;
        // jacks on the sides
        for (int side = 0; side < 2; ++side)
            for (float jy : { 58.f, 82.f })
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
        g.setFont(ui::F(17.f * s, true));
        ui::dt(g, st.name, juce::Rectangle<float>(e.getX() + 13.f * s, e.getY() + 8.f * s, (pu.w - 48.f) * s, 20.f * s), juce::Justification::centredLeft, false);
        g.setColour(print);
        g.setFont(ui::F(7.5f * s, true));
        ui::dt(g, st.tag, juce::Rectangle<float>(e.getX() + 14.f * s, e.getY() + 28.f * s, (pu.w - 28.f) * s, 10.f * s), juce::Justification::centredLeft, false);
        g.setFont(ui::F(7.5f * s, true)); g.setColour(print.withAlpha(0.8f));
        if (st.fz)
        {
            ui::dt(g, "BYPASS", juce::Rectangle<float>(e.getX() + 38.f * s, e.getBottom() - 22.f * s, 40.f * s, 10.f * s), juce::Justification::centredLeft, false);
            ui::dt(g, st.fz, juce::Rectangle<float>(e.getX() + (pu.w * 0.5f + 32.f) * s, e.getBottom() - 22.f * s, 44.f * s, 10.f * s), juce::Justification::centredLeft, false);
        }
        else
            ui::dt(g, "BYPASS", juce::Rectangle<float>(e.getX() + e.getWidth() * 0.5f + 18.f * s, e.getBottom() - 22.f * s, 50.f * s, 10.f * s), juce::Justification::centredLeft, false);
    }

    // arpeggiator captions
    if (arpW > 0.f)
    {
        g.setColour(ui::ink); g.setFont(ui::F(8.5f * s, true));
        const float ay = 422.f;
        ui::dt(g, "MODE", juce::Rectangle<float>((arpX + 8.f) * s, (ay + 54.f) * s, 40.f * s, 20.f * s), juce::Justification::centredLeft, false);
        ui::dt(g, "RATE", juce::Rectangle<float>((arpX + 8.f) * s, (ay + 80.f) * s, 40.f * s, 20.f * s), juce::Justification::centredLeft, false);
        ui::dt(g, "OCT", juce::Rectangle<float>((arpX + 8.f) * s, (ay + 106.f) * s, 40.f * s, 20.f * s), juce::Justification::centredLeft, false);
        ui::dt(g, "STEPS", juce::Rectangle<float>((arpX + 8.f) * s, (ay + 244.f - 60.f) * s, 60.f * s, 12.f * s), juce::Justification::centredLeft, false);
    }

    // FX slot cards
    for (int i = 0; i < 5; ++i)
    {
        const auto& f = fx[i];
        if (f.shownType < 0) continue;
        const auto& st = hps::kPedals[f.shownType];
        const juce::Colour body(st.body), print = ui::ink;
        auto e = juce::Rectangle<float>(f.x * s, f.y * s, f.w * s, f.h * s);
        const float rad = 8.f * s;
        g.setColour(juce::Colour(0xff1d1816)); g.fillRoundedRectangle(e, rad);
        g.setColour(ui::ink.withAlpha(0.10f)); g.drawRoundedRectangle(e.reduced(0.5f * s), rad, 1.f * s);
        g.setColour(body.brighter(0.5f)); g.fillRoundedRectangle(e.getX() + 12.f * s, e.getY() + 9.f * s, 4.f * s, 14.f * s, 2.f * s);   // type marker
        g.setColour(print);
        g.setFont(ui::F(12.5f * s, true));
        ui::dt(g, juce::String(st.name), juce::Rectangle<float>(e.getX() + 30.f * s, e.getY() + 3.f * s, (f.w - 100.f) * s, 22.f * s), juce::Justification::centredLeft, false);
        // small selector arrow right of the name
        juce::GlyphArrangement ga; ga.addLineOfText(ui::F(12.5f * s, true), ui::sc(st.name), 0.f, 0.f);
        const float tw = ga.getBoundingBox(0, -1, true).getWidth();
        const float ax = e.getX() + 34.f * s + tw, ay = e.getY() + 14.f * s;
        juce::Path tri; tri.addTriangle(ax, ay - 2.f * s, ax + 6.f * s, ay - 2.f * s, ax + 3.f * s, ay + 2.5f * s);
        g.setColour(print.withAlpha(0.75f)); g.fillPath(tri);
    }

    // sample bank status
    for (auto& sec : sections)
        if (sec.title == "SAMPLE")
        {
            const auto* b = proc.bank();
            const auto pool = proc.lib.rndPool.isEmpty() ? juce::String("ALL") : proc.lib.rndPool.fromFirstOccurrenceOf(":", false, false).toUpperCase();
            g.setColour(ui::ink.withAlpha(0.8f)); g.setFont(ui::F(8.5f * s, true));
            ui::dt(g, addedNote > 0 ? addedMsg : b ? juce::String(b->size()) + " SOUNDS  |  RND: " + pool : (proc.loadingSounds.load() ? "LOADING SOUNDS..." : "NO SOUNDS YET - CLICK + ADD SOUNDS"),
                       juce::Rectangle<float>((sec.x + 636.f) * s, (sec.y + 174.f) * s, 180.f * s, 11.f * s), juce::Justification::centred, false);
        }

    // caption rows inside the merged LFO / WHEEL-MOD section
    for (auto& sec : sections)
        if (sec.title == "LFO / WHEEL-MOD")
        {
            g.setColour(ui::ink.withAlpha(0.75f)); g.setFont(ui::F(8.5f * s, true));
            ui::dt(g, "WHEEL / AUTO  DESTINATION", juce::Rectangle<float>((sec.x + 9.f) * s, (sec.y + 22.f + 76.f + 26.f) * s, 290.f * s, 12.f * s), juce::Justification::centred, false);
        }
}
