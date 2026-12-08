#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <vector>
#include <memory>
#include <map>
#include <mutex>
#include <atomic>
#include <thread>
#include <chrono>

namespace hps
{
// sample index <-> normalised parameter value (up to 1024 sounds)
constexpr float kSampleDiv = 1023.f;
constexpr int kBounceA = 1022, kBounceB = 1023;     // reserved indices: the two resampled slots (see HybridProcessor::bounceTo)

// One one-shot. Metadata (name, root, loop, thumbnail) comes from manifest.json and is always available;
// the audio itself is streamed in by the bank's worker thread the first time a sound is used.
struct Sample
{
    juce::String name, cat, fam, file;
    juce::File path;
    float sr = 44100.f, root = 48.f;
    double dur = 0.0, maxSec = 24.0;
    bool loopMeta = false; double lsSec = 0.0, leSec = 0.0;
    float rms = 0.1f, peak = 1.f, gain = 1.f;
    bool rootGuess = false;
    std::vector<float> thumb;      // 160 peaks, 0..1
    bool thumbMeta = false;

    // valid once ready == true
    std::vector<float> L, R;       // R empty => mono
    int len = 0;
    bool loop = false;
    double loopS = 0.0, loopE = 0.0;
    std::atomic<int> state { 0 };  // 0 idle, 1 requested, 2 loading, 3 ready, 4 failed
    float r(int i) const { return R.empty() ? L[(size_t) i] : R[(size_t) i]; }
    bool ready() const { return state.load(std::memory_order_acquire) == 3; }
};

class SampleBank
{
public:
    juce::File folder;
    std::vector<std::unique_ptr<Sample>> items;   // fixed after construction
    int size() const { return (int) items.size(); }
    // audio thread / engine: only a fully loaded sound, else nullptr (and a load is queued)
    const Sample* get(int i) const
    {
        if (items.empty()) return nullptr;
        auto* s = items[(size_t) juce::jlimit(0, size() - 1, i)].get();
        if (s->ready()) return s;
        int exp = 0; s->state.compare_exchange_strong(exp, 1);
        return nullptr;
    }
    // UI: metadata is always there
    const Sample* meta(int i) const { return items.empty() ? nullptr : items[(size_t) juce::jlimit(0, size() - 1, i)].get(); }
    void request(int i) const { get(i); }
    int indexOfFile(const juce::String& stem) const
    {
        for (int i = 0; i < size(); ++i) if (items[(size_t) i]->file == stem) return i;
        return -1;
    }
    int loadedCount() const { int n = 0; for (auto& s : items) n += s->ready() ? 1 : 0; return n; }

    ~SampleBank() { quit = true; if (worker.joinable()) worker.join(); }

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
        for (auto& f : c) if (f.isDirectory() && f.findChildFiles(juce::File::findFiles, true, "*.wav").size() > 0) return f;
        return {};
    }

    // shared between plugin instances (weak cache per folder)
    static std::shared_ptr<SampleBank> load(const juce::File& folder)
    {
        static std::mutex mx; static std::map<juce::String, std::weak_ptr<SampleBank>> cache;
        std::lock_guard<std::mutex> lk(mx);
        auto key = folder.getFullPathName();
        if (auto sp = cache[key].lock()) return sp;
        auto b = std::make_shared<SampleBank>();
        b->folder = folder;
        b->readManifest();
        b->worker = std::thread([p = b.get()] { p->run(); });
        cache[key] = b;
        return b;
    }

    // blocking load of everything (tests / tools)
    void loadAllNow() { for (auto& s : items) if (s->state.load() < 2) loadOne(*s); }

private:
    std::thread worker;
    std::atomic<bool> quit { false };

    void run()
    {
        while (! quit.load())
        {
            bool any = false;
            for (auto& s : items)
            {
                if (quit.load()) return;
                int exp = 1;
                if (s->state.compare_exchange_strong(exp, 2)) { loadOne(*s); any = true; }
            }
            if (! any) std::this_thread::sleep_for(std::chrono::milliseconds(8));
        }
    }

    void readManifest()
    {
        auto mf = folder.getChildFile("manifest.json");
        if (mf.existsAsFile())
        {
            auto js = juce::JSON::parse(mf);
            if (auto* arr = js.getArray())
                for (auto& v : *arr)
                {
                    auto f = folder.getChildFile(v["file"].toString());
                    if (! f.existsAsFile()) continue;
                    auto s = std::make_unique<Sample>();
                    s->path = f; s->file = f.getFileNameWithoutExtension();
                    s->name = v["name"].toString(); s->cat = v["cat"].toString(); s->fam = v["fam"].toString();
                    s->root = (float) (double) v["root"]; s->rootGuess = (bool) v["rootGuess"];
                    if (v.hasProperty("maxSec")) s->maxSec = (double) v["maxSec"];
                    s->dur = juce::jmin(s->maxSec, (double) v["dur"]);
                    if (v.hasProperty("rms")) s->rms = (float) (double) v["rms"];
                    if (v.hasProperty("pk")) s->peak = (float) (double) v["pk"];
                    if (v.hasProperty("gain")) s->gain = (float) (double) v["gain"];
                    if (auto* lp = v["loop"].getArray()) if (lp->size() == 2) { s->loopMeta = true; s->lsSec = (double) (*lp)[0]; s->leSec = (double) (*lp)[1]; }
                    if (auto* th = v["thumb"].getArray()) { for (auto& t : *th) s->thumb.push_back((float) (double) t * 0.01f); s->thumbMeta = ! s->thumb.empty(); }
                    items.push_back(std::move(s));
                }
        }
        if (items.empty())   // no manifest: every wav, natural order, durations from the headers
        {
            juce::AudioFormatManager fm; fm.registerBasicFormats();
            auto files = folder.findChildFiles(juce::File::findFiles, true, "*.wav");
            std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural(b.getFileName()) < 0; });
            for (auto& f : files)
            {
                std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(f));
                if (rd == nullptr) continue;
                auto s = std::make_unique<Sample>();
                s->path = f; s->file = f.getFileNameWithoutExtension(); s->name = s->file;
                s->dur = juce::jmin(s->maxSec, (double) rd->lengthInSamples / rd->sampleRate);
                items.push_back(std::move(s));
            }
        }
    }

    void loadOne(Sample& s)
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(s.path));
        if (rd == nullptr || rd->lengthInSamples < 64) { s.state.store(4); return; }
        const int n = (int) juce::jmin<juce::int64>(rd->lengthInSamples, (juce::int64) (s.maxSec * rd->sampleRate));
        juce::AudioBuffer<float> buf((int) juce::jmin<unsigned>(rd->numChannels, 2u), n);
        rd->read(&buf, 0, n, 0, true, true);
        s.sr = (float) rd->sampleRate; s.len = n; s.dur = (double) n / rd->sampleRate;
        s.L.assign(buf.getReadPointer(0), buf.getReadPointer(0) + n);
        if (buf.getNumChannels() > 1) s.R.assign(buf.getReadPointer(1), buf.getReadPointer(1) + n);
        if (s.gain != 1.f) { for (auto& v : s.L) v *= s.gain; for (auto& v : s.R) v *= s.gain; }   // lift quiet recordings
        if (s.loopMeta)
        {
            const double ls = s.lsSec * s.sr, le = juce::jmin(s.leSec * s.sr, (double) n - 2);
            const int xf = (int) juce::jmin(0.4 * s.sr, (le - ls) * 0.5, ls);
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
                bake(s.L); bake(s.R);
                s.loop = true; s.loopS = ls; s.loopE = le;
            }
        }
        if (s.thumb.empty())
        {
            s.thumb.assign(160, 0.f);
            for (int i = 0; i < 160; ++i)
            {
                const int a = (int) ((int64_t) n * i / 160), b = (int) ((int64_t) n * (i + 1) / 160);
                float pk = 0.f; for (int k = a; k < b; k += 8) pk = juce::jmax(pk, std::fabs(s.L[(size_t) k]));
                s.thumb[(size_t) i] = pk;
            }
            float mx = 1e-6f; for (float v : s.thumb) mx = juce::jmax(mx, v);
            for (auto& v : s.thumb) v /= mx;
        }
        s.state.store(3, std::memory_order_release);
    }
};
} // namespace hps
