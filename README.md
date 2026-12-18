# Rodeo by Newgen Circuits

**A sample-based hybrid synth for keys, pads and textures, dressed like a saloon.**
Two sample layers that you morph on an XY pad, a ladder filter and envelopes to shape them, a live looper pedal, a five-slot effects rack (with Trem and Grain among 18 effects) and 600 factory presets. VST3 for Windows and macOS (AU on macOS too), plus a standalone app.

![Rodeo](docs/screenshot.png)

## What it is

Rodeo does not have oscillators. Every sound starts as a recording, and the synth part is what you do to it:

- **Two sample layers, A and B**, played together. The XY pad blends them (left to right) and drives the FX rack's wet amount (bottom to top). Tune B apart from A for intervals and thickness.
- **A real instrument around the samples**: a 4-pole ladder low-pass with its own envelope, an amp envelope, mod and pitch wheels, glide, drift, drive, velocity response and an arpeggiator.
- **A looper you can play with**: press Grab to record, press it again to stop (up to 24 seconds), then chop, mutate and stack the loop and bounce it into a sample slot. Trem (which doubles as a motion LFO for the rack) and Grain (a granulator with freeze) are effects in the FX rack.
- **A five-slot FX rack** in series, choose from 16 effects per slot, drag slots to reorder them.
- **Built for browsing**: 600 presets in a slide-over drawer, a command palette on Ctrl/Cmd+K, MIDI learn on every knob, and a Mutate button that nudges a preset into new places.
- **Your sounds first**: drop in your own one-shots, point the random buttons at one folder, and resample the synth's own output back into slot A or B.

## The look

Desert dusk with a hardware feel. The pedals are enamelled stompboxes with rubber knobs and a chrome footswitch. The FX slots are brushed-metal outboard units. Everything else is calm and flat: iOS-style switches, segmented controls and a live envelope display. Two tabs keep it roomy: **Sample Engine** (sample, filter, amp, arpeggiator and the big FX rack) and **Looper**. A small skeleton cowboy plays the saloon piano in the corner and follows what you play.

| Looper view | Preset drawer |
| --- | --- |
| ![Pedals](docs/pedals-looper-view.png) | ![Drawer](docs/preset-drawer.png) |

## Highlights

**Looper view.** Beside the pedal, a display shows what the Looper hears: a level history while you wait, the growing take while you record, then the loop as up to three stacked layers with a playhead. Turn a Looper knob and the picture answers: CHOP re-arranges the slices, STABLE ages the trace (smooth, steps, wobble), MUTATE re-rolls the pattern, STACK adds octave voices, SPREAD shifts the right channel, MIX sets the level.

**Modulation built in.** The looper pedal has an 8-switch DIP bank that routes the motion LFO or an envelope follower to any of its six knobs, and an input selector (the mix, sample A, sample B or a cross of both).

**Resampling.** BOUNCE keeps the last 1 to 8 seconds of the final output and writes them into slot A or B, looped at C3. Play, bounce, play on top.

**Preset workflow.** Browse by type and tags, search by name, tag or the names of the sounds inside. Save your own, mark favourites, save eight variants of any preset in one go.

**Random with a pool.** RND A + B and the dice pick from all sounds, or only from one of your own folders, a factory category or an instrument.

## Install

Download the installer or the zip from the latest [release](../../releases):

- **Windows**: run the installer, or copy `Rodeo.vst3` to `C:\Program Files\Common Files\VST3\`.
- **macOS**: run the `.pkg` (VST3 and AU), or copy the files by hand. The builds are not notarised: on first launch right-click and choose Open, or run `xattr -dr com.apple.quarantine <file>`.

If the sample pickers show a drop zone, click it and choose your sounds folder. See [Sounds](#sounds).

## Sounds

Rodeo reads sounds from a folder you choose; the audio files themselves are not part of this repository. Put WAV, AIF or FLAC files in it (sub-folders are fine) and the plugin picks them up within seconds. You can also drop files onto the plugin window or press **Add sounds**. Tools in `Tools/` sort a folder and generate the manifest (root notes, loop points, metadata) that the factory presets refer to. Only use sounds you made or that are royalty-free for your use.

## Manual

The full manual is in [MANUAL.md](MANUAL.md): every section, knob and switch, the pedals and FX catalogue, the preset workflow, MIDI learn and shortcuts.

## Build

Requirements: CMake, a C++17 compiler (Visual Studio 2022 or Build Tools on Windows, Xcode on macOS), Git. JUCE 8.0.15 is fetched automatically.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target HybridPolySynth_VST3 HybridPolySynth_Standalone

The VST3 ends up in `build/HybridPolySynth_artefacts/Release/VST3/Rodeo.vst3`.

No local toolchain? Push the repository to GitHub: `.github/workflows/build.yml` builds Windows (VST3, standalone, Inno Setup installer from `Installer/Rodeo.iss`) and macOS (universal arm64 + x86_64: VST3, AU, standalone, `.pkg` and zip), runs the DSP test (NaN and clipping checks, mono check, CPU budget) on both, and attaches the results as artifacts. Pushing a tag such as `v0.1.0` attaches the installers to a release.

Internal data folders keep the name `HybridPolySynth`, so libraries and settings from earlier versions keep working. Regenerate the factory presets with `python Tools/make_presets.py sounds/manifest.json`.

## Changelog

See [CHANGELOG.md](CHANGELOG.md).

## Licenses

Fonts (Sancreek, Manrope, JetBrains Mono) are used under the SIL Open Font License. JUCE is used under its own license terms; check them before you distribute binaries.
