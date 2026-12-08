# Hybrid Poly Synth (VST3)

Sample-based hybrid synth: two sample layers (A/B) with XY morph, analog oscillators for sub/body,
ladder filter, amp + filter envelopes, LFO/wheel-mod, three pedals and a five-slot FX section.
Tuning knobs (OSC A/B FREQ, FINE, TUNE B, MASTER TUNE) snap to semitones / centre when you let go near a marker.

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

## Sounds
Put WAVs in `sounds/` (not in the repo), sorted into sub-folders per instrument (Synth, Keys, Guitar, Flute, Brass, Strings, Bass, Woodwinds, Ethnic). `python Tools/sort_sounds.py sounds --go` files new loose WAVs by name. Run `python Tools/gen_manifest.py` to (re)build `manifest.json`
(root note, loop points, metadata). Sounds load on demand, so RAM stays low.
Dice buttons randomise sample A, B or both (RND A + B); pool via SOUNDS...

## Build on Windows (Visual Studio 2022 or Build Tools, CMake, Git)
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target HybridPolySynth_VST3 HybridPolySynth_Standalone

JUCE 8.0.15 is fetched automatically. Output:
`build/HybridPolySynth_artefacts/Release/VST3/Hybrid Poly Synth.vst3`
-> copy to `C:\Program Files\Common Files\VST3\`.

## No local toolchain? Use GitHub Actions
Push this folder to a (private) GitHub repo; `.github/workflows/build.yml` builds the Windows VST3
and Standalone .exe and attaches them as a downloadable artifact.
