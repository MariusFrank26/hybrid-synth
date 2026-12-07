# Hybrid Poly Synth (VST3)

Sample-based hybrid synth: two sample layers (A/B) with XY morph, analog oscillators for sub/body,
ladder filter, amp + filter envelopes, LFO/wheel-mod, FX bus and three stomp-box pedals
(DRIFT tape delay, GRAIN granular, SHIFT pitch echo) that run side by side.

## Presets
~196 factory presets (Keys, Pad, Pluck, Bell, Lead, Bass, Atmos, FX) tuned for modern hip-hop / R&B / trap.
BROWSE opens the library: filter by type, tags (AND), favourites, search. SAVE stores your own preset
(name, type, tags). Favourites and user presets live in `%APPDATA%/HybridPolySynth/library.json`.
Presets reference sounds by file name, so adding sounds never breaks them.
Regenerate the factory set: `python Tools/make_presets.py sounds/manifest.json`.

## Sounds
Put WAVs in `sounds/` (not in the repo). Run `python Tools/gen_manifest.py` to (re)build `manifest.json`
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
