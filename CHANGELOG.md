# Changelog

## v0.2.4: odd-sounding stereo samples fixed
- Samples that were nearly out of phase between left and right (about a third of the library, e.g. Accent Drive) are now narrowed automatically when they load, so they no longer sound hollow or weird.

## v0.2.3: neutral pitch, one sound removed from presets
- The Shift pedal's PITCH stays at 50% when you randomise an effect or make variants (it was being moved, which sounded off-key).
- The Accent sound "LeftRight" is no longer used in any factory preset.

## v0.2.2: install factory sounds from a zip
- Factory sounds can be installed from inside the plugin: drop the sounds zip onto Rodeo, or use + Add folder and pick the zip. Rodeo unpacks it into your user folder (Windows: AppData\\Local, macOS: ~/Library/Application Support, under Newgen Circuits/Rodeo/Sounds) and loads it, with a progress display. No Terminal needed on a Mac.

## v0.2.1: default preset
- The plugin opened on the wrong preset: the named default no longer existed after the renaming pass, so it fell back to the first preset in the list (a Yamaha piano with an Accent layer blended in and a long delay). It now starts on "Smooth Warm Rhodes Keys" (single Rhodes sample, no layer, chorus and reverb).

## v38: 600 factory presets, new Looper recording
- Factory library rebuilt around 20 sound-style profiles (about 21 presets each) from the new sound groups (mallets, choir, user synths and bells, new keys and strings); duplicates and the most experimental presets were removed. 600 presets in total.
- Looper tab: pedal on top, big display below. Grab now starts a take and Grab again stops it. Takes can be up to 24 seconds (Max time knob, or 2, 4 or 8 beats); the first take sets the loop length, later takes overdub layers in one pass. The display shows the growing waveform while recording.
- Looper rethought: knobs are now Chop (slice re-arrangement with 4/8/16/32 slices, reversed, repeated and muted slices), Stable, Mutate (pattern re-rolls by itself), Stack (octave down / up voices), Spread, Mix. All layers are always audible; Max time and Layers are gone. Re-roll button, big Bypass and Grab footswitches.
- Text sizes: knob labels, strips, buttons and the Looper view are larger, and the Looper view and sample drop zones now grow with the window.
- Releases: raising the version in CMakeLists.txt and pushing now publishes the GitHub release (installers attached) by itself; no tag step.
- Sharing: the Windows installer with sounds no longer includes your User folder. Tools/make_mac_sounds_zip.bat packs the factory sounds for Mac testers (installs to ~/Library/Application Support/Newgen Circuits/Rodeo/Sounds, which Rodeo now also searches).
- Installer: Tools\build_installer_with_sounds.bat builds a Windows installer with the factory sounds (installed to ProgramData, found automatically). Without them the plugin asks for a sound folder.
- Choir and user sound roots were re-estimated with a second pitch detector (Tools/fix_roots.py).

## v35: Looper tab, Trem and Grain as effects
- The second tab holds only the Looper (big pedal plus big view); Trem and Grain are now FX types. The FX rack moved back to the Sample Engine tab with taller slots.
- Old presets move their Trem / Grain settings into a free FX slot.
- Pitch Echo in factory presets always sits at 0 semitones (50 percent), without ramp.
- Preset browser on ALL: shuffled and interleaved by type, so no long runs of pads.

## v34: tabs, one dropdown, playable presets
- **Two tabs**: *Sample Engine* (big waveform pickers, filter, amp, envelopes, morph pad, arpeggiator) and *Pedals* (bigger pedals, Looper view, five tall FX slots with two rows of large knobs and readable options).
- **Removed**: the Filter Response display and the LFO / wheel-mod section (decoration and a rarely used modulator). The mod wheel now simply opens the filter; factory presets carry no LFO motion.
- **New dropdown** for sounds, FX type, random pool and the pedal and Mutate menus: a floating searchable list in the style of the command palette, with a dot for the current choice and keyboard control.
- **Preset browser** no longer loads a preset when you only hover it (hover-to-hear is gone); click loads, double-click loads and closes.
- **Playable presets**: Pitch Echo is off in every preset, Grain stays on Unison, the Trem never acts on pitch, analog drift and tape wobble are small and no bend/slide/drop sound is used.
## v34 (first part): descriptive preset names
- All 609 factory presets are renamed so the name says what the sound is and does: character, source instrument, role and layer B, for example `Soulful Warm Piano Keys`, `Slow Swell Synthex Pad`, `Gliding Gleeman Lead`, `Lofi Wurli Keys + Water`.
- Character words come from the preset's own tags and FX chain (Tremolo, Grainy, Tape, Dusty, Echoing ...), the source from sample A, the role from the preset type.
- Favourites and saved projects that use an old name are mapped to the new one automatically.

## v33: looper view and pedal titles
- New **Looper view** under the pedals: live listening history with the grab window, the grabbed loop as stacked layers with playhead, aging, spread and level shown live, plus a chip for every Looper knob that lights while you turn it. CLEAR empties the loop.
- Pedal titles are set in Sancreek, pressed into the enamel, with a lit underline in the pedal's colour and a tracked tag line.
- **Random pool** dropdown next to RND A + B: restrict the random picks to one of your own sound folders (MY FOLDERS), a factory category or an instrument.
- Window is 76 design units taller (1480 x 1076 ratio); the arpeggiator step pads are larger.

## v32: premium pass 2
Preset browser is now a slide-over drawer from the right (dim scrim, click outside or Esc to close) with Hover to hear: rest the mouse on a preset for a moment and it plays a short note; leaving without clicking restores the previous preset. Command palette: click the preset name in the header or press Ctrl/Cmd+K, type to find presets (name, type, tags) and actions.

## v31: premium pass 1
Manrope + JetBrains Mono. Hover/drag a knob to see its value in mono. Hardware knobs use tracked caps labels. Empty-state drop zone and loading skeleton in the sample pickers. Calmer section chrome.

## v29
Pedals are wider (one knob row, bigger knobs); the arpeggiator is narrower.

## v28: layout and iOS-style controls
Master block sits left of the keys (A-440 button removed). Morph pad is always square. Filter and Amp are smaller; new live Filter Response and Envelope displays. Toggles and FX power are iOS-style switches, choice strips are segmented controls, buttons are pills.

## v27: hardware look
Pedals: textured matte enclosures with overhead light, rendered rubber knobs with printed scale, chrome toggle switch, chrome-ringed footswitch with LED. FX slots: brushed-metal outboard units with champagne knobs, screws, engraved name plate and a lens power LED. Pedal strips now share one row when a pedal has two.

## v26: oscillators removed
The oscillator/mixer/poly-mod section is gone; the sample engine is the whole sound. Sample section and master controls are larger. 24 pure-synth presets (14 Bass, 10 Lead) without a sample were removed (609 left); presets that layered an oscillator sub now play the sample only. The wheel now moves pitch or filter.

## v24 features
- Velocity response (VELOCITY knob, master): harder hits open the filter and bring in more of B. HUMANIZE (sample section): small per-note pitch / start / level / filter variation (round-robin feel).
- Preset browser search also matches the A/B sound names. MUTATE button (left of the preset display): subtle/medium/wild nudges, back to preset, "Save 8 variants as user presets".
- MIDI learn: right-click a knob, move a controller. Mappings are saved with the plugin state; right-click again to clear.
- New FX types: PUMP (tempo-synced sidechain-style ducking) and WIDTH (M/S width, low-mono, mono-safe haas, mono check).
- FX slots can be reordered: drag a slot's name onto another slot to swap them.
- Samples can be dropped onto the plugin window (added to the User folder and selected).

## Preset audit (v23)
Tools/audit_presets.py lists drive/level stats; make_presets.py has a v23 pass that caps tape SAT/AGE, drive and crush amounts, limits A/B morph to 0.3 when B is a wild sound (unless the preset is tagged Gritty/Lofi/Experimental/FX/Special/Plugg), caps resonance and nudges extreme preset levels. Preset names are unchanged.

## Accent presets

100 piano / keys presets (`Tools/make_presets.py`, block v21) layer a quiet sample from the `sounds/Accents` folder as B under a piano or e-piano as A. Accents are mixed about 10-20 dB under the piano, so they colour the body or the reverb tail. Presets reference the accent by file name, so they need the Accents folder inside the sounds folder.
