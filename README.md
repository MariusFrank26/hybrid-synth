# Rodeo by Newgen Circuits (VST3)

Rodeo is a sample-based hybrid synth: two sample layers (A/B) with XY morph, analog oscillators for sub/body,
ladder filter, amp + filter envelopes, LFO/wheel-mod, three pedals and a five-slot FX section.
Tuning: OSC A/B FREQ snap to semitones when you let go near a marker, TUNE B (+/-24) and master TUNE (+/-12) move in whole semitones, FINE snaps to centre.

## FX section (bottom of the panel, 5 slots)
Plain effects, one slot each, in series: click a slot's name to swap it, LED = on/off, dice menu next to RND FX (clean random chain: two effects at most).
Catalogue: DRIFT (tape delay), SHIFT (pitch echo), REVERSE, SCAN (scan echo), STRETCH, TAPE, VINYL, CRUSH, DRIVE, CHORUS, PHASER, FILTER, COMP, VERB.
The XY pad's vertical axis is a wet macro for the whole section. The old FX BUS reverb and tone knob are gone (VERB is a slot now).

## Pedals (3, own panel)
Each pedal has an 8-switch **DIP bank** on its top edge (1-6 route a modulation source to knob 1-6, 7 polarity, 8 source: L = motion LFO, E = envelope follower)
and an input selector (MIX, A, B, X).
- **LOOPER** (micro looper): always listening; GRAB snaps the last LENGTH seconds (or 2/4/8 beats at the host tempo) into a layer that loops at once. LAYERS steps back through the last three grabs, STABLE ages the loop, FADE thins out older layers. It only makes sound once you grab.
- **TREM** (tremolo + motion LFO): free or host-synced rate, DEPTH, SPREAD, SHAPE, PAN toggle. MOTION sends the LFO to the FX section (mix / pitch of every slot). Off or minimal in most presets.
- **GRAIN** (granular): SIZE, DENSITY, SCATTER, MIX, FREEZE. Presets keep it moderate; full-on only in `Ambient` presets.

### Resampling
BOUNCE > A / BOUNCE > B (top of the pedal section) take the last 1/2/4/8 seconds of the final output (the synth is always listened to), write them into sample slot A or B
at root C3 with loop on, and select that slot. Bounced audio is saved with the project (not with presets).

## Arpeggiator
Own section next to the pedals. ARP ON / HOLD, MODE (Up, Down, U/D, Rnd, Ord = played order, Chord), RATE (1/4 ... 1/32 incl. triplets),
OCT (1-4), GATE, SWING and 8 step pads (tap = rest). Locks to the host grid while the transport runs, otherwise free-runs at the host tempo.
The arp is global: presets never change it, and it is saved with the project.

## Presets
533 factory presets (Keys, Pad, Strings, Choir, Brass, Guitar, Winds, World, Pluck, Bell, Lead, Bass, Atmos, FX) tuned for modern hip-hop / R&B / trap.
Every preset has a clean FX chain: a little reverb, usually a little chorus, delay now and then, and sometimes one signature effect turned up (tag `Special`); `Ambient` presets get more reverb, delay and grain.
Most are two-layer mixes (transient + sustained bed, organic + synthetic, staggered attacks), clean by default; tape hiss, vinyl and drive only where it fits (vintage / guitar / leads).
The tag `Don Toliver` collects 48 psychedelic R&B / trap sounds (saturated reese, blown-out sub, tape-degraded strings, Juno pads, flanged guitar, ...).
BROWSE opens the library: filter by type, tags (AND), favourites, search. SAVE stores your own preset
(name, type, tags). Favourites and user presets live in `%APPDATA%/HybridPolySynth/library.json`.
Presets reference sounds by file name, so adding sounds never breaks them.
Regenerate the factory set: `python Tools/make_presets.py sounds/manifest.json`.

## Your own one-shots
Two ways: copy wav / aif / flac files into the sounds folder (any subfolder; the plugin notices within a few seconds), or press **+ ADD SOUNDS** in the SAMPLE section
(multi-select; the files are copied to `sounds/User/`). Dropping files onto the plugin window works too. The first added sound is loaded into sample A.
User sounds show up in the library under **User** and in the RND pool menu. New sounds are appended after the factory sounds, so saved projects and presets keep pointing at the same sounds.
On load the plugin detects where the sound really starts (adaptive threshold, ~1 ms lead-in, short fade-in) and cuts the leading silence, and brings the level to a common peak.
Root note: taken from the file name if it contains one (`Pad_A2`, `pluck C#3`, C3 = 60), otherwise C3 (shown with a ?).

## Sounds
Put WAVs in `sounds/` (not in the repo), sorted into sub-folders per instrument (Synth, Keys, Guitar, Flute, Brass, Strings, Bass, Woodwinds, Ethnic). `python Tools/sort_sounds.py sounds --go` files new loose WAVs by name. Run `python Tools/gen_manifest.py` to (re)build `manifest.json`
(root note, loop points, metadata). Sounds load on demand, so RAM stays low.
Dice buttons randomise sample A, B or both (RND A + B); pool via SOUNDS...

## Build on Windows (Visual Studio 2022 or Build Tools, CMake, Git)
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target HybridPolySynth_VST3 HybridPolySynth_Standalone

JUCE 8.0.15 is fetched automatically. Output:
`build/HybridPolySynth_artefacts/Release/VST3/Rodeo.vst3`
-> copy to `C:\Program Files\Common Files\VST3\`.

## No local toolchain? Use GitHub Actions
Push this folder to a (private) GitHub repo; `.github/workflows/build.yml` builds the Windows VST3
and Standalone .exe and attaches them as a downloadable artifact.

## Look

The UI follows the unslop checklist: neutral warm-graphite surfaces, one rust accent, no glows or hue gradients, sentence-case labels, flat controls. The colour sits in the pedals, the keys and the backdrop art.

Rodeo has a desert/cowboy theme: dusk-sand palette, white text and flat controls, set in Sancreek (logo, section titles) and Barlow Condensed (everything else), both OFL.
The backdrop is a loose scatter of tattoo-flash motifs cut from the Higgsfield flash sheet (snake, longhorn skull, sheriff star, hat, boots, saloon doors, revolvers, whiskey, ace, eagles, dagger, horseshoe, cactus, butterflies, flaming heart, flourishes, stars) as faint white ink behind the controls (`Source/Art.h`, bitmaps in `Assets/motifs`).
A small cowboy skeleton at a saloon upright piano (top right, seen from behind-left) plays along: keys held on the UI keyboard or via host MIDI light up and its hands follow.
Note: internal data folders keep the name `HybridPolySynth` so existing libraries and settings keep working.

## Accent presets

100 piano / keys presets (`Tools/make_presets.py`, block v21) layer a quiet sample from the `sounds/Accents` folder as B under a piano or e-piano as A. Accents are mixed about 10-20 dB under the piano, so they colour the body or the reverb tail. Presets reference the accent by file name, so they need the Accents folder inside the sounds folder.

## Preset audit (v23)
Tools/audit_presets.py lists drive/level stats; make_presets.py has a v23 pass that caps tape SAT/AGE, drive and crush amounts, limits A/B morph to 0.3 when B is a wild sound (unless the preset is tagged Gritty/Lofi/Experimental/FX/Special/Plugg), caps resonance and nudges extreme preset levels. Preset names are unchanged.

## Motion
LFO section shows a live scope (wave shapes follow the toggles, speed follows RATE); lit pedal/FX LEDs breathe softly.

## v24 features
- Velocity response (VELOCITY knob, master): harder hits open the filter and bring in more of B. HUMANIZE (sample section): small per-note pitch / start / level / filter variation (round-robin feel).
- Preset browser search also matches the A/B sound names. MUTATE button (left of the preset display): subtle/medium/wild nudges, back to preset, "Save 8 variants as user presets".
- MIDI learn: right-click a knob, move a controller. Mappings are saved with the plugin state; right-click again to clear.
- New FX types: PUMP (tempo-synced sidechain-style ducking) and WIDTH (M/S width, low-mono, mono-safe haas, mono check).
- FX slots can be reordered: drag a slot's name onto another slot to swap them.
- Samples can be dropped onto the plugin window (added to the User folder and selected).

## Build and release
- CI (.github/workflows/build.yml): Windows (VST3, standalone, Inno Setup installer from Installer/Rodeo.iss), macOS (universal arm64+x86_64: VST3, AU, standalone, unsigned .pkg + zip), DspTest (NaN, clipping, mono check, CPU) on both. Pushing a tag like v0.1.0 attaches the installers to a GitHub release.
- macOS builds are not notarised: on first launch use right-click > Open, or `xattr -dr com.apple.quarantine <file>`.
