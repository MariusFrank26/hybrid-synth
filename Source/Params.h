#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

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
    static const std::vector<PDef> d = {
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
        // Programmer
        { "prog_bank", "Program Bank", kChoice, 0.f, "A|B|C|D|E" },
        { "prog_num", "Program Number", kChoice, 0.f, "1|2|3|4|5|6|7|8" },
        { "prog_manual", "Manual Mode", kBool, 0.f, nullptr },
        // Pedal
        { "ped_mode", "Pedal Mode", kChoice, 0.f, "DRIFT|GRAIN|SHIFT" },
        { "fx_space", "Space", kFloat, 0.f, nullptr },
        { "p_tone", "Pedal Tone", kFloat, 0.8f, nullptr },
        { "p_rate", "Pedal Motion Rate", kFloat, 0.3f, nullptr },
        { "p_depth", "Pedal Motion Depth", kFloat, 0.f, nullptr },
        { "p_dest", "Pedal Motion Dest", kChoice, 0.f, "Mix|Pitch|Tone|Space" },
        // DRIFT (tape delay)
        { "d_time", "Drift Time", kFloat, 0.45f, nullptr },
        { "d_rep", "Drift Repeat", kFloat, 0.4f, nullptr },
        { "d_wob", "Drift Wobble", kFloat, 0.3f, nullptr },
        { "d_mix", "Drift Mix", kFloat, 0.3f, nullptr },
        { "d_wave", "Drift Wave", kChoice, 0.f, "Sine|Tri|Rand" },
        { "d_tail", "Drift Tail", kChoice, 1.f, "Cut|Trail|Freeze" },
        { "d_on", "Drift On", kBool, 0.f, nullptr },
        // GRAIN (granular cloud)
        { "gr_size", "Grain Size", kFloat, 0.5f, nullptr },
        { "gr_dens", "Grain Density", kFloat, 0.5f, nullptr },
        { "gr_scat", "Grain Scatter", kFloat, 0.4f, nullptr },
        { "gr_mix", "Grain Mix", kFloat, 0.4f, nullptr },
        { "gr_pitch", "Grain Pitch", kChoice, 1.f, "-Oct|Uni|5th|+Oct" },
        { "gr_dir", "Grain Dir", kChoice, 0.f, "Fwd|Rev|Rand" },
        { "gr_on", "Grain On", kBool, 0.f, nullptr },
        { "gr_hold", "Grain Freeze", kBool, 0.f, nullptr },
        // SHIFT (pitch delay)
        { "sh_pitch", "Shift Pitch", kFloat, 0.5f, nullptr },
        { "sh_glide", "Shift Glide", kFloat, 0.2f, nullptr },
        { "sh_ramp", "Shift Ramp", kFloat, 0.4f, nullptr },
        { "sh_mix", "Shift Mix", kFloat, 0.4f, nullptr },
        { "sh_range", "Shift Range", kChoice, 2.f, "-Oct|5th|+Oct" },
        { "sh_sweep", "Shift Sweep", kChoice, 0.f, "Up|Both|Down" },
        { "sh_on", "Shift On", kBool, 0.f, nullptr },
        { "sh_rampon", "Shift Ramp On", kBool, 0.f, nullptr },
        { "sh_time", "Shift Echo Time", kFloat, 0.3f, nullptr },
        { "sh_rep", "Shift Repeat", kFloat, 0.f, nullptr },
    };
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
    return id.startsWith("prog_") || id == "m_vol";
}
} // namespace hps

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
 X(m_vol) X(m_tune) X(m_glide) X(m_drift) X(m_drive) \
 X(prog_bank) X(prog_num) X(prog_manual) X(ped_mode) X(p_tone) X(p_rate) X(p_depth) X(p_dest) \
 X(d_time) X(d_rep) X(d_wob) X(d_mix) X(d_wave) X(d_tail) X(d_on) \
 X(gr_size) X(gr_dens) X(gr_scat) X(gr_mix) X(gr_pitch) X(gr_dir) X(gr_on) X(gr_hold) X(fx_space) X(sh_time) X(sh_rep) \
 X(sh_pitch) X(sh_glide) X(sh_ramp) X(sh_mix) X(sh_range) X(sh_sweep) X(sh_on) X(sh_rampon)

namespace hps
{
struct Snap
{
#define X(n) float n = 0.f;
    HPS_PARAM_LIST(X)
#undef X
};
}
