#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <vector>
#include <memory>
#include <map>
#include <mutex>

namespace hps
{
// One loaded one-shot (stereo, float). Loop crossfade is baked in at load time.
struct Sample
{
    juce::String name, cat;
    std::vector<float> L, R;       // R empty => mono
    float sr = 44100.f, root = 48.f;
    int len = 0;
    bool loop = false;
    double loopS = 0.0, loopE = 0.0;
    std::vector<float> thumb;      // peak thumbnail for the UI
    float r(int i) const { return R.empty() ? L[(size_t) i] : R[(size_t) i]; }
};

class SampleBank
{
public:
    juce::File folder;
    std::vector<std::unique_ptr<Sample>> items;
    int size() const { return (int) items.size(); }
    const Sample* get(int i) const { return items.empty() ? nullptr : items[(size_t) juce::jlimit(0, size() - 1, i)].get(); }

    static juce::File settingsFile()
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("HybridPolySynth").getChildFile("sounds_folder.txt");
    }
    static void rememberFolder(const juce::File& f)
    {
        auto s = settingsFile(); s.getParentDirectory().createDirectory(); s.replaceWithText(f.getFullPathName());
    }
    // saved choice -> $HPS_SOUNDS -> usual places
    static juce::File findFolder()
    {
        std::vector<juce::File> c;
        auto s = settingsFile(); if (s.existsAsFile()) c.emplace_back(s.loadFileAsString().trim());
        auto env = juce::SystemStats::getEnvironmentVariable("HPS_SOUNDS", ""); if (env.isNotEmpty()) c.emplace_back(env);
        auto home = juce::File::getSpecialLocation(juce::File::userHomeDirectory);
        c.push_back(home.getChildFile("Dropbox/Synth Project/hybrid-synth/sounds"));
        c.push_back(home.getChildFile("Documents/HybridPolySynth/sounds"));
        c.push_back(home.getChildFile("Desktop/sounds"));
        for (auto& f : c) if (f.isDirectory() && f.findChildFiles(juce::File::findFiles, false, "*.wav").size() > 0) return f;
        return {};
    }

    // shared between plugin instances (weak cache per folder)
    static std::shared_ptr<const SampleBank> load(const juce::File& folder)
    {
        static std::mutex mx; static std::map<juce::String, std::weak_ptr<const SampleBank>> cache;
        std::lock_guard<std::mutex> lk(mx);
        auto key = folder.getFullPathName();
        if (auto sp = cache[key].lock()) return sp;
        auto b = std::make_shared<SampleBank>();
        b->folder = folder;
        b->read();
        cache[key] = b;
        return b;
    }

private:
    void read()
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        struct Entry { juce::File file; juce::String name, cat; float root = 48.f; double ls = 0, le = 0; bool loop = false; double maxSec = 40.0; };
        std::vector<Entry> list;

        auto mf = folder.getChildFile("manifest.json");
        if (mf.existsAsFile())
        {
            auto js = juce::JSON::parse(mf);
            if (auto* arr = js.getArray())
                for (auto& v : *arr)
                {
                    Entry e; e.file = folder.getChildFile(v["file"].toString());
                    if (! e.file.existsAsFile()) continue;
                    e.name = v["name"].toString(); e.cat = v["cat"].toString();
                    e.root = (float) (double) v["root"]; if (v.hasProperty("maxSec")) e.maxSec = (double) v["maxSec"];
                    if (auto* lp = v["loop"].getArray()) if (lp->size() == 2) { e.loop = true; e.ls = (double) (*lp)[0]; e.le = (double) (*lp)[1]; }
                    list.push_back(e);
                }
        }
        if (list.empty())
        {
            auto files = folder.findChildFiles(juce::File::findFiles, false, "*.wav");
            std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural(b.getFileName()) < 0; });
            for (auto& f : files) { Entry e; e.file = f; e.name = f.getFileNameWithoutExtension(); list.push_back(e); }
        }

        for (auto& e : list)
        {
            std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(e.file));
            if (rd == nullptr || rd->lengthInSamples < 64) continue;
            const int n = (int) juce::jmin<juce::int64>(rd->lengthInSamples, (juce::int64) (e.maxSec * rd->sampleRate));
            juce::AudioBuffer<float> buf((int) juce::jmin<unsigned>(rd->numChannels, 2u), n);
            rd->read(&buf, 0, n, 0, true, true);
            auto s = std::make_unique<Sample>();
            s->name = e.name; s->cat = e.cat; s->sr = (float) rd->sampleRate; s->root = e.root; s->len = n;
            s->L.assign(buf.getReadPointer(0), buf.getReadPointer(0) + n);
            if (buf.getNumChannels() > 1) s->R.assign(buf.getReadPointer(1), buf.getReadPointer(1) + n);
            if (e.loop)
            {
                const double ls = e.ls * s->sr, le = juce::jmin(e.le * s->sr, (double) n - 2);
                const int xf = (int) juce::jmin(0.4 * s->sr, (le - ls) * 0.5, ls);
                if (le - ls > 2000 && xf > 64)
                {
                    auto bake = [&](std::vector<float>& d)
                    {
                        if (d.empty()) return;
                        for (int i = 0; i < xf; ++i)
                        {
                            const float t = (float) i / (float) xf;
                            const int a = (int) le - xf + i, b = (int) ls - xf + i;
                            d[(size_t) a] = d[(size_t) a] * (1.f - t) + d[(size_t) b] * t;
                        }
                    };
                    bake(s->L); bake(s->R);
                    s->loop = true; s->loopS = ls; s->loopE = le;
                }
            }
            // thumbnail: 160 peaks
            s->thumb.assign(160, 0.f);
            for (int i = 0; i < 160; ++i)
            {
                const int a = (int) ((int64_t) n * i / 160), b = (int) ((int64_t) n * (i + 1) / 160);
                float pk = 0.f; for (int k = a; k < b; k += 8) pk = juce::jmax(pk, std::fabs(s->L[(size_t) k]));
                s->thumb[(size_t) i] = pk;
            }
            float mx = 1e-6f; for (float v : s->thumb) mx = juce::jmax(mx, v);
            for (auto& v : s->thumb) v /= mx;
            items.push_back(std::move(s));
        }
    }
};
} // namespace hps
