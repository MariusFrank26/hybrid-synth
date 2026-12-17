# Rodeo manual

Rodeo is a sample-based hybrid synth. Two sample layers are blended, filtered, shaped by envelopes, played through three pedals and a five-slot FX rack. This manual follows the panel from top to bottom.

Contents: [Quick start](#quick-start) · [Header and presets](#header-and-presets) · [Sample](#sample) · [Filter and Amp](#filter-and-amp) · [LFO and wheels](#lfo-and-wheels) · [Displays](#displays) · [Morph pad](#morph-pad) · [Pedals](#pedals) · [Looper view](#looper-view) · [Arpeggiator](#arpeggiator) · [FX rack](#fx-rack) · [Master and keys](#master-and-keys) · [Your own sounds](#your-own-sounds) · [MIDI learn](#midi-learn) · [Shortcuts](#shortcuts-and-mouse) · [Tips](#tips)

---

## Quick start

1. Open Rodeo. If the sample pickers show a drop zone, click it and choose your sounds folder (or press Folder). Sounds load on demand, so memory stays low.
2. Pick a preset: click the name in the header, or press **Browse**.
3. Play. Drag the **Morph pad** left and right to fade between sample A and B, up and down to turn the FX rack up and down.
4. Press **RND A + B** to try new sound combinations. Press **Mutate** to nudge the current preset.

Everything is normalised 0 to 1 internally and every knob is automatable. Hover or drag a knob to see its value (frequency in Hz or kHz, tuning in semitones, the rest in percent).

---

## Header and presets

| Control | What it does |
| --- | --- |
| **Mutate** | Nudges the current preset: subtle, medium or wild. Go back to the original at any time, or save eight variants as user presets in one go. |
| **Preset name** | Shows the preset name with its type and tags. Click it to open the command palette. |
| **Arrows** | Previous and next preset. |
| **Star** | Mark a favourite. |
| **Browse** | Opens the preset drawer. |
| **Save** | Saves your own preset: name, type, tags (space separated). |

### Preset drawer

Slides in from the right. Click outside it or press **Esc** to close.

- Filter by **type** (Keys, Pad, Strings, Choir, Brass, Guitar, Winds, World, Pluck, Bell, Lead, Bass, Atmos, FX), by **tags** (they combine with AND), by **favourites**, or search. Search also matches the names of the sounds a preset uses.
- **Hover to hear** (switch in the drawer): rest the mouse on a preset for a moment and Rodeo loads it and plays a short C3. Leave without clicking and the previous preset comes back. Click to keep the one you hovered.

### Command palette

Press **Ctrl+K** (Windows) or **Cmd+K** (macOS), or click the preset name. Type to find presets by name, type or tag. It also offers actions: open the browser, save, mutate, Random A + B, Random FX, add sounds, choose folder, arp on/off, next and previous preset. Arrow keys move, Enter runs, Esc closes. Some hosts keep Ctrl/Cmd+K for themselves; the header click always works.

Factory presets are tuned for modern hip-hop, R&B and trap and ship with a clean FX chain. Names describe the sound: character, source instrument, role and layer B (for example `Slow Swell Synthex Pad` or `Lofi Wurli Keys + Water`), so search finds `swell`, `wurli` or `bass` directly. Tags include `Ambient`, `Special`, `Gritty`, `Lofi`, `Accent` and more. Your presets, favourites and settings are stored in `library.json` in the `HybridPolySynth` data folder (`%APPDATA%` on Windows, `~/Library/Application Support` on macOS). Presets refer to sounds by name, so adding sounds never breaks them.

---

## Sample

Two layers, **A** and **B**, play together on every note.

**Pickers.** Each shows the sound's waveform, instrument, category and length.
- Click a picker to choose from a menu (instrument, then category, then sound), use the arrows at the bottom to step, or scroll the mouse wheel.
- The **dice** in the corner picks a random sound for that layer. Right-click it for the random pool menu.
- Empty? The picker is a drop zone: click it to choose a sounds folder.

**Knobs**

| Knob | What it does |
| --- | --- |
| **Start** | Where playback starts inside the sound. |
| **Tune B** | Tunes layer B against A, in whole semitones, ±24. Good for fifths and octaves. |
| **Humanize** | A little random variation per note (pitch, start, level, filter), like round-robin samples. |

**Switches**

| Switch | What it does |
| --- | --- |
| **Keys** | Keyboard tracking. On: the sound follows the key. Off: it always plays at original pitch (good for drums and one-shots). |
| **Rev** | Plays the sample backwards. |
| **Loop** | Loops sustained sounds using the loop points of the sound. |

**Buttons**

- **RND A + B**: random sounds for both layers.
- **Pool dropdown** (next to it): limits the random pick to a group. **All sounds**, **My folders** (one entry per folder of your own sounds), **Categories**, or **Instruments**. The choice is remembered. It applies to RND A + B and to both dice. If the chosen group has fewer than two sounds, Rodeo falls back to all sounds.
- **Add sounds**: copies files into your library (see [Your own sounds](#your-own-sounds)).
- **Folder**: choose the sounds folder.

---

## Filter and Amp

**Filter.** A 4-pole ladder low-pass, with its own envelope.

| Knob | What it does |
| --- | --- |
| **Cutoff** | About 20 Hz to 20 kHz. |
| **Reso** | Resonance. |
| **Env amt** | How far the filter envelope opens the cutoff. |
| **KBD** | How much the cutoff follows the keyboard. |
| **Attack, Decay, Sustain, Release** | The filter envelope. |

**Amp.** **Attack, Decay, Sustain, Release** of the volume envelope.

---

## LFO and wheels

One LFO and a noise source feed the mod wheel.

| Control | What it does |
| --- | --- |
| **Rate** | LFO speed. |
| **Delay** | Fade-in time of the LFO after a note starts (up to a few seconds). |
| **LFO/Nse** | Blend between the LFO (left) and filtered noise (right) as the modulation source. |
| **Amount** | How strong the modulation is. |
| **Auto** | Adds a fixed amount of modulation, as if the wheel were held up. The effect plays without touching the wheel. |
| **Tri, Saw, Sqr** | LFO wave shapes. The small scope shows the shape and speed. |
| **Pitch, Filter** | Where the wheel modulation goes. |

The **pitch wheel** (left of the keys) bends the pitch. The **mod wheel** sets the modulation depth.

---

## Displays

- **Filter response** draws the filter curve live from Cutoff and Reso.
- **Envelopes** draws the amp (cream) and filter (rust) envelopes live from their knobs.

They are read-outs; turn the knobs to change them.

---

## Morph pad

A square XY pad.

- **Horizontal**: blend from layer A (left) to layer B (right).
- **Vertical**: wet macro for the whole FX rack. Bottom is dry, centre is the preset's own setting, top is wetter.
- Double-click resets to A, centre height.

Hard-played notes bring in a little more of B (see Velocity under [Master](#master-and-keys)).

---

## Pedals

Three pedals sit side by side: **Looper**, **Trem** and **Grain**. Each has the same controls:

| Control | What it does |
| --- | --- |
| **Six knobs** (four on Grain) | Named on the pedal. Hover a knob to read its value. |
| **Strips** | One or two segmented switches under the knobs. |
| **Footswitches** | Bypass (the LED shows it is on). The Looper has a second footswitch, Grab. |
| **Dice** | Randomise the pedal (tame settings) or reset it. |
| **DIP bank** (top edge, 8 switches) | Switches 1 to 6 route a modulation source to knob 1 to 6. Switch 7 flips polarity. Switch 8 chooses the source: **L** the motion LFO of the Trem pedal, **E** an envelope follower on the pedal's input. |
| **Input selector** | What the pedal listens to: **Mix** (the full sound), **A**, **B**, or **X** (A, clocked by B's playing dynamics). |

Each pedal's name plate and tag line sit on the top edge; the underline takes the pedal's colour.

### Looper (micro looper)

Always listening. Hit **Grab** to capture the last stretch of sound into a layer that loops at once.

| Control | What it does |
| --- | --- |
| **Layers** | How many of the last three grabs you hear (1 to 3). |
| **Stable** | Tape stability. Lower values age the loop: slow wow, flutter, duller top, lo-fi crunch. |
| **Length** | How much sound a grab takes (about 0.25 to 3.6 seconds) when the length strip is on Free. |
| **Fade** | How much quieter each older layer is. |
| **Spread** | Delays the right channel against the left for width. |
| **Mix** | Level of the loop in the output. |
| **Speed strip** | 1/2, 1x, 2x or Rev playback. |
| **Length strip** | Free, or 2, 4 or 8 beats at the host tempo. |
| **Grab** (footswitch) | Capture. The first grab sets the loop length; further grabs overdub new layers. |

Its input is chosen by the input selector. Every Looper knob is automatable.

### Trem (tremolo and motion LFO)

| Control | What it does |
| --- | --- |
| **Rate, Depth** | Speed (about 0.4 to 14 Hz) and amount of the tremolo. |
| **Spread** | Offsets the right channel's cycle against the left for a stereo tremolo. |
| **Shape** | Sharpens the wave into short pulses. |
| **Motion** | Sends the Trem LFO to the FX rack. The strip chooses where: **Mix** (wet amount of every slot), **Pitch**, or **Tone**. |
| **Sync** | From about 10% up, the rate locks to the host tempo, from 1/1 down to 1/16 as the knob rises. |
| **Wave strip** | Sine, Tri or Sq. |
| **Pan** (toggle) | Switches the tremolo to auto-pan. |

The Trem's LFO is the **L** source for the DIP banks of all three pedals.

### Grain (granular)

**Size**, **Density**, **Scatter**, **Mix**. The strip chooses the grain pitch (-Oct, Uni, 5th, +Oct) and direction (Fwd, Rev, Rand). The **Freeze** toggle holds the current sound as a cloud.

### Bounce (resampling)

The three small buttons above the pedals take the last 1, 2, 4 or 8 seconds of the final output and write them into sample **A** or **B**, looped, at root C3, and select that slot. Rodeo always listens to its own output, so you can play, press Bounce, and play on top. Bounced audio is saved with your project (not with presets).

---

## Looper view

The bar under the pedals belongs to the Looper.

**Left: state.** A dot and a word: *Listening* (nothing grabbed yet), *Loop* (with its length in seconds and the number of layers), or *Bypassed*. **Clear** empties the loop.

**Middle: the picture.**

- *Listening*: a scrolling history of the last four seconds, newest at the right. The bright part with the rust edge is the **grab window**: exactly what the next Grab would capture. Move **Length** and the window grows and shrinks.
- *Loop*: the grabbed loop with up to three layers stacked (newest in cream, older in sand and rust), left channel up, right channel down, with a moving playhead. Reverse playback runs the playhead backwards.
- Every Looper knob changes the picture while you turn it:

| Knob | In the picture |
| --- | --- |
| **Layers** | Layers you hear are drawn solid, the rest fade to ghosts. |
| **Fade** | Older layers get smaller. |
| **Stable** | The trace gets smoothed, then stepped (crunch), then wobbles (wow). |
| **Length** | A rust bar marks the length of the next grab against the current loop. |
| **Spread** | The lower (right) channel slides sideways against the upper one. |
| **Mix** | Overall height and brightness. |

**Right: six chips**, one per knob, with the value in plain units (layers, percent, seconds or beats, dB per layer, milliseconds, percent). The chip of the knob you move lights up.

Bypass dims the picture. The view reads the Looper only; it has no controls of its own except Clear.

---

## Arpeggiator

A global arpeggiator. Presets never change it, and it is saved with the project.

| Control | What it does |
| --- | --- |
| **Arp on** | Switches it on. |
| **Hold** | Keeps the notes after you let go. |
| **Mode** | Up, Down, U/D, Rnd, Ord (played order) or Chord. |
| **Rate** | 1/4, 1/8, 1/8T, 1/16, 1/16T or 1/32. |
| **Oct** | One to four octaves. |
| **Gate** | Note length. |
| **Swing** | Shuffle. |
| **Steps** | Eight pads: lit plays, dark is a rest. The playing step is highlighted. |

When the host transport runs, the arpeggiator locks to the host grid and follows tempo changes and loops. Without it, it free-runs at the host tempo.

---

## FX rack

Five slots in series, left to right. Each slot is a brushed-metal unit.

- Click the **name** to choose the effect for that slot.
- The **switch** at the top left turns it on or off.
- **Drag a name onto another slot** to swap the two.
- **RND FX** (top right) builds a tame random chain; the dice menu next to it can also randomise all slots or one.
- The **Morph pad's vertical axis** scales the wet amount of the whole rack. The Trem's **Motion** can modulate mix, pitch or tone of every slot.

Catalogue (16 effects; Looper, Trem and Grain live on the pedals):

| Group | Effects |
| --- | --- |
| Time | **Drift** (tape delay), **Shift** (pitch echo), **Reverse** (reverse echo), **Scan** (echo with taps scanned by the playing dynamics), **Stretch** (clocked micro-loops of the live sound) |
| Dirt | **Tape** (lo-fi cassette: wow, flutter, age, saturation, hiss), **Vinyl** (crackle, noise, warp, age), **Crush** (bit crusher), **Drive** (overdrive, fuzz, distortion, fold), **Pump** (tempo-synced sidechain-style ducking, no input needed) |
| Mod | **Chorus** (chorus, vibe, flanger, ensemble), **Phaser** (4, 6 or 8 stages), **Filter** (auto filter with envelope and LFO) |
| Space | **Verb** (shimmer reverb: room, plate, hall, cloud), **Comp** (compressor), **Width** (stereo width, low mono, mono-safe widener, mono check) |

Each effect has four or six knobs and one or two strips, named on the unit. Shift has a Ramp toggle, Stretch a Freeze footswitch and Scan a Hold footswitch.

---

## Master and keys

The **Master** block sits left of the keys.

| Knob | What it does |
| --- | --- |
| **Volume** | Output level. |
| **Tune** | Master tuning in whole semitones, ±12. Fine tuning snaps to the centre. |
| **Glide** | Portamento between notes. |
| **Drift** | Slow analog-style pitch drift. |
| **Drive** | Warm saturation of the whole sound. |
| **Velocity** | How strongly velocity matters: harder hits open the filter and bring in more of layer B. |
| **Level** | Level of the sample layers before the filter and effects. |

The on-screen **keyboard** plays notes with the mouse; MIDI keys light up on it too. The two **wheels** are Pitch and Mod.

---

## Your own sounds

Three ways, all kept in the sounds folder:

1. **Add sounds** (Sample section): choose WAV, AIF or FLAC files; they are copied into `sounds/User/` and the first one is loaded into layer A.
2. **Drop files** onto the plugin window.
3. **Copy files** into the sounds folder yourself (sub-folders are fine). Rodeo notices them within a few seconds.

On load, Rodeo cuts leading silence (with a short fade-in) and brings every sound to a common peak. The root note is read from the file name if it contains one (`Pad_A2`, `pluck C#3`; C3 is middle C), otherwise it is assumed to be C3 and shown with a question mark. New sounds are appended after the factory sounds, so saved presets and projects keep pointing at the same sounds.

**Random from one folder.** Make a folder, say `Oneshots`, inside your sounds folder, put sounds in it, then open the **Pool dropdown** next to RND A + B and choose it under **My folders**. From then on both dice and RND A + B only pick from that folder.

---

## MIDI learn

Right-click any knob, then move a controller on your keyboard. The mapping is saved with the plugin state. Right-click the knob again to clear it.

---

## Shortcuts and mouse

| Action | How |
| --- | --- |
| Command palette | Ctrl/Cmd+K, or click the preset name |
| Close drawer or palette | Esc, or click outside |
| Preview a preset | Hover it in the drawer |
| Step a sound | Arrows under a picker, or mouse wheel over it |
| Random pool | Pool dropdown, or right-click a dice |
| Swap FX slots | Drag a slot name onto another slot |
| Reset the Morph pad | Double-click |
| MIDI learn | Right-click a knob |
| Read a value | Hover or drag a knob |

---

## Tips

- **Thick keys**: A = a piano, B = a soft pad tuned up a fifth (Tune B +7), Morph at about 25%.
- **Textures from nothing**: Looper on, play a chord, Grab, play another chord, Grab. Lower **Stable** for tape wobble, raise **Spread** for width. Watch the Looper view to see what each knob does.
- **Make a new sound from the old one**: Bounce the output into slot A, then change the filter, FX and Morph around it.
- **Smooth movement**: set the Trem's second strip to Mix and raise the **Motion** knob; the LFO then breathes the wet amount of every FX slot.
- **Quiet is fine**: most presets keep Trem and Grain gentle; full-on settings are in `Ambient` and `Special` presets.
