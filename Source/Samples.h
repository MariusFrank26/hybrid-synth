#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <vector>
#include <memory>
#include <map>
#include <mutex>
#include <atomic>
#include <thread>
#include <chrono>
#include <set>
#include <algorithm>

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
    bool user = false;             // found in the folder but not in the manifest: onset is detected, level is normalised
    double trimSec = 0.0;          // leading silence that was cut (user sounds)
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
    int audioCount = 0;                           // audio files in the folder when the bank was built (change detection)
    static bool isAudio(const juce::File& f)
    {
        const auto e = f.getFileExtension().toLowerCase();
        return e == ".wav" || e == ".aif" || e == ".aiff" || e == ".flac";
    }
    static int countAudio(const juce::File& folder)
    {
        int n = 0;
        for (const auto& e : juce::RangedDirectoryIterator(folder, true, "*.wav;*.aif;*.aiff;*.flac", juce::File::findFiles)) { (void) e; ++n; }
        return n;
    }
    // audio files in the factory folder plus the user library (change detection)
    static int countAll(const juce::File& folder)
    {
        return countAudio(folder) + (folder == userDir() || ! userDir().isDirectory() ? 0 : countAudio(userDir()));
    }
    // forget the cached bank of a folder so that the next load() scans it again
    static void invalidate(const juce::File& folder)
    {
        std::lock_guard<std::mutex> lk(cacheMx());
        cache().erase(folder.getFullPathName());
    }
    int loadedCount() const { int n = 0; for (auto& s : items) n += s->ready() ? 1 : 0; return n; }

    ~SampleBank() { quit = true; if (worker.joinable()) worker.join(); }

    static juce::File settingsFile()
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("HybridPolySynth").getChildFile("sounds_folder.txt");
    }
    // user library: lives next to the settings, survives reinstalls, is always added on top of the factory sounds
    static juce::File userDir()
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Newgen Circuits/Rodeo/User Sounds");
    }
    // where "install factory sounds from zip" puts them (per user; on Windows in Local, not in the roaming profile)
    static juce::File factoryInstallDir()
    {
#if JUCE_WINDOWS
        auto base = juce::File::getSpecialLocation(juce::File::windowsLocalAppData);
#else
        auto base = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#endif
        return base.getChildFile("Newgen Circuits/Rodeo/Sounds");
    }
    static void rememberFolder(const juce::File& f)
    {
        auto s = settingsFile(); s.getParentDirectory().createDirectory(); s.replaceWithText(f.getFullPathName());
    }
    // saved choice -> $HPS_SOUNDS -> usual places -> factory sounds from the installer
    static juce::File findFolder()
    {
        std::vector<juce::File> c;
        auto env = juce::SystemStats::getEnvironmentVariable("HPS_SOUNDS", ""); if (env.isNotEmpty()) c.emplace_back(env);
        auto home = juce::File::getSpecialLocation(juce::File::userHomeDirectory);
        c.push_back(home.getChildFile("Dropbox/Synth Project/hybrid-synth/sounds"));
        c.push_back(home.getChildFile("Documents/HybridPolySynth/sounds"));
        c.push_back(juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory).getChildFile("Newgen Circuits/Rodeo/Sounds"));   // installed factory sounds
        c.push_back(factoryInstallDir());   // per-user install from the sounds zip
        c.push_back(juce::File("/Library/Application Support/Newgen Circuits/Rodeo/Sounds"));
        c.push_back(home.getChildFile("Desktop/sounds"));
        for (auto& f : c) if (f.isDirectory() && f.findChildFiles(juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac").size() > 0) return f;
        // no factory sounds found: the user library alone
        if (userDir().isDirectory()) return userDir();
        return {};
    }

    // shared between plugin instances (weak cache per folder)
    static std::shared_ptr<SampleBank> load(const juce::File& folder)
    {
        std::lock_guard<std::mutex> lk(cacheMx());
        auto key = folder.getFullPathName();
        if (auto sp = cache()[key].lock()) return sp;
        auto b = std::make_shared<SampleBank>();
        b->folder = folder;
        b->readManifest();
        b->worker = std::thread([p = b.get()] { p->run(); });
        cache()[key] = b;
        return b;
    }

    // blocking load of everything (tests / tools)
    void loadAllNow() { for (auto& s : items) if (s->state.load() < 2) loadOne(*s); }

private:
    static std::mutex& cacheMx() { static std::mutex m; return m; }
    static std::map<juce::String, std::weak_ptr<SampleBank>>& cache() { static std::map<juce::String, std::weak_ptr<SampleBank>> c; return c; }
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
        // every other audio file in the folder (copied in or added with the ADD button) is a user sound, appended after the
        // factory sounds in order of arrival, so indices that are already stored in projects stay valid
        const bool hadManifest = ! items.empty();
        std::set<juce::String> known;
        for (auto& it : items) known.insert(it->path.getFullPathName());
        auto files = folder.findChildFiles(juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac");
        const bool sameAsUser = folder == userDir();
        auto ufiles = (sameAsUser || ! userDir().isDirectory()) ? juce::Array<juce::File>() : userDir().findChildFiles(juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac");
        audioCount = files.size() + ufiles.size();
        const int nFolderFiles = files.size();
        if (hadManifest)
            std::stable_sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b)
            {
                const auto ta = a.getCreationTime(), tb = b.getCreationTime();
                return ta != tb ? ta < tb : a.getFileName().compareNatural(b.getFileName()) < 0;
            });
        else
            std::sort(files.begin(), files.end(), [](const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural(b.getFileName()) < 0; });
        std::stable_sort(ufiles.begin(), ufiles.end(), [](const juce::File& a, const juce::File& b)
        {
            const auto ta = a.getCreationTime(), tb = b.getCreationTime();
            return ta != tb ? ta < tb : a.getFullPathName().compareNatural(b.getFullPathName()) < 0;
        });
        files.addArray(ufiles);
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        int fileNo = 0;
        for (auto& f : files)
        {
            const bool fromUserDir = ++fileNo > nFolderFiles;
            if (size() >= kBounceA - 1) break;
            if (known.count(f.getFullPathName()) || ! isAudio(f)) continue;
            std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(f));
            if (rd == nullptr) continue;
            auto s = std::make_unique<Sample>();
            s->path = f; s->file = f.getFileNameWithoutExtension(); s->name = s->file; s->user = true;
            s->cat = (f.getParentDirectory() == folder || f.getParentDirectory() == userDir()) ? juce::String() : f.getParentDirectory().getFileName();
            if (hadManifest || fromUserDir) { s->fam = "User"; if (s->cat.isEmpty()) s->cat = "Oneshots"; }
            s->dur = juce::jmin(s->maxSec, (double) rd->lengthInSamples / rd->sampleRate);
            s->rootGuess = true;
            const int note = noteFromName(s->file);
            if (note >= 0) { s->root = (float) note; s->rootGuess = false; }
            items.push_back(std::move(s));
        }
    }

    // "Pad_C#3", "pluck A2 dry" -> midi note (C3 = 60, the synth's convention), or -1
    static int noteFromName(const juce::String& name)
    {
        const auto t = juce::StringArray::fromTokens(name.replaceCharacters("_-.,()[]", "        "), " ", "");
        for (auto& w : t)
        {
            if (w.length() < 2 || w.length() > 4) continue;
            const auto up = w.toUpperCase();
            if (up[0] < 'A' || up[0] > 'G') continue;
            static const int semi[7] = { 9, 11, 0, 2, 4, 5, 7 };   // A B C D E F G
            const int sm = semi[up[0] - 'A'];
            int i = 1, acc = 0;
            if (w[i] == '#') { acc = 1; ++i; } else if (w[i] == 'b' && w.length() > 2) { acc = -1; ++i; }
            const auto oct = w.substring(i);
            if (oct.isEmpty() || ! oct.containsOnly("-0123456789") || oct.length() > 2) continue;
            const int o = oct.getIntValue();
            if (o < -2 || o > 8) continue;
            return juce::jlimit(0, 127, 12 * (o + 2) + sm + acc);
        }
        return -1;
    }

    // first sample of the sound, found from a threshold that follows the sound's own level (not from the file start)
    static int findOnset(const std::vector<float>& L, const std::vector<float>& R, double sr)
    {
        const int n = (int) L.size();
        if (n < 256) return 0;
        auto at = [&](int i) { return R.empty() ? std::fabs(L[(size_t) i]) : juce::jmax(std::fabs(L[(size_t) i]), std::fabs(R[(size_t) i])); };
        float pk = 0.f; for (int i = 0; i < n; ++i) pk = juce::jmax(pk, at(i));
        if (pk < 1e-4f) return 0;
        const float thr = juce::jlimit(0.003f, 0.012f, pk * 0.02f);
        int hit = -1;
        for (int i = 0; i < n; ++i) if (at(i) > thr) { hit = i; break; }
        if (hit <= 0) return 0;
        // walk back to where the rise starts, then keep ~1 ms of lead-in
        const int back = (int) (0.005 * sr);
        int st = hit; while (st > 0 && hit - st < back && at(st - 1) > thr * 0.25f) --st;
        st = juce::jmax(0, st - juce::jmax(8, (int) (0.001 * sr)));
        return st < (int) (0.0005 * sr) ? 0 : st;
    }

    void loadOne(Sample& s)
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> rd(fm.createReaderFor(s.path));
        if (rd == nullptr || rd->lengthInSamples < 64) { s.state.store(4); return; }
        int n = (int) juce::jmin<juce::int64>(rd->lengthInSamples, (juce::int64) (s.maxSec * rd->sampleRate));
        juce::AudioBuffer<float> buf((int) juce::jmin<unsigned>(rd->numChannels, 2u), n);
        rd->read(&buf, 0, n, 0, true, true);
        s.sr = (float) rd->sampleRate; s.len = n; s.dur = (double) n / rd->sampleRate;
        s.L.assign(buf.getReadPointer(0), buf.getReadPointer(0) + n);
        if (buf.getNumChannels() > 1) s.R.assign(buf.getReadPointer(1), buf.getReadPointer(1) + n);
        if (! s.R.empty())                                    // out-of-phase / ultra-wide recordings sound hollow and odd: narrow them to a safe width
        {
            double em = 0, es = 0;
            for (int i = 0; i < n; ++i) { const double m = 0.5 * (s.L[(size_t) i] + s.R[(size_t) i]), d = 0.5 * (s.L[(size_t) i] - s.R[(size_t) i]); em += m * m; es += d * d; }
            const double target = em * 0.25;                  // keeps L/R correlation at 0.6 or better
            if (es > target && es > 1e-12)
            {
                const float g = (float) std::sqrt(target / es);
                for (int i = 0; i < n; ++i)
                {
                    const float m = 0.5f * (s.L[(size_t) i] + s.R[(size_t) i]), d = 0.5f * (s.L[(size_t) i] - s.R[(size_t) i]) * g;
                    s.L[(size_t) i] = m + d; s.R[(size_t) i] = m - d;
                }
            }
        }
        if (s.user)
        {
            const int cut = findOnset(s.L, s.R, s.sr);          // detect where the sound really starts
            if (cut > 0 && n - cut > 256)
            {
                s.L.erase(s.L.begin(), s.L.begin() + cut);
                if (! s.R.empty()) s.R.erase(s.R.begin(), s.R.begin() + cut);
                n = s.len = n - cut; s.dur = (double) s.len / s.sr; s.trimSec = (double) cut / s.sr;
                const int fi = juce::jmin(s.len / 2, (int) (0.0008 * s.sr));     // tiny fade-in against clicks
                for (int i = 0; i < fi; ++i) { const float g = (float) i / (float) fi; s.L[(size_t) i] *= g; if (! s.R.empty()) s.R[(size_t) i] *= g; }
            }
            float pk = 0.f;
            for (float v : s.L) pk = juce::jmax(pk, std::fabs(v));
            for (float v : s.R) pk = juce::jmax(pk, std::fabs(v));
            if (pk > 1e-4f) s.gain = juce::jlimit(0.25f, 8.f, 0.8f / pk);       // similar level for every user sound
        }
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
