#pragma once
#include "Params.h"
#include <map>
#include <cmath>
#include <string>

namespace hps
{
// Patch specs are "key=value" lists. Values may carry units:
//  Hz (f_cut), st (o1_freq/o2_freq semitones), c (o2_fine cents), s (envelope seconds); plain numbers are 0..1 / 0 / 1 / choice index.
struct Patch { const char* name; const char* spec; };

inline const Patch* factoryPatches()
{
    static const Patch p[40] = {
        // ---------------- Bank 1: Classics
        { "Brass",        "o2_fine=5c f_cut=900Hz f_res=.12 f_env=.55 f_a=.12s f_d=.4s f_s=.35 f_r=.15s a_a=.06s a_d=.3s a_s=.85 a_r=.15s" },
        { "Strings",      "o2_fine=9c f_cut=2500Hz f_res=.05 f_env=.15 f_a=.5s f_s=.8 a_a=.45s a_s=.9 a_r=.7s l_rate=.45 w_amt=.25 w_f1=1 w_f2=1" },
        { "Sync Lead",    "o1_sync=1 o2_freq=9st f_cut=3000Hz f_res=.2 f_env=.4 f_d=.5s pm_env=.35 pm_f2=1 pm_filt=0 m_glide=.1 a_r=.2s" },
        { "Poly Bass",    "o1_freq=-12st o2_freq=-12st o2_saw=0 o2_pulse=1 o2_pw=.4 f_cut=300Hz f_res=.25 f_env=.6 f_d=.25s f_s=.1 a_a=.003s a_d=.4s a_s=.85 a_r=.1s" },
        { "Pluck",        "f_cut=500Hz f_res=.3 f_env=.7 f_a=.002s f_d=.22s f_s=0 a_a=.002s a_d=.25s a_s=0 a_r=.2s" },
        { "Warm Pad",     "o1_saw=0 o1_pulse=1 o1_pw=.5 o2_fine=12c f_cut=900Hz f_env=.2 f_a=1s f_d=1s f_s=.5 f_r=1.2s a_a=1s a_d=.8s a_s=.85 a_r=1.5s" },
        { "Clav",         "o1_saw=0 o1_pulse=1 o1_pw=.3 o2_saw=0 o2_pulse=1 o2_pw=.6 f_cut=1600Hz f_res=.3 f_env=.5 f_d=.12s f_s=.1 a_d=.15s a_s=0 a_r=.08s" },
        { "Organ",        "o1_saw=0 o1_pulse=1 o2_saw=0 o2_pulse=1 o2_freq=-12st f_cut=4000Hz f_res=0 f_env=0 f_kbd=1 a_a=.005s a_s=1 a_r=.05s" },
        // ---------------- Bank 2: Hip-Hop
        { "Boom Sub",     "o1_saw=0 o1_pulse=1 o1_freq=-12st o2_saw=0 o2_tri=1 o2_freq=-12st f_cut=250Hz f_res=.1 f_env=.2 a_d=.8s a_s=.9 a_r=.25s m_glide=.15" },
        { "G-Funk Whine", "o2_fine=3c f_cut=3500Hz f_res=.35 f_env=.1 m_glide=.45 a_a=.01s a_s=1 a_r=.12s l_rate=.6 w_amt=.5 w_f1=1 w_f2=1 d_on=1 d_time=.45 d_rep=.25 d_mix=.2" },
        { "Dark Pad",     "o1_freq=-12st o2_fine=14c f_cut=600Hz f_env=.15 f_a=2s f_s=.5 a_a=1.2s a_s=.9 a_r=2s l_rate=.25 w_amt=.4 w_filt=1 w_f1=0" },
        { "Dusty Keys",   "o1_saw=0 o1_pulse=1 o1_pw=.4 o2_saw=0 o2_tri=1 o2_freq=12st f_cut=1200Hz f_res=.1 f_env=.35 f_d=.3s f_s=.15 a_d=.8s a_s=.2 a_r=.4s d_on=1 d_time=.5 d_rep=.25 d_wob=.6 d_mix=.25" },
        { "Choir Stab",   "o1_pulse=1 o1_pw=.45 f_cut=1400Hz f_res=.4 f_env=.3 f_d=.2s f_s=.5 a_a=.04s a_d=.25s a_s=.5 a_r=.3s" },
        { "Boom Bap Bass","o1_freq=-12st o2_freq=-12st o2_fine=3c f_cut=400Hz f_res=.3 f_env=.45 f_d=.18s f_s=.2 a_a=.003s a_s=.9 a_r=.08s" },
        { "Horn Stab",    "o2_fine=6c f_cut=1100Hz f_res=.15 f_env=.6 f_a=.01s f_d=.15s f_s=.2 a_a=.01s a_d=.2s a_s=.5 a_r=.12s" },
        { "Dread Drone",  "o1_freq=-24st o2_freq=-19st o2_saw=0 o2_tri=1 f_cut=350Hz f_res=.4 mx_noise=.1 f_a=3s f_s=.6 a_a=2s a_s=1 a_r=3s d_on=1 d_time=.7 d_rep=.6 d_mix=.35 d_wob=.5" },
        // ---------------- Bank 3: R&B / Neo-Soul
        { "Silk Pad",     "o1_saw=0 o1_pulse=1 o1_pw=.35 o2_fine=7c f_cut=1100Hz f_env=.1 f_a=.8s a_a=.7s a_s=.9 a_r=1.2s l_rate=.3 w_amt=.3 w_p1=1 w_f1=0 w_f2=0 d_on=1 d_time=.5 d_rep=.2 d_wob=.5 d_mix=.2" },
        { "Rhodes-ish",   "o1_saw=0 o1_pulse=1 mx_o1=.3 o2_saw=0 o2_tri=1 o2_freq=12st mx_o2=.8 f_cut=1800Hz f_res=.08 f_env=.3 f_kbd=1 f_d=.5s f_s=.2 a_a=.004s a_d=1s a_s=.3 a_r=.5s" },
        { "Soft Brass",   "o2_fine=6c f_cut=800Hz f_res=.08 f_env=.4 f_a=.18s f_d=.5s f_s=.5 a_a=.1s a_s=.9 a_r=.3s" },
        { "Slow Strings", "o2_fine=10c f_cut=2000Hz f_env=.1 a_a=.8s a_s=.9 a_r=1.2s d_on=1 d_time=.6 d_rep=.2 d_mix=.2 d_wob=.4" },
        { "Glass Bell",   "o1_saw=0 o1_pulse=1 o2_saw=0 o2_tri=1 o2_freq=12st pm_osc=.4 pm_f1=1 pm_filt=0 f_cut=4000Hz f_env=.1 a_a=.002s a_d=1.5s a_s=0 a_r=1.2s" },
        { "Warm Bass",    "o1_freq=-12st o2_saw=0 o2_tri=1 o2_freq=-12st f_cut=450Hz f_env=.3 f_d=.3s f_s=.5 a_s=1 a_r=.15s" },
        { "Smooth Lead",  "o2_fine=6c f_cut=2200Hz f_res=.2 f_env=.2 m_glide=.25 a_a=.02s a_s=1 a_r=.3s l_rate=.6 w_amt=.4 w_f1=1 w_f2=1 d_on=1 d_time=.4 d_rep=.3 d_mix=.2" },
        { "Velvet Chord", "o1_saw=0 o1_pulse=1 o1_pw=.4 f_cut=1300Hz f_env=.25 f_d=.6s f_s=.4 a_a=.05s a_d=.8s a_s=.7 a_r=.5s" },
        // ---------------- Bank 4: Pop / 80s
        { "Big Brass",    "o2_fine=8c f_cut=1400Hz f_res=.15 f_env=.65 f_a=.08s f_d=.4s f_s=.4 a_a=.04s a_s=.9 a_r=.2s" },
        { "Synthwave Pad","o2_fine=14c f_cut=1500Hz f_env=.1 f_a=.6s a_a=.6s a_s=.9 a_r=1.2s d_on=1 d_time=.55 d_rep=.45 d_mix=.3" },
        { "Arp Pluck",    "o1_saw=0 o1_pulse=1 o1_pw=.3 f_cut=1200Hz f_res=.3 f_env=.6 f_a=.002s f_d=.13s f_s=0 a_a=.002s a_d=.16s a_s=0 a_r=.12s d_on=1 d_time=.5 d_rep=.4 d_mix=.3" },
        { "Stadium Lead", "o2_freq=12st o2_fine=5c f_cut=3000Hz f_res=.15 f_env=.2 m_glide=.1 a_s=1 a_r=.35s d_on=1 d_time=.5 d_rep=.3 d_mix=.25" },
        { "Detune Stack", "o2_fine=25c f_cut=2000Hz f_env=.2 f_d=.8s f_s=.5 a_a=.01s a_s=.9 a_r=.3s" },
        { "Pop Bass",     "o1_freq=-12st o2_freq=-12st o2_saw=0 o2_pulse=1 o2_pw=.45 f_cut=700Hz f_res=.2 f_env=.4 f_d=.2s f_s=.6 a_s=.9 a_r=.1s" },
        { "Bell Keys",    "o1_saw=0 o1_pulse=1 o2_saw=0 o2_tri=1 o2_freq=12st pm_osc=.3 pm_f1=1 pm_filt=0 f_cut=3500Hz f_env=.15 a_a=.002s a_d=1.2s a_s=0 a_r=.8s" },
        { "Wide Strings", "o2_fine=10c f_cut=2200Hz f_env=.1 a_a=.5s a_s=.9 a_r=.8s ped_mode=2 sh_on=1 sh_range=1 sh_pitch=.52 sh_mix=.4" },
        // ---------------- Bank 5: Producer Tools
        { "808 Sub",      "o1_saw=0 mx_o1=0 o2_saw=0 o2_tri=1 o2_freq=-12st mx_o2=.9 f_cut=180Hz f_res=0 f_env=.15 f_kbd=0 f_d=.06s f_s=0 pm_env=.25 pm_f2=1 pm_filt=0 a_a=.001s a_d=1.2s a_s=0 a_r=.3s" },
        { "Noise Riser",  "o1_saw=0 o2_saw=0 mx_o1=0 mx_o2=0 mx_noise=1 f_cut=.2 f_res=.4 f_env=.9 f_kbd=0 f_a=4s f_d=.1s f_s=1 a_a=3s a_s=1 a_r=1s" },
        { "Reese Bass",   "o1_freq=-12st o2_freq=-12st o2_fine=20c f_cut=500Hz f_res=.2 f_env=.15 a_s=1 a_r=.15s l_rate=.15 w_amt=.5 w_filt=1 w_f1=0 w_f2=0" },
        { "Laser Zap",    "o1_sync=1 pm_env=.8 pm_f1=1 pm_f2=1 pm_filt=0 f_cut=5000Hz f_env=0 f_d=.1s f_s=0 a_a=.001s a_d=.3s a_s=0 a_r=.2s" },
        { "Mono Pluck",   "o1_saw=0 o1_pulse=1 o2_fine=4c f_cut=1800Hz f_env=.4 f_d=.2s f_s=.5 m_glide=.3 a_s=.8 a_r=.2s" },
        { "Vox Pad",      "o1_saw=0 o1_pulse=1 o1_pw=.3 o2_saw=0 o2_pulse=1 o2_pw=.7 o2_fine=8c f_cut=1000Hz f_res=.5 f_env=.1 a_a=.8s a_s=.9 a_r=1.2s" },
        { "Tape Keys",    "o1_saw=0 o1_pulse=1 o2_saw=0 o2_tri=1 o2_freq=12st f_cut=1500Hz f_env=.3 f_d=.4s f_s=.2 a_d=.9s a_s=.2 a_r=.4s d_on=1 d_time=.35 d_rep=.3 d_wob=.8 d_mix=.35" },
        { "Shimmer Pad",  "o2_fine=10c f_cut=1500Hz f_env=.1 a_a=.9s a_s=.9 a_r=2s d_on=1 d_time=.6 d_rep=.6 d_mix=.3 ped_mode=2 sh_on=1 sh_range=2 sh_pitch=1 sh_mix=.35" },
    };
    return p;
}

inline const char* bankNames(int b)
{
    static const char* n[] = { "Classics", "Hip-Hop", "R&B / Soul", "Pop / 80s", "Producer" };
    return n[b];
}

inline juce::String factoryName(int slot) { return factoryPatches()[slot % 40].name; }

inline float timeToNorm(float sec) { return juce::jlimit(0.f, 1.f, std::log(sec / 0.002f) / std::log(3000.f)); }

inline std::map<juce::String, float> factoryValues(int slot)
{
    std::map<juce::String, float> m;
    for (auto& d : paramDefs())
        if (! isGlobalParam(d.id)) m[d.id] = d.def;

    juce::StringArray toks = juce::StringArray::fromTokens(factoryPatches()[slot % 40].spec, " ", "");
    for (auto& t : toks)
    {
        const int eq = t.indexOf("=");
        if (eq < 0) continue;
        const juce::String k = t.substring(0, eq), v = t.substring(eq + 1);
        float x = v.getFloatValue();
        if (v.endsWith("Hz")) x = juce::jlimit(0.f, 1.f, std::log2(x / 20.f) / 10.f);
        else if (v.endsWith("st")) x = juce::jlimit(0.f, 1.f, 0.5f + x / 48.f);
        else if (v.endsWith("c")) x = juce::jlimit(0.f, 1.f, 0.5f + x / 150.f);
        else if (v.endsWith("s")) x = timeToNorm(x);
        m[k] = x;
    }
    return m;
}
} // namespace hps
