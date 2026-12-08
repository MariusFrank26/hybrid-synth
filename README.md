# Hybrid Poly Synth (VST3)

Sample-based hybrid synth: two sample layers (A/B) with XY morph, analog oscillators for sub/body,
ladder filter, amp + filter envelopes, LFO/wheel-mod, FX bus and three pedal slots.
Each slot holds any of 14 pedals: TIME (DRIFT, GRAIN, SHIFT, REVERSE), DIRT (TAPE, VINYL, CRUSH, DRIVE), MOD (CHORUS, PHASER, TREM, FILTER) and COMP / VERB.
Click a pedal's name to swap it. The dice randomises its knobs (right-click: random pedal, reset). RND ALL picks three different pedals.
Tuning knobs (OSC A/B FREQ, FINE, TUNE B, MASTER TUNE) snap to semitones / centre when you let go near a marker.

## Pedals (17 types, 3 slots)
Every pedal has an 8-switch **DIP bank** on its top edge: switches 1-6 route a shared modulation source to knob 1-6,
7 flips polarity (+/-), 8 picks the source (L = the motion LFO, E = envelope follower of the pedal input).
Three pedals have a second footswitch:
- **LOOPER** (micro looper): always listening; GRAB snaps the last LENGTH seconds (or 2/4/8 beats at the host tempo) into a layer that loops at once. LAYERS steps back through the last three grabs, STABLE ages the loop (wow, flutter, roll-off, sample-rate drop), FADE thins out older layers, SPEED strip: 1/2, 1x, 2x, reverse.
- **STRETCH** (clocked stretch): micro-loops of the live buffer with their own clock (RATE = pitch/speed, SIZE or synced 1/8-1/2), SPREAD and SMEAR blur the stereo image, FREEZE holds the buffer.
- **SCAN** (scan echo): three-tap echo whose tap positions are moved by the playing dynamics (or a slow LFO), giving pitched repeats. HOLD freezes the repeats.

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
