# Hybrid Poly Synth (VST3)

Sample-based hybrid synth: two sample layers (A/B) with XY morph, analog oscillators for sub/body,
ladder filter, amp + filter envelopes, LFO/wheel-mod, FX bus and three pedal slots.
Each slot holds any of 14 pedals: TIME (DRIFT, GRAIN, SHIFT, REVERSE), DIRT (TAPE, VINYL, CRUSH, DRIVE), MOD (CHORUS, PHASER, TREM, FILTER) and COMP / VERB.
Click a pedal's name to swap it. The dice randomises its knobs (right-click: random pedal, reset). RND ALL picks three different pedals.
Tuning knobs (OSC A/B FREQ, FINE, TUNE B, MASTER TUNE) snap to semitones / centre when you let go near a marker.

## Arpeggiator
Own section next to the pedals. ARP ON / HOLD, MODE (Up, Down, U/D, Rnd, Ord = played order, Chord), RATE (1/4 ... 1/32 incl. triplets),
OCT (1-4), GATE, SWING and 8 step pads (tap = rest). Locks to the host grid while the transport runs, otherwise free-runs at the host tempo.
The arp is global: presets never change it, and it is saved with the project.

## Presets
~486 factory presets (Keys, Pad, Strings, Choir, Brass, Guitar, Winds, World, Pluck, Bell, Lead, Bass, Atmos, FX) tuned for modern hip-hop / R&B / trap.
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
