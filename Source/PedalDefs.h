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
    { "DRIFT",   "TAPE DELAY",       0,  0xff14a89c, 0xfffaf6ec, 0xfff6f4ef, 4, { "TIME", "REPEAT", "WOBBLE", "MIX" },
      "Sine|Tri|Rand", "Cut|Trail|Frz", nullptr, { .45f, .4f, .3f, .3f, 0, 0 }, 0, 1, "TIME" },
    // 1
    { "GRAIN",   "GRANULAR",         1,  0xff8a5cf0, 0xfffaf6ec, 0xfff6f4ef, 4, { "SIZE", "DENSITY", "SCATTER", "MIX" },
      "-Oct|Uni|5th|+Oct", "Fwd|Rev|Rand", "FREEZE", { .5f, .5f, .4f, .4f, 0, 0 }, 1, 0, "TIME" },
    // 2
    { "SHIFT",   "PITCH ECHO",       2,  0xfff3b82d, 0xff1a1410, 0xff111111, 6, { "PITCH", "ECHO", "REPEAT", "GLIDE", "RAMP", "MIX" },
      "-Oct|5th|+Oct", "Up|Both|Dn", "RAMP", { .5f, .3f, 0.f, .2f, .4f, .4f }, 2, 0, "TIME" },
    // 3
    { "REVERSE", "REVERSE ECHO",     10, 0xffe9dfc8, 0xff241b14, 0xff111111, 4, { "TIME", "REPEAT", "SMOOTH", "MIX" },
      "1x|1/2|2x", nullptr, nullptr, { .45f, .35f, .5f, .45f, 0, 0 }, 0, 0, "TIME" },
    // 4
    { "TAPE",    "LO-FI CASSETTE",   3,  0xffe4572e, 0xfffaf0e0, 0xfff6f4ef, 6, { "WOW", "FLUTTER", "AGE", "SAT", "HISS", "MIX" },
      "Cass|Reel|VHS", "Clean|Some|Lots", nullptr, { .35f, .3f, .4f, .3f, .15f, .9f }, 0, 1, "DIRT" },
    // 5
    { "VINYL",   "DUST & WARP",      13, 0xff9a6b3b, 0xfff3e6c8, 0xfff3e6c8, 4, { "CRACKLE", "NOISE", "WARP", "AGE" },
      "33|45|78", nullptr, nullptr, { .4f, .25f, .25f, .5f, 0, 0 }, 0, 0, "DIRT" },
    // 6
    { "CRUSH",   "BIT CRUSHER",      8,  0xffb6d63a, 0xff1b2208, 0xff111111, 4, { "BITS", "RATE", "JITTER", "MIX" },
      "Hold|Lerp", nullptr, nullptr, { .55f, .55f, .1f, .6f, 0, 0 }, 0, 0, "DIRT" },
    // 7
    { "DRIVE",   "OVERDRIVE / FUZZ", 7,  0xff2b2b30, 0xfff3c14b, 0xfff3c14b, 4, { "GAIN", "TONE", "LEVEL", "MIX" },
      "OD|Fuzz|Dist|Fold", nullptr, nullptr, { .4f, .55f, .5f, 1.f, 0, 0 }, 0, 0, "DIRT" },
    // 8
    { "CHORUS",  "CHORUS / ENSEMBLE", 4, 0xff3d6fd8, 0xfffaf6ec, 0xfff6f4ef, 4, { "RATE", "DEPTH", "MIX", "FDBK" },
      "Chor|Vibe|Flange|Ens", nullptr, nullptr, { .3f, .5f, .5f, .3f, 0, 0 }, 0, 0, "MOD" },
    // 9
    { "PHASER",  "PHASER",           5,  0xffd23c8a, 0xfffaf6ec, 0xfff6f4ef, 4, { "RATE", "DEPTH", "FDBK", "MIX" },
      "4|6|8", nullptr, nullptr, { .3f, .6f, .4f, .6f, 0, 0 }, 1, 0, "MOD" },
    // 10  tremolo + the motion LFO (sends its LFO to the FX section)
    { "TREM",    "TREMOLO + MOTION LFO", 6, 0xff49b86b, 0xff10230f, 0xff111111, 6, { "RATE", "DEPTH", "SPREAD", "SHAPE", "MOTION", "SYNC" },
      "Sine|Tri|Sq", "Mix|Pitch|Tone", "PAN", { .4f, 0.f, .5f, .3f, 0.f, 0.f }, 0, 0, "MOD" },
    // 11
    { "FILTER",  "AUTO FILTER",      11, 0xff8e2f4a, 0xfffaf6ec, 0xfff6f4ef, 4, { "FREQ", "RES", "ENV", "LFO" },
      "LP|BP|HP", "Env|LFO|Both", nullptr, { .45f, .4f, .5f, .3f, 0, 0 }, 0, 2, "MOD" },
    // 12
    { "COMP",    "COMPRESSOR",       12, 0xff6f8f9c, 0xfffaf6ec, 0xfff6f4ef, 4, { "SQUASH", "ATTACK", "RELEASE", "MIX" },
      "2:1|4:1|8:1|Lim", nullptr, nullptr, { .5f, .3f, .4f, 1.f, 0, 0 }, 1, 0, "SPACE" },
    // 13
    { "VERB",    "SHIMMER REVERB",   9,  0xff3a3f9a, 0xfffaf6ec, 0xfff6f4ef, 6, { "SIZE", "DECAY", "DAMP", "SHIMMER", "PREDLY", "MIX" },
      "Room|Plate|Hall|Cloud", nullptr, nullptr, { .5f, .5f, .5f, .15f, .15f, .35f }, 2, 0, "SPACE" },
    // 14  always-listening looper: GRAB snaps the last bars into a layer
    { "LOOPER",  "MICRO LOOPER",     14, 0xff2a2d34, 0xffff8a3d, 0xffff8a3d, 6, { "LAYERS", "STABLE", "LENGTH", "FADE", "SPREAD", "MIX" },
      "1/2|1x|2x|Rev", "Free|2b|4b|8b", nullptr, { .35f, .7f, .5f, .2f, .3f, .6f }, 1, 0, "TIME", "GRAB" },
    // 15  clocked stretch: micro-loops of the live buffer with its own clock
    { "STRETCH", "CLOCK STRETCH",    15, 0xffd9a441, 0xff241a08, 0xff111111, 6, { "RATE", "SIZE", "SPREAD", "SMEAR", "FDBK", "MIX" },
      "Fwd|Rev|Alt", "Free|1/8|1/4|1/2", nullptr, { .5f, .45f, .35f, .4f, .25f, .5f }, 0, 0, "TIME", "FREEZE" },
    // 16  tape echo whose taps are scanned by the playing dynamics
    { "SCAN",    "SCAN ECHO",        16, 0xff1f5a3c, 0xfff6f1e0, 0xfff6f4ef, 6, { "TIME", "SCAN", "TAPS", "REPEAT", "DARK", "MIX" },
      "Even|Dotted|Trip", "Env|LFO|Both", nullptr, { .45f, .4f, .6f, .4f, .4f, .4f }, 0, 0, "TIME", "HOLD" },
};
// fixed pedals (own panel) - everything else is an effect of the FX section
constexpr int kPedalLooper = 14, kPedalTrem = 10, kPedalGrain = 1;
constexpr int kFixedPedal[3] = { kPedalLooper, kPedalTrem, kPedalGrain };
inline bool isFxType(int t) { return t != kPedalLooper && t != kPedalTrem && t != kPedalGrain; }
constexpr int kNumPedals = (int) (sizeof(kPedals) / sizeof(kPedals[0]));
} // namespace hps
