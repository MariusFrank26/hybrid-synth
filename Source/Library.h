#pragma once
#include "Params.h"
#include "Samples.h"
#include "FactoryPresets.h"
#include <set>
#include <map>
#include <cmath>

namespace hps
{
// ---------------------------------------------------------------------------------------------
// Preset spec: "key=value;key=value;..." (';' separated so sample names may contain spaces).
//   Hz (f_cut), st (osc/tune semitones), c (o2_fine cents), s (envelope seconds), n (already normalised 0..1),
//   @<file name> for s_a / s_b (looked up in the sounds manifest), plain numbers are 0..1 / 0 / 1 / choice index.
// ---------------------------------------------------------------------------------------------
inline float timeToNorm(float sec) { return juce::jlimit(0.f, 1.f, std::log(sec / 0.002f) / std::log(3000.f)); }

struct Preset
{
    juce::String name, type, tags, spec;   // tags: space separated
    bool user = false;
    bool hasTag(const juce::String& t) const { return juce::StringArray::fromTokens(tags, " ", "").contains(t, true); }
};

// raw spec -> parameter id -> value. normalised==false: float params are already 0..1, bool/choice are indices;
// normalised==true: value is a 0..1 host-style value. Unresolved sample refs are skipped.
struct SpecVal { float v; bool norm; };
inline std::map<juce::String, SpecVal> parseSpecRaw(const juce::String& spec, const SampleBank* bank)
{
    std::map<juce::String, SpecVal> out;
    for (auto& d : paramDefs()) if (! isGlobalParam(d.id)) out[d.id] = { d.def, false };
    const bool legacyPedals = spec.contains("p1_type=");      // presets from before the FX section: their pedal slots meant something else
    for (auto& t : juce::StringArray::fromTokens(spec, ";", ""))
    {
        const int eq = t.indexOf("=");
        if (eq <= 0) continue;
        const juce::String k = t.substring(0, eq), v = t.substring(eq + 1);
        if (legacyPedals && k.length() > 3 && k[0] == 'p' && juce::CharacterFunctions::isDigit(k[1]) && k[2] == '_') continue;
        if (out.find(k) == out.end()) continue;
        if (v.startsWithChar('@'))
        {
            const int idx = bank != nullptr ? bank->indexOfFile(v.substring(1)) : -1;
            if (idx >= 0) out[k] = { (float) idx / kSampleDiv, false };
            continue;
        }
        float x = v.getFloatValue();
        if (v.endsWith("n")) { out[k] = { juce::jlimit(0.f, 1.f, x), true }; continue; }
        if (v.endsWith("Hz")) x = juce::jlimit(0.f, 1.f, std::log2(x / 20.f) / 10.f);
        else if (v.endsWith("st")) x = juce::jlimit(0.f, 1.f, 0.5f + x / 48.f);
        else if (v.endsWith("c")) x = juce::jlimit(0.f, 1.f, 0.5f + x / 150.f);
        else if (v.endsWith("s")) x = timeToNorm(x);
        out[k] = { x, false };
    }
    return out;
}

// same, converted to host-normalised values
inline std::map<juce::String, float> parseSpec(const juce::AudioProcessorValueTreeState& apvts, const juce::String& spec, const SampleBank* bank)
{
    std::map<juce::String, float> out;
    for (auto& kv : parseSpecRaw(spec, bank))
        if (auto* p = apvts.getParameter(kv.first))
            out[kv.first] = kv.second.norm ? kv.second.v : p->convertTo0to1(kv.second.v);
    return out;
}

class Library
{
public:
    std::vector<Preset> presets;
    std::set<juce::String> favs;
    juce::String rndPool;            // "" = all sounds, "cat:Pad", "fam:Rhodes"

    static juce::File file()
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("HybridPolySynth").getChildFile("library.json");
    }

    // v33: factory presets got descriptive names; favourites and saved projects that still carry an old name are mapped over
    static juce::String canon(const juce::String& n)
    {
        for (int i = 0; i < kRenamedCount; ++i) if (n == kRenamed[i].from) return kRenamed[i].to;
        return n;
    }

    void init()
    {
        presets.clear();
        for (int i = 0; i < kFactoryCount; ++i)
            presets.push_back({ kFactory[i].name, kFactory[i].type, kFactory[i].tags, kFactory[i].spec, false });
        auto f = file();
        if (! f.existsAsFile()) return;
        auto js = juce::JSON::parse(f);
        if (auto* a = js["favorites"].getArray()) for (auto& v : *a) favs.insert(canon(v.toString()));
        rndPool = js["rndPool"].toString();
        if (auto* a = js["user"].getArray())
            for (auto& v : *a) presets.push_back({ v["name"].toString(), v["type"].toString(), v["tags"].toString(), v["spec"].toString(), true });
    }

    void save() const
    {
        auto* root = new juce::DynamicObject();
        juce::Array<juce::var> fv, uv;
        for (auto& n : favs) fv.add(n);
        for (auto& p : presets)
            if (p.user)
            {
                auto* o = new juce::DynamicObject();
                o->setProperty("name", p.name); o->setProperty("type", p.type); o->setProperty("tags", p.tags); o->setProperty("spec", p.spec);
                uv.add(juce::var(o));
            }
        root->setProperty("favorites", fv); root->setProperty("user", uv); root->setProperty("rndPool", rndPool);
        auto f = file(); f.getParentDirectory().createDirectory();
        f.replaceWithText(juce::JSON::toString(juce::var(root)));
    }

    int find(const juce::String& name) const
    {
        for (int i = 0; i < (int) presets.size(); ++i) if (presets[(size_t) i].name == name) return i;
        return -1;
    }
    bool isFav(const juce::String& n) const { return favs.count(n) > 0; }
    void toggleFav(const juce::String& n) { if (! favs.erase(n)) favs.insert(n); save(); }

    int upsertUser(const Preset& p)
    {
        const int i = find(p.name);
        if (i >= 0 && presets[(size_t) i].user) { presets[(size_t) i] = p; save(); return i; }
        presets.push_back(p); save(); return (int) presets.size() - 1;
    }
    void removeUser(int i)
    {
        if (i < 0 || i >= (int) presets.size() || ! presets[(size_t) i].user) return;
        favs.erase(presets[(size_t) i].name);
        presets.erase(presets.begin() + i); save();
    }

    static const juce::StringArray& typeOrder()
    {
        static const juce::StringArray t { "Keys", "Pad", "Strings", "Choir", "Brass", "Guitar", "Winds", "World", "Pluck", "Bell", "Lead", "Bass", "Atmos", "FX" };
        return t;
    }
    juce::StringArray types() const
    {
        juce::StringArray out;
        for (auto& t : typeOrder()) for (auto& p : presets) if (p.type == t) { out.add(t); break; }
        for (auto& p : presets) if (! typeOrder().contains(p.type) && ! out.contains(p.type)) out.add(p.type);
        return out;
    }
    juce::StringArray tagsByCount(int maxN = 40) const
    {
        std::map<juce::String, int> c;
        for (auto& p : presets) for (auto& t : juce::StringArray::fromTokens(p.tags, " ", "")) ++c[t];
        std::vector<std::pair<juce::String, int>> v(c.begin(), c.end());
        std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.second != b.second ? a.second > b.second : a.first < b.first; });
        juce::StringArray out; for (auto& e : v) { if (out.size() >= maxN) break; out.add(e.first); }
        return out;
    }
};

struct LibFilter
{
    juce::String type;            // "" = all
    juce::StringArray tags;       // all of them must match
    bool favOnly = false;
    juce::String search;
    bool matches(const Preset& p, const Library& lib) const
    {
        if (favOnly && ! lib.isFav(p.name)) return false;
        if (type.isNotEmpty() && p.type != type) return false;
        for (auto& t : tags) if (! p.hasTag(t)) return false;
        if (search.isNotEmpty())
        {
            juce::String snd;   // sound names used as A / B ("all presets with this B sound")
            for (auto key : { "s_a=@", "s_b=@" }) { const int i = p.spec.indexOf(key); if (i >= 0) { const int e = p.spec.indexOfChar(i, ';'); snd << " " << p.spec.substring(i + 5, e < 0 ? p.spec.length() : e); } }
            const auto hay = (p.name + " " + p.type + " " + p.tags.replace("_", " ") + snd).toLowerCase();
            for (auto& w : juce::StringArray::fromTokens(search.toLowerCase(), " ", "")) if (! hay.contains(w)) return false;
        }
        return true;
    }
};
} // namespace hps
