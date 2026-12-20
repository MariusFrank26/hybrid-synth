#include "PluginEditor.h"
#include "Art.h"

static constexpr float DISP = 76.f;                          // looper display under the pedals
static constexpr float W = 1480.f, H = 1000.f + DISP, CHEEK = 54.f, PANEL_H = 810.f + DISP, HDR = 44.f;

ui::Knob* HybridEditor::knob(const juce::String& id, const juce::String& text)
{
    auto* k = new ui::Knob(proc.apvts, id, text);
    // tuning knobs: snap to semitone markers on mouse release (48 st over full range)
    if (id == "s_tune") k->setStepped(48);              // Tune B: whole semitones, +/- 24
    else if (id == "m_tune") k->setStepped(24);              // master tune: whole semitones, +/- 12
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
    for (auto* pg : { &pageSample, &pagePedals }) { pg->setInterceptsMouseClicks(false, true); addAndMakeVisible(pg); }
    lnf.cap = juce::Colour(0xfff6f4ef); lnf.tick = ui::accent;
    wheelLnf.cap = lnf.cap;
    for (int i = 0; i < hps::kNumFixed; ++i) { pedalLnf[i].cap = juce::Colour(0xff222226); pedalLnf[i].look = 1; pedalLnf[i].tick = juce::Colour(hps::kPedals[hps::kFixedPedal[i]].tick); }
    for (auto& l : fxLnf) { l.cap = juce::Colour(0xff222226); l.look = 2; }

    // ---- panel controls
    for (auto [id, t] : std::initializer_list<std::pair<const char*, const char*>> {
             { "f_cut", "CUTOFF" }, { "f_res", "RESO" }, { "f_env", "ENV AMT" }, { "f_kbd", "KBD" },
             { "f_a", "ATTACK" }, { "f_d", "DECAY" }, { "f_s", "SUSTAIN" }, { "f_r", "RELEASE" },
             { "a_a", "ATTACK" }, { "a_d", "DECAY" }, { "a_s", "SUSTAIN" }, { "a_r", "RELEASE" },
             { "s_start", "START" }, { "s_tune", "TUNE B" }, { "s_lvl", "LEVEL" }, { "m_vol", "VOLUME" }, { "m_tune", "TUNE" }, { "m_glide", "GLIDE" }, { "m_drift", "DRIFT" }, { "m_drive", "DRIVE" }, { "m_velo", "VELOCITY" }, { "s_var", "HUMANIZE" } })
        knob(id, t);

    for (auto [id, t] : std::initializer_list<std::pair<const char*, const char*>> {
             { "s_kbd", "KEYS" }, { "s_rev", "REV" }, { "s_loop", "LOOP" } })
        toggle(id, t);

    // ---- sample section (two layers, randomise, sounds folder)
    pickA = new ui::SoundPicker(proc, "s_a", "A", ui::accent.brighter(0.25f));
    pickB = new ui::SoundPicker(proc, "s_b", "B", juce::Colour(0xff7fd6d0));
    pickA->onEmptyClick = pickB->onEmptyClick = [this] { soundsBtn.triggerClick(); };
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
    poolBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0x1affffff)); poolBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff6f4ef));
    addAndMakeVisible(poolBtn); poolBtn.onClick = [this] { rndMenu(&poolBtn); }; updatePoolBtn();
    addBtn.setTooltip("Add your own one-shots (wav, aif, flac). They are copied into your user library, on top of the factory sounds, and appear under User. Drag and drop onto the plugin works too.");
    addBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser>("Choose one-shots to add to the library", juce::File::getSpecialLocation(juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
                             [this](const juce::FileChooser& fc) { addSounds(fc.getResults()); });
    };
    soundsBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser>("Choose a folder of one-shots (a kit) or the Rodeo sounds zip", juce::File::getSpecialLocation(juce::File::userMusicDirectory), "*");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories | juce::FileBrowserComponent::canSelectFiles,
                             [this](const juce::FileChooser& fc)
                             {
                                 auto f = fc.getResult();
                                 if (f.existsAsFile() && f.hasFileExtension("zip")) { proc.installSoundsZip(f); return; }
                                 if (! f.isDirectory()) return;
                                 const int n = proc.importFolder(f);
                                 addedMsg = n > 0 ? "ADDED KIT: " + juce::String(n) + (n == 1 ? " SOUND" : " SOUNDS") : "NO SOUNDS FOUND";
                                 addedNote = 100; repaint();
                             });
    };

    // ---- header: preset display + library browser
    display = new ui::PresetDisplay(proc);
    owned.add(display); addAndMakeVisible(display);
    display->onBrowse = [this] { showBrowser(browser == nullptr || ! browser->isVisible()); };
    browseBtn.onClick = [this] { showBrowser(! drawerOpen); };
    updateBtn.setColour(juce::TextButton::buttonColourId, ui::accent); updateBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    addChildComponent(updateBtn); addChildComponent(updateX);
    updateX.setTooltip("Dismiss: keep using this version for now");
    updateX.setColour(juce::TextButton::buttonColourId, juce::Colour(0x33ffffff)); updateX.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    updateX.onClick = [this] { hps::Updater::get().dismiss(); updateBtn.setVisible(false); updateX.setVisible(false); };
    updateBtn.onClick = [this]
    {
        auto& u = hps::Updater::get();
        if (u.busy() || u.started()) return;
        auto opts = juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::QuestionIcon).withTitle("Update Rodeo")
            .withMessage("Rodeo " + u.newVersion() + " is available.\n\nThe installer is downloaded to your Downloads folder and started. Save your project and close your DAW before you finish it, otherwise Windows cannot replace the plugin.")
            .withButton("Download and start").withButton("Later");
        juce::AlertWindow::showAsync(opts, [](int r) { if (r == 1) hps::Updater::get().download(); });
    };
    hps::Updater::get().check();
    saveBtn.onClick = [this] { openSaveDialog(); };
    mutateBtn.onClick = [this] { mutateMenu(); };
    filterScope = new ui::FilterScope(proc.apvts); envScope = new ui::EnvScope(proc.apvts);
    owned.add(envScope); addAndMakeVisible(envScope);
    looperScope = new ui::LooperScope(proc); owned.add(looperScope); addAndMakeVisible(looperScope);
    owned.add(filterScope); addAndMakeVisible(filterScope);

    // ---- pedals: three slots, each can hold any of the catalogue pedals
    for (int i = 0; i < hps::kNumFixed; ++i)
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
    for (int i = 0; i < hps::kNumFixed; ++i)
    {
        for (auto* k : pedals[i].knobs) { k->setLookAndFeel(&pedalLnf[i]); k->caps = true; }
        pedals[i].tog->setLookAndFeel(&pedalLnf[i]);
        applyPedalType(i, false);
    }
    for (int i = 0; i < 5; ++i)
    {
        for (auto* k : fx[i].knobs) { k->setLookAndFeel(&fxLnf[i]); k->caps = true; }
        fx[i].tog->setLookAndFeel(&fxLnf[i]); fx[i].fz->setLookAndFeel(&fxLnf[i]);
        applyFxType(i, false);
    }

    scrim = new ui::DrawerScrim(); owned.add(scrim); addChildComponent(scrim);
    scrim->onClick = [this] { showBrowser(false); };
    browser = new ui::LibraryBrowser(proc);
    owned.add(browser); addChildComponent(browser);
    browser->onClose = [this] { showBrowser(false); };
    tabBar = new ui::TabBar(); owned.add(tabBar); addAndMakeVisible(tabBar);
    tabBar->names = { "Sample Engine", "Looper" }; tabBar->onChange = [this](int t) { setTab(t); };
    picker = new ui::PickerOverlay(); owned.add(picker); addChildComponent(picker);
    pickA->overlay = pickB->overlay = picker;
    palette = new ui::CommandPalette(proc); owned.add(palette); addChildComponent(palette);
    palette->actions = {
        { "Open preset browser", "Browse", [this] { showBrowser(true); } },
        { "Save preset", "Save", [this] { openSaveDialog(); } },
        { "Mutate preset", "Mutate", [this] { mutateMenu(); } },
        { "Randomise sample A + B", "Random", [this] { rndBothBtn.triggerClick(); } },
        { "Randomise FX chain", "Random", [this] { if (rndFxBtn != nullptr) rndFxBtn->triggerClick(); } },
        { "Add sounds", "Sounds", [this] { addBtn.triggerClick(); } },
        { "Add sound folder", "Sounds", [this] { soundsBtn.triggerClick(); } },
        { "Toggle arpeggiator", "Arp", [this] { if (auto* p = proc.apvts.getParameter("arp_on")) { p->beginChangeGesture(); p->setValueNotifyingHost(p->getValue() > 0.5f ? 0.f : 1.f); p->endChangeGesture(); } } },
        { "Next preset", "Step", [this] { proc.stepPreset(1); } },
        { "Previous preset", "Step", [this] { proc.stepPreset(-1); } } };
    addKeyListener(&keyHook);
    display->onBrowse = [this] { openPalette(); };

    constrainer.setFixedAspectRatio((double) (W / H));
    constrainer.setSizeLimits(740, 500, 1850, 1400);
    setConstrainer(&constrainer);
    setResizable(true, true);
    setSize(1110, (int) (1110.f * H / W));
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

static juce::Rectangle<int> drawerBounds(float s, float x0, float iw, float y0, float h)
{
    return juce::Rectangle<float>((x0 + iw - 706.f) * s, y0 * s, 700.f * s, h * s).toNearestInt();
}
void HybridEditor::showBrowser(bool show)
{
    auto& an = juce::Desktop::getInstance().getAnimator();
    const auto fin = drawerBounds(s, CHEEK, W - 2 * CHEEK, HDR + 4.f, PANEL_H - HDR - 10.f);
    drawerOpen = show;
    if (show)
    {
        scrim->setBounds(getLocalBounds().withTrimmedTop((int) ((HDR + 2.f) * s)).withHeight((int) ((PANEL_H - HDR - 2.f) * s)));
        scrim->setVisible(true); scrim->toFront(false);
        browser->refresh(); browser->setBounds(fin.translated((int) (60.f * s), 0)); browser->setAlpha(0.f);
        browser->setVisible(true); browser->toFront(true);
        an.animateComponent(browser, fin, 1.f, 230, false, 1.0, 0.0);
        browser->grabKeyboardFocus();
    }
    else
    {
        browser->drawerClosed(); scrim->setVisible(false);
        an.animateComponent(browser, fin.translated((int) (60.f * s), 0), 0.f, 180, false, 1.0, 0.0);
        juce::Component::SafePointer<juce::Component> sp(browser);
        juce::Timer::callAfterDelay(200, [this, sp] { if (sp != nullptr && ! drawerOpen) sp->setVisible(false); });
    }
}
void HybridEditor::openPalette()
{
    if (palette == nullptr) return;
    palette->setBounds(getLocalBounds());
    palette->setAlpha(0.f); palette->open();
    juce::Desktop::getInstance().getAnimator().animateComponent(palette, getLocalBounds(), 1.f, 140, false, 1.0, 0.0);
}

static juce::String poolName(const juce::String& pool)
{
    if (pool.isEmpty()) return "All sounds";
    const auto n = pool.fromFirstOccurrenceOf(":", false, false);
    return n.isEmpty() ? "Sounds folder" : n;
}
void HybridEditor::applyTab()
{
    pageSample.setVisible(tab == 0); pagePedals.setVisible(tab == 1);
    if (tabBar != nullptr) { tabBar->cur = tab; tabBar->repaint(); }
}
void HybridEditor::setTab(int t)
{
    tab = juce::jlimit(0, 1, t); applyTab();
    if (picker != nullptr) picker->close();
    repaint();
}

void HybridEditor::updatePoolBtn()
{
    poolBtn.setButtonText(poolName(proc.lib.rndPool) + "  v");
    poolBtn.setTooltip("RND A + B and the dice only pick sounds from here");
}

void HybridEditor::rndMenu(juce::Component* target)
{
    auto* b = proc.bank(); if (b == nullptr) return;
    std::map<juce::String, int> dirs, cats, fams;                        // name -> number of sounds
    for (int i = 0; i < b->size(); ++i)
    {
        const auto* m = b->meta(i);
        if (m->user) ++dirs[m->cat]; else { ++cats[m->cat]; ++fams[m->fam]; }
    }
    std::vector<ui::PickItem> its; std::map<int, juce::String> ids; int id = 1;
    auto add = [&](const juce::String& label, const juce::String& hint, const juce::String& pool)
    { ids[id] = pool; its.push_back({ label, hint, id, false, proc.lib.rndPool == pool }); ++id; };
    its.push_back({ "Randomise from", {}, 0, true, false });
    add("All sounds", juce::String((int) b->size()), "");
    if (! dirs.empty())
    {
        its.push_back({ "My folders", {}, 0, true, false });
        for (auto& [d, n] : dirs) add(d.isEmpty() ? juce::String("Sounds folder") : d, juce::String(n), "dir:" + d);
    }
    its.push_back({ "Categories", {}, 0, true, false });
    for (auto& [cn, n] : cats) if (cn.isNotEmpty()) add(cn, juce::String(n), "cat:" + cn);
    its.push_back({ "Instruments", {}, 0, true, false });
    for (auto& [f, n] : fams) if (f.isNotEmpty()) add(f, juce::String(n), "fam:" + f);
    picker->show(*target, std::move(its), [this, ids](int r)
    {
        auto it = ids.find(r);
        if (it != ids.end()) { proc.lib.rndPool = it->second; proc.lib.save(); updatePoolBtn(); repaint(); }
    }, true, 280, "Search pool");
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
    (void) proc; return hps::kFixedPedal[juce::jlimit(0, hps::kNumFixed - 1, slot)];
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
    struct PageGuard { juce::Component*& r; juce::Component* old; ~PageGuard() { r = old; } } pg { curPage, curPage };
    curPage = &pagePedals;
    auto& pu = pedals[slot];
    if (pu.shownType < 0 || pu.w <= 0.f) return;
    const auto& d = hps::kPedals[pu.shownType];
    const float ex = pu.x, ey = pu.y, pw = pu.w;
    place(pu.dice, ex + pw - 33.f, ey + 8.f, 25.f, 25.f);
    const float cw = (pw - 16.f) / (float) d.nKnobs, ky = ey + (pu.h > 300.f ? 66.f : 58.f), kh = juce::jlimit(86.f, 190.f, pu.h - 124.f);
    for (int k = 0; k < 6; ++k)
        if (k < d.nKnobs) place(pu.knobs[k], ex + 8.f + (float) k * cw, ky, cw, kh);
    const bool big = pu.h > 300.f;                                      // the wide Looper pedal: big footswitches at both ends, strips between
    {
        const float sy = big ? ey + pu.h - 50.f : ey + pu.h - 62.f;
        const bool two = pu.strips[0]->isVisible() && pu.strips[1]->isVisible();
        const float x0s = big ? ex + 190.f : ex + 10.f, wAll = big ? pw - 380.f : pw - 20.f;
        const float sw = two ? (wAll - 6.f) * 0.5f : wAll;
        float sx = x0s;
        for (int k = 0; k < 2; ++k)
            if (pu.strips[k]->isVisible()) { place(pu.strips[k], sx, sy, sw, big ? 26.f : 20.f); sx += sw + 6.f; }
    }
    place(pu.dip, ex + 14.f, ey + 41.f, pw - 28.f, big ? 20.f : 14.f);
    place(pu.in, ex + pw - 74.f, ey + 28.f, 64.f, 11.f);
    if (d.fz && big)
    {
        place(pu.foot, ex + 24.f, ey + pu.h - 86.f, 78.f, 80.f);
        place(pu.foot2, ex + pw - 24.f - 78.f, ey + pu.h - 86.f, 78.f, 80.f);
    }
    else if (d.fz)
    {
        place(pu.foot, ex + 10.f, ey + pu.h - 30.f, 26.f, 28.f);
        place(pu.foot2, ex + pw * 0.5f + 4.f, ey + pu.h - 30.f, 26.f, 28.f);
    }
    else place(pu.foot, ex + pw * 0.5f - 15.f, ey + pu.h - 30.f, 30.f, 28.f);
    place(pu.tog, ex + 8.f, ey + pu.h - 28.f, 54.f, 22.f);
}

void HybridEditor::pedalDiceMenu(int slot)
{
    picker->show(*pedals[slot].dice, { { "Randomise settings", {}, 1, false, false }, { "Reset to defaults", {}, 2, false, false } },
        [this, slot](int r) { if (r == 1) randomisePedal(slot, false); else if (r == 2) applyPedalType(slot, true); }, false, 220);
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
        else if (n == "PITCH") v = 0.5f;          // pitch stays neutral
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
    struct PageGuard { juce::Component*& r; juce::Component* old; ~PageGuard() { r = old; } } pg { curPage, curPage };
    curPage = &pageSample;
    auto& f = fx[slot];
    if (f.shownType < 0 || f.w <= 0.f) return;
    const auto& d = hps::kPedals[f.shownType];
    place(f.on, f.x + 8.f, f.y + 5.f, 32.f, 18.f);
    place(f.nameHit, f.x + 46.f, f.y + 3.f, f.w - 118.f, 22.f);
    place(f.tog, f.x + f.w - 68.f, f.y + 4.f, 62.f, 20.f);
    place(f.fz, f.x + f.w - 84.f, f.y + 4.f, 78.f, 20.f);
    const bool two = d.s1 != nullptr && d.s2 != nullptr, hasStrips = d.s1 != nullptr || d.s2 != nullptr;
    const float stripH = 24.f, top = f.y + 34.f, bottom = f.y + f.h - (hasStrips ? stripH + 14.f : 8.f);
    const int n = d.nKnobs, cols = n <= 3 ? n : (n == 4 ? 2 : 3), rows = (n + cols - 1) / cols;
    const float cw = (f.w - 12.f) / (float) cols, rh = juce::jmin(150.f, (bottom - top) / (float) rows);
    const float y0 = top + ((bottom - top) - rh * (float) rows) * 0.5f;
    for (int k = 0; k < n; ++k) place(f.knobs[k], f.x + 6.f + (float) (k % cols) * cw, y0 + (float) (k / cols) * rh, cw, rh);
    if (hasStrips)
    {
        const float sw = two ? (f.w - 22.f) / 2.f : f.w - 16.f;
        float sx = f.x + 8.f;
        for (int k = 0; k < 2; ++k)
            if (f.strips[k]->isVisible()) { place(f.strips[k], sx, f.y + f.h - stripH - 8.f, sw, stripH); sx += sw + 6.f; }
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
    std::vector<ui::PickItem> its;
    const int cur = fxType(proc, slot);
    for (const char* grp : { "TIME", "DIRT", "MOD", "SPACE" })
    {
        its.push_back({ grp, {}, 0, true, false });
        for (int t = 0; t < hps::kNumPedals; ++t)
            if (hps::isFxType(t) && juce::String(hps::kPedals[t].group) == grp)
                its.push_back({ hps::kPedals[t].name, hps::kPedals[t].tag, t + 1, false, t == cur });
    }
    its.push_back({ "Slot", {}, 0, true, false });
    its.push_back({ "Reset slot to defaults", {}, 1000, false, false });
    picker->show(*fx[slot].nameHit, std::move(its), [this, slot](int r)
    {
        if (r <= 0) return;
        if (r == 1000) { applyFxType(slot, true); return; }
        setChoice(proc.apvts, "x" + juce::String(slot + 1) + "_type", r - 1);
        applyFxType(slot, true);
    }, false, 300);
}

void HybridEditor::refreshLearnMarks()
{
    const auto lid = proc.learningId();
    for (auto& kv : comp)
        if (auto* k = dynamic_cast<ui::Knob*>(kv.second)) k->setLearn(kv.first == lid && lid.isNotEmpty(), proc.ccFor(kv.first));
}
void HybridEditor::mutateMenu()
{
    picker->show(mutateBtn, { { "Nudge", {}, 0, true, false }, { "Mutate subtle", {}, 1, false, false }, { "Mutate medium", {}, 2, false, false }, { "Mutate wild", {}, 3, false, false },
                              { "Presets", {}, 0, true, false }, { "Back to preset", {}, 4, false, false }, { "Save 8 variants as user presets", {}, 5, false, false } },
        [this](int r)
        {
            if (r == 1) proc.mutate(0.06f); else if (r == 2) proc.mutate(0.14f); else if (r == 3) proc.mutate(0.3f);
            else if (r == 4) { const int i = proc.currentIndex(); if (i >= 0) proc.loadPreset(i); }
            else if (r == 5) { proc.makeVariants(8, 0.16f); if (browser != nullptr && browser->isVisible()) browser->refresh(); }
        }, false, 280);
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
    if (++updateTick >= 20)
    {
        updateTick = 0;
        auto& u = hps::Updater::get();
        const bool show = u.available();
        if (show != updateShown || show)
        {
            updateShown = show; updateBtn.setVisible(show); updateX.setVisible(show);
            updateBtn.setButtonText(u.busy() ? "Downloading..." : (u.status().isNotEmpty() ? u.status() : "Update " + u.newVersion() + " available"));
        }
    }
    if (++scanTick >= 60) { scanTick = 0; proc.checkSoundsFolder(); }
    if (proc.installProgress.load() >= 0.f) { addedMsg = "INSTALLING SOUNDS " + juce::String(juce::roundToInt(proc.installProgress.load() * 100.f)) + "%"; addedNote = 60; installShown = true; repaint(); }
    else if (installShown) { installShown = false; const int w = proc.installResult.load(); addedMsg = w > 0 ? "SOUNDS INSTALLED: " + juce::String(w) + " FILES" : "NO SOUNDS FOUND IN THAT ZIP"; addedNote = 100; repaint(); }
    if (addedNote > 0 && --addedNote == 0) repaint();
    for (int i = 0; i < hps::kNumFixed; ++i) if (slotType(proc, i) != pedals[i].shownType) applyPedalType(i, false);
    for (int i = 0; i < 5; ++i) if (fxType(proc, i) != fx[i].shownType) applyFxType(i, false);
    if (arpSteps != nullptr) arpSteps->setPlayhead(proc.arp.currentStep());
    for (int i = 0; i < hps::kNumFixed; ++i) if (pedals[i].foot != nullptr && pedals[i].foot->getToggleState()) pedals[i].foot->repaint();
    for (int i = 0; i < 5; ++i) if (fx[i].on != nullptr && fx[i].on->getToggleState()) fx[i].on->repaint();
    if (dirty) { display->repaint(); repaint(); }
    if (! pitch.isMouseButtonDown() && std::abs(proc.pitchWheel.load() - (float) pitch.getValue()) > 0.01f)
        pitch.setValue(proc.pitchWheel.load(), juce::dontSendNotification);
    if (! mod.isMouseButtonDown() && std::abs(proc.modWheel.load() - (float) mod.getValue()) > 0.01f)
        mod.setValue(proc.modWheel.load(), juce::dontSendNotification);
}

void HybridEditor::place(juce::Component* c, float x, float y, float w, float h)
{
    if (curPage != nullptr && c->getParentComponent() != curPage) curPage->addChildComponent(c);
    c->setBounds(juce::Rectangle<float>(x * s, y * s, w * s, h * s).toNearestInt());
}
void HybridEditor::place(const juce::String& id, float x, float y, float w, float h)
{
    place(comp.at(id), x, y, w, h);
}

void HybridEditor::resized()
{
    curPage = nullptr;
    s = (float) getWidth() / W; ui::uiScale = s;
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

    const float g = 10.f, g2 = 10.f;
    const float yA = 50.f, rowA = 250.f, yB = yA + rowA + g, rowB = 170.f, yC = yB + rowB + g, rowC = 150.f;
    const float yP = 50.f, pedH = 340.f, scopeH = 410.f;
    float masterW = 0.f, x = X0;
    pageSample.setBounds(getLocalBounds()); pagePedals.setBounds(getLocalBounds());

    // ---- header: brand | tabs | preset display | browse | save
    curPage = nullptr;
    {
        const float dw = 500.f, dx = (W - dw) / 2.f;
        place(display, dx, 6.f, dw, 34.f);
        place(&skel, 1214.f, 1.f, 210.f, 42.f);
        place(&browseBtn, dx + dw + 10.f, 9.f, 92.f, 28.f);
        place(&saveBtn, dx + dw + 108.f, 9.f, 70.f, 28.f);
        place(&mutateBtn, dx - 82.f, 9.f, 72.f, 28.f);
        place(&updateBtn, 1176.f, 9.f, 212.f, 28.f);
        place(&updateX, 1392.f, 9.f, 30.f, 28.f);
        place(tabBar, CHEEK + 142.f, 9.f, 200.f, 28.f);
    }

    // =========================== TAB 1: SAMPLE ENGINE ===========================
    curPage = &pageSample;
    // ---- row A: the sample section gets the room: big waveform pickers and the controls beside them
    {
        const float xs = X0 + g, sw = IW - 2.f * g, pw = 400.f, ph = rowA - 26.f - 12.f;
        place(pickA, xs + 10.f, yA + 26.f, pw, ph);
        place(pickB, xs + 18.f + pw, yA + 26.f, pw, ph);
        place(diceA, xs + 10.f + pw - 34.f, yA + 31.f, 28.f, 28.f);
        place(diceB, xs + 18.f + 2.f * pw - 34.f, yA + 31.f, 28.f, 28.f);
        const float kx = xs + 36.f + 2.f * pw, bCell = 130.f, bKH = 88.f;
        place("s_start", kx, yA + 26.f, bCell, bKH); place("s_tune", kx + bCell, yA + 26.f, bCell, bKH); place("s_var", kx + 2.f * bCell, yA + 26.f, bCell, bKH);
        const float sy = yA + 26.f + bKH + 4.f;
        place("s_kbd", kx, sy, bCell, TH - 4.f); place("s_rev", kx + bCell, sy, bCell, TH - 4.f); place("s_loop", kx + 2.f * bCell, sy, bCell, TH - 4.f);
        const float by = sy + 36.f;
        place(&rndBothBtn, kx + 2.f, by, 3.f * bCell - 4.f - 156.f, 34.f);
        place(&poolBtn, kx + 3.f * bCell - 152.f, by, 150.f, 34.f);
        place(&addBtn, kx + 2.f, by + 42.f, 3.f * bCell - 4.f - 100.f, 26.f);
        place(&soundsBtn, kx + 3.f * bCell - 98.f, by + 42.f, 96.f, 26.f);
        statusR = { kx, by + 76.f, 3.f * bCell, 12.f };
        sections.push_back({ "SAMPLE", xs, yA, sw, rowA });
    }

    // ---- row B: FILTER | AMP | ENVELOPES | MORPH
    {
        const float fCell = 84.f, aCell = 88.f, KHb = (rowB - 22.f - 8.f) * 0.5f;
        const float fw = 4.f * fCell + 2.f * PAD, aw = 2.f * aCell + 2.f * PAD, sqd = rowB - 36.f, xyW = sqd + 20.f;
        const float ew = (IW - 2.f * g2) - fw - aw - xyW - 3.f * g2;
        x = X0 + g2;
        {
            const char* r1[4] = { "f_cut", "f_res", "f_env", "f_kbd" }; const char* r2[4] = { "f_a", "f_d", "f_s", "f_r" };
            for (int i = 0; i < 4; ++i) { place(r1[i], x + PAD + (float) i * fCell, yB + 22.f, fCell, KHb); place(r2[i], x + PAD + (float) i * fCell, yB + 22.f + KHb, fCell, KHb); }
            sections.push_back({ "FILTER", x, yB, fw, rowB }); x += fw + g2;
        }
        {
            const char* a4[4] = { "a_a", "a_d", "a_s", "a_r" };
            for (int i = 0; i < 4; ++i) place(a4[i], x + PAD + (float) (i % 2) * aCell, yB + 22.f + (float) (i / 2) * KHb, aCell, KHb);
            sections.push_back({ "AMPLIFIER", x, yB, aw, rowB }); x += aw + g2;
        }
        if (filterScope != nullptr) filterScope->setVisible(false);       // removed: decoration only
        place(envScope, x + 10.f, yB + 26.f, ew - 20.f, rowB - 36.f);
        sections.push_back({ "ENVELOPES", x, yB, ew, rowB }); x += ew + g2;
        place(xy, x + 10.f, yB + 26.f, sqd, sqd);
        sections.push_back({ "Morph  A / B  x  FX", x, yB, xyW, rowB });
    }

    // ---- row C: arpeggiator, one wide strip
    {
        x = X0 + g2; arpX = x; arpW = IW - 2.f * g2; arpY = yC;
        place("arp_on", x + 10.f, yC + 26.f, 120.f, 22.f); place("arp_hold", x + 142.f, yC + 26.f, 110.f, 22.f);
        place("arp_mode", x + 64.f, yC + 54.f, 560.f, 28.f);
        place("arp_rate", x + 64.f, yC + 86.f, 560.f, 28.f);
        place("arp_oct", x + 64.f, yC + 118.f, 180.f, 28.f);
        place("arp_gate", x + 660.f, yC + 30.f, CELL, 70.f); place("arp_swing", x + 724.f, yC + 30.f, CELL, 70.f);
        place(arpSteps, x + 800.f, yC + 46.f, 400.f, 44.f);
        sections.push_back({ "ARPEGGIATOR", x, yC, arpW, rowC });
    }
    curPage = &pageSample;
    // ---- FX section: five tall slots, knobs in two rows so every label and option is readable
    {
        const float yD = yC + rowC + g, fxX = X0 + g2, fxW = IW - 2.f * g2, gs = 8.f, sw = (fxW - 12.f - 4.f * gs) / 5.f;
        const float fxH = PANEL_H - 8.f - yD, sh = fxH - 24.f - 6.f;
        for (int i = 0; i < 5; ++i)
        {
            auto& f = fx[i];
            f.x = fxX + 6.f + (float) i * (sw + gs); f.y = yD + 24.f; f.w = sw; f.h = sh;
            layoutFx(i);
        }
        place(rndFxBtn, fxX + fxW - 128.f, yD + 2.f, 120.f, 22.f);
        sections.push_back({ "FX", fxX, yD, fxW, fxH });
    }
    const size_t nTab0 = sections.size();

    // =========================== TAB 2: PEDALS ===========================
    curPage = &pagePedals;
    {
        x = X0 + g2;
        const float gp = 14.f, pedW = IW - 2.f * g2, inner = pedW - 28.f, pw = inner, x0 = x + 14.f;
        auto& pu = pedals[0];
        pu.x = x0; pu.y = yP + 24.f; pu.w = pw; pu.h = pedH;
        layoutPedal(0);
        place(bounceA, x + 10.f, yP + 1.f, 112.f, 22.f); place(bounceB, x + 128.f, yP + 1.f, 112.f, 22.f); place(bounceLen, x + 248.f, yP + 2.f, 96.f, 20.f);
        place(looperScope, x0, yP + 24.f + pedH + gp, inner, scopeH);
        sections.push_back({ "LOOPER", x, yP, pedW, 24.f + pedH + gp + scopeH + 10.f });
    }
    for (size_t i = nTab0; i < sections.size(); ++i) sections[i].tab = 1;

    // ---- master: compact block left of the keys (both tabs)
    curPage = nullptr;
    {
        const char* r1[4] = { "m_vol", "m_tune", "m_glide", "m_drift" }, *r2[3] = { "m_drive", "m_velo", "s_lvl" };
        const float mc = 56.f, mkh = 70.f, mx = CHEEK + 62.f, my = PANEL_H + 14.f;
        for (int i = 0; i < 4; ++i) place(r1[i], mx + 8.f + (float) i * mc, my + 22.f, mc, mkh);
        for (int i = 0; i < 3; ++i) place(r2[i], mx + 8.f + (float) i * mc + mc * 0.5f, my + 22.f + mkh, mc, mkh);
        sections.push_back({ "MASTER", mx, my, 4.f * mc + 16.f, 22.f + 2.f * mkh + 8.f, -1 });
        masterW = 4.f * mc + 16.f;
    }
    applyTab();

    // ---- lower: wheels + keys
    place(&pitch, CHEEK + 8.f, PANEL_H + 40.f, 20.f, 118.f);
    place(&mod, CHEEK + 32.f, PANEL_H + 40.f, 20.f, 118.f);
    const float kx0 = CHEEK + 62.f + masterW + 10.f;
    keys.setBounds(juce::Rectangle<float>(kx0 * s, (PANEL_H + 20.f) * s, (X0 + IW - kx0) * s, (H - PANEL_H - 20.f) * s).toNearestInt());
    keys.setKeyWidth(keys.getWidth() / 36.f);
    if (browser != nullptr && drawerOpen && ! juce::Desktop::getInstance().getAnimator().isAnimating(browser)) browser->setBounds(drawerBounds(s, X0, IW, HDR + 4.f, PANEL_H - HDR - 10.f));
    if (scrim != nullptr && scrim->isVisible()) scrim->setBounds(getLocalBounds().withTrimmedTop((int) ((HDR + 2.f) * s)).withHeight((int) ((PANEL_H - HDR - 2.f) * s)));
    if (palette != nullptr) palette->setBounds(getLocalBounds());
    if (picker != nullptr) picker->setBounds(getLocalBounds());
    repaint();
}

// ---- v27 surface textures (generated once) ----
static const juce::Image& grainTex()
{
    static juce::Image& img = *new juce::Image([] { juce::Image i(juce::Image::ARGB, 96, 96, true); juce::Random r(5);
        for (int y = 0; y < 96; ++y) for (int x = 0; x < 96; ++x)
        { const float v = r.nextFloat(); i.setPixelAt(x, y, v > 0.5f ? juce::Colours::white.withAlpha((v - 0.5f) * 0.20f) : juce::Colours::black.withAlpha((0.5f - v) * 0.26f)); }
        return i; }());
    return img;
}
static const juce::Image& brushedTex()
{
    static juce::Image& img = *new juce::Image([] { juce::Image i(juce::Image::ARGB, 160, 64, true); juce::Random r(9);
        for (int y = 0; y < 64; ++y) { const float base = r.nextFloat(); for (int x = 0; x < 160; ++x)
        { const float v = juce::jlimit(0.f, 1.f, base * 0.8f + r.nextFloat() * 0.35f); i.setPixelAt(x, y, v > 0.5f ? juce::Colours::white.withAlpha((v - 0.5f) * 0.16f) : juce::Colours::black.withAlpha((0.5f - v) * 0.20f)); } }
        return i; }());
    return img;
}
static void screw(juce::Graphics& g, juce::Point<float> c, float r, float ang)
{
    g.setColour(juce::Colours::black.withAlpha(0.45f)); g.fillEllipse(juce::Rectangle<float>(r * 2.2f, r * 2.2f).withCentre(c + juce::Point<float>(0.f, r * 0.35f)));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffe9e9ec), c.x, c.y - r, juce::Colour(0xff55555b), c.x, c.y + r, false));
    g.fillEllipse(juce::Rectangle<float>(r * 2.f, r * 2.f).withCentre(c));
    g.setColour(juce::Colour(0xff1a1a1d));
    g.drawLine(c.x - std::cos(ang) * r * 0.75f, c.y - std::sin(ang) * r * 0.75f, c.x + std::cos(ang) * r * 0.75f, c.y + std::sin(ang) * r * 0.75f, r * 0.34f);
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
    g.setFont(ui::F(10.5f * s, true));
    g.setColour(ui::ink.withAlpha(0.7f));
    g.drawText("by Newgen Circuits", juce::Rectangle<float>((CHEEK + 14.f) * s, 26.f * s, 260.f * s, 14.f * s), juce::Justification::centredLeft, false);
    g.setColour(ui::sand.withAlpha(0.30f));
    g.drawHorizontalLine((int) ((HDR + 2.f) * s), (CHEEK + 10.f) * s, (W - CHEEK - 10.f) * s);

    g.setColour(ui::ink);
    g.setFont(ui::F(10.5f * s, true));
    ui::dt(g, "PITCH", juce::Rectangle<float>((CHEEK + 2.f) * s, (PANEL_H + 164.f) * s, 36.f * s, 12.f * s), juce::Justification::centred, false);
    ui::dt(g, "MOD", juce::Rectangle<float>((CHEEK + 28.f) * s, (PANEL_H + 164.f) * s, 36.f * s, 12.f * s), juce::Justification::centred, false);

    // sections
    for (auto& sec : sections)
    {
        if (sec.tab != tab && sec.tab >= 0) continue;
        auto r = juce::Rectangle<float>(sec.x * s, sec.y * s, sec.w * s, sec.h * s);
        g.setColour(juce::Colour(0xff14100e).withAlpha(0.93f)); g.fillRoundedRectangle(r, 8.f * s);
        g.setColour(juce::Colours::white.withAlpha(0.07f)); g.drawRoundedRectangle(r.reduced(0.5f * s), 8.f * s, 1.f * s);
        g.setColour(ui::ink);
        g.setFont(ui::D(13.5f * s));
        ui::dt(g, sec.title, r.withHeight(20.f * s), juce::Justification::centred, false);
        g.setColour(juce::Colours::white.withAlpha(0.05f));
        g.drawHorizontalLine((int) (r.getY() + 20.f * s), r.getX() + 8 * s, r.getRight() - 8 * s);
    }

    // stomp boxes
    for (int i = 0; i < hps::kNumFixed && tab == 1; ++i)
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
                g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff4f4f2), 0.f, j.getY(), juce::Colour(0xff4d4f55), 0.f, j.getBottom(), false));
                g.fillRoundedRectangle(j, 1.5f * s);
                g.setColour(juce::Colours::black.withAlpha(0.35f)); g.drawLine(j.getX(), j.getCentreY(), j.getRight(), j.getCentreY(), 0.8f * s);
            }
        for (int k = 0; k < 6; ++k) { g.setColour(juce::Colours::black.withAlpha(0.09f)); g.fillRoundedRectangle(e.translated(0.f, (2.f + (float) k * 1.6f) * s).expanded((float) k * 0.7f * s), rad + (float) k); }
        {
            juce::Path clip; clip.addRoundedRectangle(e, rad);
            g.saveState(); g.reduceClipRegion(clip);
            // matte powder coat: vertical falloff, overhead light, grain
            g.setGradientFill(juce::ColourGradient(body.brighter(0.18f), e.getX(), e.getY(), body.darker(0.45f), e.getX(), e.getBottom(), false));
            g.fillRect(e);
            g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.20f), e.getCentreX(), e.getY() + e.getHeight() * 0.12f, juce::Colours::white.withAlpha(0.f), e.getCentreX(), e.getY() + e.getHeight() * 0.12f + e.getWidth() * 0.95f, true));
            g.fillRect(e);
            // engraved ripple lines (generic sound-wave rings)
            {
                const float cx = e.getCentreX(), cy = e.getY() + e.getHeight() * 0.64f;
                for (int k = 1; k < 22; ++k)
                {
                    const float rr = (float) k * 7.5f * s;
                    g.setColour(juce::Colours::black.withAlpha(0.10f)); g.drawEllipse(cx - rr, cy - rr, rr * 2.f, rr * 2.f, 0.8f * s);
                    g.setColour(juce::Colours::white.withAlpha(0.05f)); g.drawEllipse(cx - rr + 0.9f * s, cy - rr + 0.9f * s, rr * 2.f, rr * 2.f, 0.8f * s);
                }
            }
            g.setTiledImageFill(grainTex(), 0, 0, 1.f); g.fillRect(e);
            g.restoreState();
        }
        // bevel: bright upper edge, dark lower edge
        g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.42f), e.getX(), e.getY(), juce::Colours::white.withAlpha(0.f), e.getX(), e.getY() + e.getHeight() * 0.35f, false));
        g.drawRoundedRectangle(e.reduced(0.9f * s), rad - 0.9f * s, 1.1f * s);
        g.setGradientFill(juce::ColourGradient(juce::Colours::black.withAlpha(0.f), e.getX(), e.getBottom() - e.getHeight() * 0.3f, juce::Colours::black.withAlpha(0.6f), e.getX(), e.getBottom(), false));
        g.drawRoundedRectangle(e.reduced(0.6f * s), rad - 0.6f * s, 1.4f * s);
        g.setColour(juce::Colours::black.withAlpha(0.7f)); g.drawRoundedRectangle(e, rad, 1.0f * s);
        // silkscreen
        g.setColour(print.withAlpha(0.55f));
        g.drawRoundedRectangle(e.reduced(5.f * s), rad - 3.f * s, 1.f * s);
        {   // title: Sancreek, pressed into the enamel (dark drop, light lip), lit underline in the pedal's own tick colour
            const juce::String nm = juce::String(st.name).toUpperCase();
            const auto f = ui::D(23.f * s);
            auto tr = juce::Rectangle<float>(e.getX() + 14.f * s, e.getY() + 3.f * s, (pu.w - 56.f) * s, 26.f * s);
            g.setFont(f);
            g.setColour(juce::Colours::black.withAlpha(0.55f)); g.drawText(nm, tr.translated(1.1f * s, 1.5f * s), juce::Justification::centredLeft, false);
            g.setColour(juce::Colours::white.withAlpha(0.22f)); g.drawText(nm, tr.translated(-0.5f * s, -0.7f * s), juce::Justification::centredLeft, false);
            g.setColour(print); g.drawText(nm, tr, juce::Justification::centredLeft, false);
            const float tw = juce::GlyphArrangement::getStringWidth(f, nm);
            const auto tk = juce::Colour(st.tick);
            const float ux = tr.getX() + 1.f * s, uy = e.getY() + 30.5f * s;
            g.setColour(tk.withAlpha(0.28f)); g.fillRoundedRectangle(ux - 1.f * s, uy - 1.f * s, tw + 2.f * s, 4.f * s, 2.f * s);
            g.setColour(tk); g.fillRoundedRectangle(ux, uy, tw, 1.8f * s, 0.9f * s);
            // tracked tag line with a little star
            g.setColour(tk.withAlpha(0.9f));
            juce::Path star; star.addStar({ ux + 3.f * s, uy + 9.5f * s }, 5, 1.3f * s, 3.2f * s); g.fillPath(star);
            g.setFont(ui::F(12.5f * s, true)); g.setColour(print.withAlpha(0.9f));
            float tx = ux + 10.f * s; const auto tag = juce::String(st.tag).toUpperCase();
            for (auto ch : tag) { const auto c = juce::String::charToString(ch); g.drawText(c, juce::Rectangle<float>(tx, uy + 4.5f * s, 12.f * s, 10.f * s), juce::Justification::centredLeft, false); tx += juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), c) + 1.1f * s; }
        }
        g.setFont(ui::F(11.f * s, true)); g.setColour(print.withAlpha(0.8f));
        if (st.fz && pu.h > 300.f)
        {
            g.setFont(ui::F(19.f * s, true)); g.setColour(print.withAlpha(0.9f));
            ui::dt(g, "BYPASS", juce::Rectangle<float>(e.getX() + 110.f * s, e.getBottom() - 58.f * s, 90.f * s, 22.f * s), juce::Justification::centredLeft, false);
            ui::dt(g, st.fz, juce::Rectangle<float>(e.getRight() - 200.f * s, e.getBottom() - 58.f * s, 90.f * s, 22.f * s), juce::Justification::centredRight, false);
        }
        else if (st.fz)
        {
            ui::dt(g, "BYPASS", juce::Rectangle<float>(e.getX() + 38.f * s, e.getBottom() - 22.f * s, 40.f * s, 10.f * s), juce::Justification::centredLeft, false);
            ui::dt(g, st.fz, juce::Rectangle<float>(e.getX() + (pu.w * 0.5f + 32.f) * s, e.getBottom() - 22.f * s, 44.f * s, 10.f * s), juce::Justification::centredLeft, false);
        }
        else
            ui::dt(g, "BYPASS", juce::Rectangle<float>(e.getX() + e.getWidth() * 0.5f + 18.f * s, e.getBottom() - 22.f * s, 50.f * s, 10.f * s), juce::Justification::centredLeft, false);
    }

    // arpeggiator captions
    if (arpW > 0.f && tab == 0)
    {
        g.setColour(ui::ink); g.setFont(ui::F(14.f * s, true));
        ui::dt(g, "MODE", juce::Rectangle<float>((arpX + 10.f) * s, (arpY + 54.f) * s, 52.f * s, 28.f * s), juce::Justification::centredLeft, false);
        ui::dt(g, "RATE", juce::Rectangle<float>((arpX + 10.f) * s, (arpY + 86.f) * s, 52.f * s, 28.f * s), juce::Justification::centredLeft, false);
        ui::dt(g, "OCT", juce::Rectangle<float>((arpX + 10.f) * s, (arpY + 118.f) * s, 52.f * s, 28.f * s), juce::Justification::centredLeft, false);
        ui::dt(g, "STEPS", juce::Rectangle<float>((arpX + 800.f) * s, (arpY + 26.f) * s, 60.f * s, 12.f * s), juce::Justification::centredLeft, false);
    }

    // FX slot cards
    for (int i = 0; i < 5 && tab == 0; ++i)
    {
        const auto& f = fx[i];
        if (f.shownType < 0) continue;
        const auto& st = hps::kPedals[f.shownType];
        const juce::Colour body(st.body), print = ui::ink;
        auto e = juce::Rectangle<float>(f.x * s, f.y * s, f.w * s, f.h * s);
        const float rad = 8.f * s;
        for (int k = 0; k < 4; ++k) { g.setColour(juce::Colours::black.withAlpha(0.14f)); g.fillRoundedRectangle(e.translated(0.f, (1.f + (float) k * 1.2f) * s).expanded((float) k * 0.6f * s), rad); }
        {
            juce::Path clip; clip.addRoundedRectangle(e, rad);
            g.saveState(); g.reduceClipRegion(clip);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff34302d), e.getX(), e.getY(), juce::Colour(0xff161312), e.getX(), e.getBottom(), false));
            g.fillRect(e);
            g.setTiledImageFill(brushedTex(), 0, 0, 1.f); g.fillRect(e);
            g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.09f), e.getX(), e.getY(), juce::Colours::white.withAlpha(0.f), e.getX(), e.getY() + 20.f * s, false));
            g.fillRect(e.withHeight(20.f * s));
            g.restoreState();
        }
        g.setColour(juce::Colours::white.withAlpha(0.20f)); g.drawHorizontalLine((int) (e.getY() + 1.f * s), e.getX() + rad, e.getRight() - rad);
        g.setColour(juce::Colours::black.withAlpha(0.7f)); g.drawRoundedRectangle(e, rad, 1.2f * s);
        g.setColour(juce::Colours::white.withAlpha(0.07f)); g.drawRoundedRectangle(e.reduced(1.4f * s), rad - 1.f * s, 1.f * s);
        for (auto p : { juce::Point<float>(e.getRight() - 8.f * s, e.getY() + 8.f * s), juce::Point<float>(e.getRight() - 8.f * s, e.getBottom() - 8.f * s), juce::Point<float>(e.getX() + 8.f * s, e.getBottom() - 8.f * s) })
            screw(g, p, 2.9f * s, 0.6f + p.x * 0.013f + p.y * 0.007f);
        {   // engraved name plate with a lit type underline
            juce::GlyphArrangement gp; gp.addLineOfText(ui::F(14.f * s, true), ui::sc(st.name), 0.f, 0.f);
            const float pw2 = gp.getBoundingBox(0, -1, true).getWidth() + 30.f * s;
            auto plate = juce::Rectangle<float>(e.getX() + 44.f * s, e.getY() + 5.f * s, pw2, 18.f * s);
            g.setColour(juce::Colours::black.withAlpha(0.32f)); g.fillRoundedRectangle(plate, 3.f * s);
            g.setColour(juce::Colours::black.withAlpha(0.5f)); g.drawHorizontalLine((int) plate.getY(), plate.getX() + 3.f * s, plate.getRight() - 3.f * s);
            g.setColour(juce::Colours::white.withAlpha(0.10f)); g.drawHorizontalLine((int) plate.getBottom(), plate.getX() + 3.f * s, plate.getRight() - 3.f * s);
            g.setColour(body.brighter(0.6f).withAlpha(0.9f)); g.fillRoundedRectangle(plate.getX() + 4.f * s, plate.getBottom() - 1.f * s, plate.getWidth() - 8.f * s, 1.6f * s, 0.8f * s);
        }
        g.setColour(print);
        g.setFont(ui::F(14.f * s, true));
        ui::dt(g, juce::String(st.name), juce::Rectangle<float>(e.getX() + 50.f * s, e.getY() + 3.f * s, (f.w - 118.f) * s, 22.f * s), juce::Justification::centredLeft, false);
        // small selector arrow right of the name
        juce::GlyphArrangement ga; ga.addLineOfText(ui::F(14.f * s, true), ui::sc(st.name), 0.f, 0.f);
        const float tw = ga.getBoundingBox(0, -1, true).getWidth();
        const float ax = e.getX() + 54.f * s + tw, ay = e.getY() + 14.f * s;
        juce::Path tri; tri.addTriangle(ax, ay - 2.f * s, ax + 6.f * s, ay - 2.f * s, ax + 3.f * s, ay + 2.5f * s);
        g.setColour(print.withAlpha(0.75f)); g.fillPath(tri);
    }

    // sample bank status
    for (auto& sec : sections)
        if (tab == 0 && sec.title == "SAMPLE")
        {
            const auto* b = proc.bank();
            const auto pool = proc.lib.rndPool.isEmpty() ? juce::String("ALL") : proc.lib.rndPool.fromFirstOccurrenceOf(":", false, false).toUpperCase();
            g.setColour(ui::ink.withAlpha(0.8f)); g.setFont(ui::F(12.5f * s, true));
            ui::dt(g, addedNote > 0 ? addedMsg : b ? juce::String(b->size()) + " SOUNDS  |  RND: " + pool : (proc.loadingSounds.load() ? "LOADING SOUNDS..." : "NO SOUNDS YET - DROP THE SOUNDS ZIP HERE"),
                       juce::Rectangle<float>(statusR.getX() * s, statusR.getY() * s, statusR.getWidth() * s, statusR.getHeight() * s), juce::Justification::centred, false);
        }

}
