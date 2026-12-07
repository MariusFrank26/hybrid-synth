# Hybrid Poly Synth (VST3 prototype)

8-voice polyphonic subtractive synth modelled on the hardware prototype panel:
Poly-Mod, Osc A/B (PolyBLEP saw/pulse/tri, sync, lo-freq), Mixer, 4-pole ladder filter + ADSR,
Amp ADSR, LFO + Wheel-Mod, Prophet-style Programmer (5 banks x 8 programs), glide,
and the 3 switchable pedals: DRIFT (tape delay), LOOP (micro looper), SHIFT (pitch echo).
Mod wheel (CC1), pitch bend, sustain (CC64) are supported.

## Build on Windows (Visual Studio 2022 or Build Tools, CMake, Git)
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target HybridPolySynth_VST3 HybridPolySynth_Standalone

JUCE 8.0.15 is fetched automatically. Output:
`build/HybridPolySynth_artefacts/Release/VST3/Hybrid Poly Synth.vst3`
-> copy to `C:\Program Files\Common Files\VST3\`.

## No local toolchain? Use GitHub Actions
Push this folder to a (private) GitHub repo; `.github/workflows/build.yml` builds the Windows VST3
and Standalone .exe and attaches them as a downloadable artifact.
