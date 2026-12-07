#pragma once
#include "Params.h"
#include <map>

namespace hps
{
struct Patch
{
    const char* name;
    std::vector<std::pair<const char*, float>> v;
};

inline const std::vector<Patch>& basePatches()
{
    static const std::vector<Patch> p = {
        { "Init Saw", {} },
        { "Warm Pad", { { "o2_fine", 0.56f }, { "mx_o1", 0.7f }, { "mx_o2", 0.7f }, { "f_cut", 0.45f }, { "f_res", 0.12f },
                        { "f_env", 0.25f }, { "f_a", 0.4f }, { "f_d", 0.5f }, { "f_s", 0.4f }, { "f_r", 0.5f },
                        { "a_a", 0.45f }, { "a_d", 0.5f }, { "a_s", 0.8f }, { "a_r", 0.55f } } },
        { "Brass", { { "o2_fine", 0.54f }, { "f_cut", 0.35f }, { "f_res", 0.1f }, { "f_env", 0.55f }, { "f_a", 0.12f },
                     { "f_d", 0.35f }, { "f_s", 0.35f }, { "f_r", 0.15f }, { "a_a", 0.08f }, { "a_s", 0.85f }, { "a_r", 0.15f } } },
        { "Sub Bass", { { "o1_freq", 0.25f }, { "o2_freq", 0.25f }, { "o2_saw", 0.f }, { "o2_pulse", 1.f }, { "o2_pw", 0.4f },
                        { "f_cut", 0.3f }, { "f_res", 0.25f }, { "f_env", 0.5f }, { "f_d", 0.25f }, { "f_s", 0.1f },
                        { "a_s", 0.9f }, { "a_r", 0.1f }, { "m_glide", 0.15f } } },
        { "Sync Lead", { { "o1_sync", 1.f }, { "o2_freq", 0.6f }, { "f_cut", 0.75f }, { "f_env", 0.3f }, { "w_amt", 0.4f },
                         { "m_glide", 0.12f }, { "a_r", 0.2f }, { "d_on", 1.f }, { "d_time", 0.55f }, { "d_rep", 0.35f },
                         { "d_mix", 0.25f } } },
        { "Pluck", { { "f_cut", 0.3f }, { "f_res", 0.3f }, { "f_env", 0.7f }, { "f_a", 0.f }, { "f_d", 0.22f }, { "f_s", 0.f },
                     { "a_a", 0.f }, { "a_d", 0.25f }, { "a_s", 0.f }, { "a_r", 0.2f } } },
        { "Strings", { { "o2_fine", 0.57f }, { "f_cut", 0.55f }, { "a_a", 0.55f }, { "a_r", 0.6f }, { "l_rate", 0.35f },
                       { "w_amt", 0.2f }, { "d_on", 1.f }, { "d_time", 0.5f }, { "d_rep", 0.3f }, { "d_wob", 0.5f },
                       { "d_mix", 0.25f } } },
        { "Poly Bell", { { "o1_saw", 0.f }, { "o1_pulse", 1.f }, { "o2_saw", 0.f }, { "o2_tri", 1.f }, { "o2_freq", 0.75f },
                         { "pm_osc", 0.35f }, { "pm_f1", 1.f }, { "pm_filt", 0.f }, { "f_cut", 0.8f }, { "f_env", 0.1f },
                         { "a_a", 0.f }, { "a_d", 0.5f }, { "a_s", 0.f }, { "a_r", 0.6f }, { "ped_mode", 2.f },
                         { "sh_on", 1.f }, { "sh_pitch", 0.5f }, { "sh_mix", 0.3f } } },
    };
    return p;
}

inline const char* bankSuffix(int bank)
{
    static const char* s[] = { "", " Dark", " Bright", " Wide", " Wild" };
    return s[bank];
}

inline juce::String factoryName(int slot)
{
    return juce::String(basePatches()[(size_t) (slot % 8)].name) + bankSuffix(slot / 8);
}

// All preset values for a factory slot (bank = slot / 8, program = slot % 8)
inline std::map<juce::String, float> factoryValues(int slot)
{
    std::map<juce::String, float> m;
    for (auto& d : paramDefs())
        if (! isGlobalParam(d.id))
            m[d.id] = d.def;

    for (auto& kv : basePatches()[(size_t) (slot % 8)].v)
        m[kv.first] = kv.second;

    auto clamp01 = [](float x) { return juce::jlimit(0.f, 1.f, x); };
    switch (slot / 8)
    {
        case 1:
            m["f_cut"] = clamp01(m["f_cut"] * 0.6f);
            m["a_r"] = clamp01(m["a_r"] + 0.15f);
            if (m["sh_on"] < 0.5f && m["lp_on"] < 0.5f) { m["ped_mode"] = 0.f; m["d_on"] = 1.f; m["d_mix"] = 0.3f; }
            break;
        case 2:
            m["f_cut"] = clamp01(m["f_cut"] + 0.2f);
            m["f_res"] = clamp01(m["f_res"] + 0.15f);
            break;
        case 3:
            m["o2_fine"] = clamp01(m["o2_fine"] + 0.06f);
            m["w_amt"] = clamp01(m["w_amt"] + 0.2f);
            m["mx_o2"] = clamp01(m["mx_o2"] + 0.15f);
            break;
        case 4:
            m["pm_osc"] = clamp01(m["pm_osc"] + 0.25f);
            m["pm_f2"] = 1.f;
            m["f_res"] = clamp01(m["f_res"] + 0.2f);
            m["w_amt"] = 0.5f;
            break;
        default: break;
    }
    return m;
}
} // namespace hps
