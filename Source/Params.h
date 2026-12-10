#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <deque>
#include <string>
#include "PedalDefs.h"

namespace hps
{
enum Kind { kFloat, kBool, kChoice };

struct PDef
{
    const char* id;
    const char* name;
    Kind kind;
    float def;            // float 0..1, bool 0/1, choice index
    const char* choices;  // "A|B|C" for choice params
};

// Every knob, switch and selector of the panel. All float params are normalised 0..1.
inline const std::vector<PDef>& paramDefs()
{
    static const std::vector<PDef> d = [] {
    std::vector<PDef> v = {
        // Poly-Mod
        { "pm_env", "Poly-Mod Filter Env", kFloat, 0.f, nullptr },
        { "pm_osc", "Poly-Mod Osc 2", kFloat, 0.f, nullptr },
        { "pm_f1", "Poly-Mod Freq 1", kBool, 0.f, nullptr },
        { "pm_f2", "Poly-Mod Freq 2", kBool, 0.f, nullptr },
        { "pm_p1", "Poly-Mod PW 1", kBool, 0.f, nullptr },
        { "pm_p2", "Poly-Mod PW 2", kBool, 0.f, nullptr },
        { "pm_filt", "Poly-Mod Filter", kBool, 1.f, nullptr },
        // Oscillator 1
        { "o1_freq", "Osc 1 Freq", kFloat, 0.5f, nullptr },
        { "o1_pw", "Osc 1 PW", kFloat, 0.5f, nullptr },
        { "o1_saw", "Osc 1 Saw", kBool, 1.f, nullptr },
        { "o1_pulse", "Osc 1 Pulse", kBool, 0.f, nullptr },
        { "o1_sync", "Osc 1 Sync", kBool, 0.f, nullptr },
        // Oscillator 2
        { "o2_freq", "Osc 2 Freq", kFloat, 0.5f, nullptr },
        { "o2_fine", "Osc 2 Fine", kFloat, 0.53f, nullptr },
        { "o2_pw", "Osc 2 PW", kFloat, 0.5f, nullptr },
        { "o2_saw", "Osc 2 Saw", kBool, 1.f, nullptr },
        { "o2_tri", "Osc 2 Tri", kBool, 0.f, nullptr },
        { "o2_pulse", "Osc 2 Pulse", kBool, 0.f, nullptr },
        { "o2_lo", "Osc 2 Lo Freq", kBool, 0.f, nullptr },
        { "o2_kbd", "Osc 2 Kbd", kBool, 1.f, nullptr },
        // Mixer
        { "mx_o1", "Mixer Osc 1", kFloat, 0.8f, nullptr },
        { "mx_o2", "Mixer Osc 2", kFloat, 0.6f, nullptr },
        { "mx_noise", "Mixer Noise", kFloat, 0.f, nullptr },
        // Filter
        { "f_cut", "Filter Cutoff", kFloat, 0.6f, nullptr },
        { "f_res", "Filter Reso", kFloat, 0.15f, nullptr },
        { "f_env", "Filter Env Amt", kFloat, 0.3f, nullptr },
        { "f_kbd", "Filter Kbd", kFloat, 0.5f, nullptr },
        { "f_a", "Filter Attack", kFloat, 0.02f, nullptr },
        { "f_d", "Filter Decay", kFloat, 0.4f, nullptr },
        { "f_s", "Filter Sustain", kFloat, 0.3f, nullptr },
        { "f_r", "Filter Release", kFloat, 0.3f, nullptr },
        // Amplifier
        { "a_a", "Amp Attack", kFloat, 0.02f, nullptr },
        { "a_d", "Amp Decay", kFloat, 0.4f, nullptr },
        { "a_s", "Amp Sustain", kFloat, 0.8f, nullptr },
        { "a_r", "Amp Release", kFloat, 0.3f, nullptr },
        // LFO
        { "l_rate", "LFO Rate", kFloat, 0.3f, nullptr },
        { "l_delay", "LFO Delay", kFloat, 0.f, nullptr },
        { "l_tri", "LFO Tri", kBool, 1.f, nullptr },
        { "l_saw", "LFO Saw", kBool, 0.f, nullptr },
        { "l_sq", "LFO Square", kBool, 0.f, nullptr },
        // Wheel-Mod
        { "w_mix", "Wheel-Mod Mix", kFloat, 0.f, nullptr },
        { "w_amt", "Wheel-Mod Amount", kFloat, 0.3f, nullptr },
        { "w_f1", "Wheel-Mod Freq 1", kBool, 1.f, nullptr },
        { "w_f2", "Wheel-Mod Freq 2", kBool, 1.f, nullptr },
        { "w_p1", "Wheel-Mod PW 1", kBool, 0.f, nullptr },
        { "w_p2", "Wheel-Mod PW 2", kBool, 0.f, nullptr },
        { "w_filt", "Wheel-Mod Filter", kBool, 0.f, nullptr },
        { "w_auto", "Wheel-Mod Auto", kFloat, 0.f, nullptr },
        // Sample layers (A/B morph, XY pad)
        { "s_a", "Sample A", kFloat, 0.f, nullptr },
        { "s_b", "Sample B", kFloat, 0.f, nullptr },
        { "s_lvl", "Sample Level", kFloat, 0.f, nullptr },
        { "s_morph", "Sample Morph A-B", kFloat, 0.f, nullptr },
        { "s_y", "Sample XY FX", kFloat, 0.5f, nullptr },
        { "s_start", "Sample Start", kFloat, 0.f, nullptr },
        { "s_tune", "Sample B Tune", kFloat, 0.5f, nullptr },
        { "s_kbd", "Sample Keytrack", kBool, 1.f, nullptr },
        { "s_rev", "Sample Reverse", kBool, 0.f, nullptr },
        { "s_loop", "Sample Loop", kBool, 1.f, nullptr },
        // Master
        { "m_vol", "Master Volume", kFloat, 0.7f, nullptr },
        { "m_tune", "Master Tune", kFloat, 0.5f, nullptr },
        { "m_glide", "Master Glide", kFloat, 0.f, nullptr },
        { "m_drift", "Analog Drift", kFloat, 0.2f, nullptr },
        { "m_drive", "Drive", kFloat, 0.f, nullptr },
        { "m_velo", "Velocity Response", kFloat, 0.4f, nullptr },
        { "s_var", "Humanize", kFloat, 0.25f, nullptr },
        // Arpeggiator (global: presets do not touch it)
        { "arp_on", "Arp On", kBool, 0.f, nullptr },
        { "arp_hold", "Arp Hold", kBool, 0.f, nullptr },
        { "arp_mode", "Arp Mode", kChoice, 0.f, "Up|Down|Up/Down|Random|Played|Chord" },
        { "arp_rate", "Arp Rate", kChoice, 3.f, "1/4|1/8|1/8T|1/16|1/16T|1/32" },
        { "arp_oct", "Arp Octaves", kChoice, 0.f, "1|2|3|4" },
        { "arp_gate", "Arp Gate", kFloat, 0.55f, nullptr },
        { "arp_swing", "Arp Swing", kFloat, 0.f, nullptr },
        { "bn_len", "Bounce Length", kChoice, 2.f, "1 s|2 s|4 s|8 s" },
        { "arp_s1", "Arp Step 1", kBool, 1.f, nullptr }, { "arp_s2", "Arp Step 2", kBool, 1.f, nullptr },
        { "arp_s3", "Arp Step 3", kBool, 1.f, nullptr }, { "arp_s4", "Arp Step 4", kBool, 1.f, nullptr },
        { "arp_s5", "Arp Step 5", kBool, 1.f, nullptr }, { "arp_s6", "Arp Step 6", kBool, 1.f, nullptr },
        { "arp_s7", "Arp Step 7", kBool, 1.f, nullptr }, { "arp_s8", "Arp Step 8", kBool, 1.f, nullptr },
    };
    // three pedal slots: type + on + 6 knobs + 2 strips + 1 toggle
    static std::deque<std::string> keep;
    static const std::string types = [] { std::string t; for (int i = 0; i < kNumPedals; ++i) { if (i) t += "|"; t += kPedals[i].name; } return t; }();
    auto add = [&](const std::string& id, const std::string& nm, Kind k, float def, const char* ch) {
        keep.push_back(id); const char* i1 = keep.back().c_str();
        keep.push_back(nm); const char* n1 = keep.back().c_str();
        v.push_back({ i1, n1, k, def, ch });
    };
    for (int n = 1; n <= 3; ++n)
    {
        const std::string pre = "p" + std::to_string(n) + "_", nm = "Pedal " + std::to_string(n) + " ";
        add(pre + "on", nm + "On", kBool, 0.f, nullptr);
        for (int k = 1; k <= 6; ++k) add(pre + "k" + std::to_string(k), nm + "Knob " + std::to_string(k), kFloat, 0.5f, nullptr);
        add(pre + "c1", nm + "Switch 1", kChoice, 0.f, "1|2|3|4");
        add(pre + "c2", nm + "Switch 2", kChoice, 0.f, "1|2|3|4");
        add(pre + "t", nm + "Toggle", kBool, 0.f, nullptr);
        add(pre + "in", nm + "Input", kChoice, 0.f, "Mix|A|B|Cross");
        add(pre + "fz", nm + "Footswitch 2", kBool, 0.f, nullptr);
        for (int d = 1; d <= 8; ++d) add(pre + "d" + std::to_string(d), nm + "DIP " + std::to_string(d), kBool, 0.f, nullptr);
    }
    // FX section: five slots, each holds any effect of the catalogue (the three pedals are not part of it)
    for (int n = 1; n <= 5; ++n)
    {
        const std::string pre = "x" + std::to_string(n) + "_", nm = "FX " + std::to_string(n) + " ";
        static const int defType[5] = { 7, 8, 4, 12, 13 };
        add(pre + "type", nm + "Type", kChoice, (float) defType[n - 1], types.c_str());
        add(pre + "on", nm + "On", kBool, 0.f, nullptr);
        for (int k = 1; k <= 6; ++k) add(pre + "k" + std::to_string(k), nm + "Knob " + std::to_string(k), kFloat, 0.5f, nullptr);
        add(pre + "c1", nm + "Switch 1", kChoice, 0.f, "1|2|3|4");
        add(pre + "c2", nm + "Switch 2", kChoice, 0.f, "1|2|3|4");
        add(pre + "t", nm + "Toggle", kBool, 0.f, nullptr);
        add(pre + "fz", nm + "Freeze", kBool, 0.f, nullptr);
    }
    return v;
    }();
    return d;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& p : paramDefs())
    {
        juce::ParameterID pid { p.id, 1 };
        switch (p.kind)
        {
            case kFloat:
                layout.add(std::make_unique<juce::AudioParameterFloat>(
                    pid, p.name, juce::NormalisableRange<float>(0.f, 1.f, 0.f), p.def));
                break;
            case kBool:
                layout.add(std::make_unique<juce::AudioParameterBool>(pid, p.name, p.def > 0.5f));
                break;
            case kChoice:
                layout.add(std::make_unique<juce::AudioParameterChoice>(
                    pid, p.name, juce::StringArray::fromTokens(p.choices, "|", ""), (int) p.def));
                break;
        }
    }
    return layout;
}

// parameters that a program (preset) does not touch
inline bool isGlobalParam(const juce::String& id)
{
    return id == "m_vol" || id.startsWith("arp_") || id.startsWith("bn_");
}
} // namespace hps

#define HPS_SLOT(X, n) X(p##n##_on) X(p##n##_k1) X(p##n##_k2) X(p##n##_k3) X(p##n##_k4) X(p##n##_k5) X(p##n##_k6) X(p##n##_c1) X(p##n##_c2) X(p##n##_t) X(p##n##_in) X(p##n##_fz) X(p##n##_d1) X(p##n##_d2) X(p##n##_d3) X(p##n##_d4) X(p##n##_d5) X(p##n##_d6) X(p##n##_d7) X(p##n##_d8)
#define HPS_FXSLOT(X, n) X(x##n##_type) X(x##n##_on) X(x##n##_k1) X(x##n##_k2) X(x##n##_k3) X(x##n##_k4) X(x##n##_k5) X(x##n##_k6) X(x##n##_c1) X(x##n##_c2) X(x##n##_t) X(x##n##_fz)
#define HPS_PARAM_LIST(X) \
 X(pm_env) X(pm_osc) X(pm_f1) X(pm_f2) X(pm_p1) X(pm_p2) X(pm_filt) \
 X(o1_freq) X(o1_pw) X(o1_saw) X(o1_pulse) X(o1_sync) \
 X(o2_freq) X(o2_fine) X(o2_pw) X(o2_saw) X(o2_tri) X(o2_pulse) X(o2_lo) X(o2_kbd) \
 X(mx_o1) X(mx_o2) X(mx_noise) \
 X(f_cut) X(f_res) X(f_env) X(f_kbd) X(f_a) X(f_d) X(f_s) X(f_r) \
 X(a_a) X(a_d) X(a_s) X(a_r) \
 X(l_rate) X(l_delay) X(l_tri) X(l_saw) X(l_sq) \
 X(w_mix) X(w_amt) X(w_f1) X(w_f2) X(w_p1) X(w_p2) X(w_filt) X(w_auto) \
 X(s_a) X(s_b) X(s_lvl) X(s_morph) X(s_y) X(s_start) X(s_tune) X(s_kbd) X(s_rev) X(s_loop) \
 X(m_vol) X(m_tune) X(m_glide) X(m_drift) X(m_drive) X(m_velo) X(s_var) \
\
 X(arp_on) X(arp_hold) X(arp_mode) X(arp_rate) X(arp_oct) X(arp_gate) X(arp_swing) X(arp_s1) X(arp_s2) X(arp_s3) X(arp_s4) X(arp_s5) X(arp_s6) X(arp_s7) X(arp_s8) \
 HPS_SLOT(X,1) HPS_SLOT(X,2) HPS_SLOT(X,3) HPS_FXSLOT(X,1) HPS_FXSLOT(X,2) HPS_FXSLOT(X,3) HPS_FXSLOT(X,4) HPS_FXSLOT(X,5)

namespace hps
{
struct Snap
{
#define X(n) float n = 0.f;
    HPS_PARAM_LIST(X)
#undef X
};
}
