#pragma once
#include <cstdint>

// Catalogue of the pedals that can sit in any of the three slots.
// Each slot has: type, on, 6 knobs (k1..k6), 2 choice strips (c1,c2), 1 toggle (t).
namespace hps
{
struct PedalDef
{
    const char* name;
    const char* tag;
    int doodle;
    uint32_t body, print, tick;
    int nKnobs;                     // 4 or 6 (the first n of k1..k6 are used)
    const char* knob[6];
    const char* s1;                 // "A|B|C" or nullptr
    const char* s2;
    const char* tog;                // toggle label or nullptr
    float k[6];                     // defaults
    int c1, c2;
    const char* group;
    const char* fz = nullptr;       // label of the 2nd footswitch (grab / freeze / hold) or nullptr
};

inline const PedalDef kPedals[] = {
    // 0
    { "DRIFT",   "TAPE DELAY",       0,  0xff2f7f7a, 0xfffaf6ec, 0xfff3d9b0, 4, { "TIME", "REPEAT", "WOBBLE", "MIX" },
      "Sine|Tri|Rand", "Cut|Trail|Frz", nullptr, { .45f, .4f, .3f, .3f, 0, 0 }, 0, 1, "TIME" },
    // 1
    { "GRAIN",   "GRANULAR",         1,  0xff6b4a63, 0xfffaf6ec, 0xfff3d9b0, 4, { "SIZE", "DENSITY", "SCATTER", "MIX" },
      "-Oct|Uni|5th|+Oct", "Fwd|Rev|Rand", "FREEZE", { .5f, .5f, .4f, .4f, 0, 0 }, 1, 0, "TIME" },
    // 2
    { "SHIFT",   "PITCH ECHO",       2,  0xffa87c2a, 0xfffaf6ec, 0xfff3d9b0, 6, { "PITCH", "ECHO", "REPEAT", "GLIDE", "RAMP", "MIX" },
      "-Oct|5th|+Oct", "Up|Both|Dn", "RAMP", { .5f, .3f, 0.f, .2f, .4f, .4f }, 1, 0, "TIME" },
    // 3
    { "REVERSE", "REVERSE ECHO",     10, 0xff8a6a45, 0xfffaf6ec, 0xfff3d9b0, 4, { "TIME", "REPEAT", "SMOOTH", "MIX" },
      "1x|1/2|2x", nullptr, nullptr, { .45f, .35f, .5f, .45f, 0, 0 }, 0, 0, "TIME" },
    // 4
    { "TAPE",    "LO-FI CASSETTE",   3,  0xff9b4a2f, 0xfffaf6ec, 0xfff3d9b0, 6, { "WOW", "FLUTTER", "AGE", "SAT", "HISS", "MIX" },
      "Cass|Reel|VHS", "Clean|Some|Lots", nullptr, { .35f, .3f, .4f, .3f, .15f, .9f }, 0, 1, "DIRT" },
    // 5
    { "VINYL",   "DUST & WARP",      13, 0xff7a5a3a, 0xfffaf6ec, 0xfff3d9b0, 4, { "CRACKLE", "NOISE", "WARP", "AGE" },
      "33|45|78", nullptr, nullptr, { .4f, .25f, .25f, .5f, 0, 0 }, 0, 0, "DIRT" },
    // 6
    { "CRUSH",   "BIT CRUSHER",      8,  0xff6b7a3a, 0xfffaf6ec, 0xfff3d9b0, 4, { "BITS", "RATE", "JITTER", "MIX" },
      "Hold|Lerp", nullptr, nullptr, { .55f, .55f, .1f, .6f, 0, 0 }, 0, 0, "DIRT" },
    // 7
    { "DRIVE",   "OVERDRIVE / FUZZ", 7,  0xff2a2522, 0xfffaf6ec, 0xfff3d9b0, 4, { "GAIN", "TONE", "LEVEL", "MIX" },
      "OD|Fuzz|Dist|Fold", nullptr, nullptr, { .4f, .55f, .5f, 1.f, 0, 0 }, 0, 0, "DIRT" },
    // 8
    { "CHORUS",  "CHORUS / ENSEMBLE", 4, 0xff3b4468, 0xfffaf6ec, 0xfff3d9b0, 4, { "RATE", "DEPTH", "MIX", "FDBK" },
      "Chor|Vibe|Flange|Ens", nullptr, nullptr, { .3f, .5f, .5f, .3f, 0, 0 }, 0, 0, "MOD" },
    // 9
    { "PHASER",  "PHASER",           5,  0xff9a4a5a, 0xfffaf6ec, 0xfff3d9b0, 4, { "RATE", "DEPTH", "FDBK", "MIX" },
      "4|6|8", nullptr, nullptr, { .3f, .6f, .4f, .6f, 0, 0 }, 1, 0, "MOD" },
    // 10  tremolo + the motion LFO (sends its LFO to the FX section)
    { "TREM",    "TREMOLO + MOTION LFO", 6, 0xff5f7f69, 0xfffaf6ec, 0xfff3d9b0, 6, { "RATE", "DEPTH", "SPREAD", "SHAPE", "MOTION", "SYNC" },
      "Sine|Tri|Sq", "Mix|Pitch|Tone", "PAN", { .4f, 0.f, .5f, .3f, 0.f, 0.f }, 0, 0, "MOD" },
    // 11
    { "FILTER",  "AUTO FILTER",      11, 0xff8f3a2a, 0xfffaf6ec, 0xfff3d9b0, 4, { "FREQ", "RES", "ENV", "LFO" },
      "LP|BP|HP", "Env|LFO|Both", nullptr, { .45f, .4f, .5f, .3f, 0, 0 }, 0, 2, "MOD" },
    // 12
    { "COMP",    "COMPRESSOR",       12, 0xff4d6575, 0xfffaf6ec, 0xfff3d9b0, 4, { "SQUASH", "ATTACK", "RELEASE", "MIX" },
      "2:1|4:1|8:1|Lim", nullptr, nullptr, { .5f, .3f, .4f, 1.f, 0, 0 }, 1, 0, "SPACE" },
    // 13
    { "VERB",    "SHIMMER REVERB",   9,  0xff363b63, 0xfffaf6ec, 0xfff3d9b0, 6, { "SIZE", "DECAY", "DAMP", "SHIMMER", "PREDLY", "MIX" },
      "Room|Plate|Hall|Cloud", nullptr, nullptr, { .5f, .5f, .5f, .15f, .15f, .35f }, 2, 0, "SPACE" },
    // 14  looper: GRAB starts a take, GRAB again stops it (up to 24 s); more takes overdub layers
    { "LOOPER",  "MICRO LOOPER",     14, 0xff2a2522, 0xfffaf6ec, 0xfff3d9b0, 6, { "LAYERS", "STABLE", "MAX TIME", "FADE", "SPREAD", "MIX" },
      "1/2|1x|2x|Rev", "Free|2b|4b|8b", nullptr, { .35f, .7f, .55f, .2f, .3f, .6f }, 1, 0, "TIME", "GRAB" },
    // 15  clocked stretch: micro-loops of the live buffer with its own clock
    { "STRETCH", "CLOCK STRETCH",    15, 0xff8a6a22, 0xfffaf6ec, 0xfff3d9b0, 6, { "RATE", "SIZE", "SPREAD", "SMEAR", "FDBK", "MIX" },
      "Fwd|Rev|Alt", "Free|1/8|1/4|1/2", nullptr, { .5f, .45f, .35f, .4f, .25f, .5f }, 0, 0, "TIME", "FREEZE" },
    // 16  tape echo whose taps are scanned by the playing dynamics
    { "SCAN",    "SCAN ECHO",        16, 0xff2f5a45, 0xfffaf6ec, 0xfff3d9b0, 6, { "TIME", "SCAN", "TAPS", "REPEAT", "DARK", "MIX" },
      "Even|Dotted|Trip", "Env|LFO|Both", nullptr, { .45f, .4f, .6f, .4f, .4f, .4f }, 0, 0, "TIME", "HOLD" },
    // 17  tempo-synced sidechain-style ducking (no input needed)
    { "PUMP",    "SIDECHAIN PUMP",   12, 0xff7a3a2a, 0xfffaf6ec, 0xfff3d9b0, 4, { "DEPTH", "ATTACK", "RELEASE", "MIX" },
      "1/4|1/8|1/2|1 bar", nullptr, nullptr, { .55f, .15f, .45f, 1.f, 0, 0 }, 0, 0, "DIRT" },
    // 18  stereo width with mono-bass and a mono-safe widener
    { "WIDTH",   "STEREO WIDTH",     9,  0xff3a5a6a, 0xfffaf6ec, 0xfff3d9b0, 4, { "WIDTH", "LOW MONO", "HAAS", "MIX" },
      "Stereo|Mono", nullptr, nullptr, { .5f, .3f, .25f, 1.f, 0, 0 }, 0, 0, "SPACE" },
};
// the looper is the only pedal (own tab) - everything else, Trem and Grain included, is an effect of the FX section
constexpr int kPedalLooper = 14, kPedalTrem = 10, kPedalGrain = 1;
constexpr int kNumFixed = 1;
constexpr int kFixedPedal[kNumFixed] = { kPedalLooper };
inline bool isFxType(int t) { return t != kPedalLooper; }
constexpr int kNumPedals = (int) (sizeof(kPedals) / sizeof(kPedals[0]));
} // namespace hps
