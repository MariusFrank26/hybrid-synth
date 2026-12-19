#pragma once
#include <juce_core/juce_core.h>
#include <atomic>
#include <mutex>
#include <thread>

// Update check against the GitHub releases of the project. One check per session, on a background thread.
// If a newer release with an installer for this system exists, `available()` turns true.
// download() fetches the installer into the Downloads folder and starts it (the host should be closed first).
#ifndef HPS_VERSION
 #define HPS_VERSION "0.0.0"
#endif
namespace hps
{
class Updater
{
public:
    static Updater& get() { static Updater* u = new Updater(); return *u; }   // lives until the process ends

    bool available() const { return found.load() && ! dismissed.load(); }
    bool started() const { return installerStarted.load(); }
    void dismiss() { dismissed = true; }
    juce::String newVersion() const { std::lock_guard<std::mutex> l(mx); return ver; }
    bool busy() const { return working.load(); }
    juce::String status() const { std::lock_guard<std::mutex> l(mx); return msg; }

    void check()
    {
        if (checked.exchange(true)) return;
        run([this] {
            juce::URL u("https://api.github.com/repos/MariusFrank26/hybrid-synth/releases/latest");
            auto in = u.createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                              .withExtraHeaders("User-Agent: Rodeo\r\nAccept: application/vnd.github+json")
                                              .withConnectionTimeoutMs(6000).withNumRedirectsToFollow(4));
            if (in == nullptr) return;
            auto js = juce::JSON::parse(in->readEntireStreamAsString());
            const auto tag = js["tag_name"].toString().trimCharactersAtStart("vV");
            if (tag.isEmpty() || ! newer(tag, HPS_VERSION)) return;
#if JUCE_WINDOWS
            const juce::String ext = ".exe";
#elif JUCE_MAC
            const juce::String ext = ".pkg";
#else
            const juce::String ext = ".none";
#endif
            if (auto* as = js["assets"].getArray())
                for (auto& a : *as)
                    if (a["name"].toString().endsWithIgnoreCase(ext))
                    {
                        std::lock_guard<std::mutex> l(mx);
                        ver = tag; url = a["browser_download_url"].toString(); name = a["name"].toString();
                        found = true; return;
                    }
        });
    }

    // downloads the installer and starts it; call from the message thread, returns at once
    void download()
    {
        if (! found.load() || working.load() || installerStarted.load()) return;
        run([this] {
            juce::String u, n; { std::lock_guard<std::mutex> l(mx); u = url; n = name; msg = "Downloading..."; }
            auto in = juce::URL(u).createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                                         .withExtraHeaders("User-Agent: Rodeo\r\n").withConnectionTimeoutMs(15000).withNumRedirectsToFollow(6));
            auto dest = juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Downloads").getChildFile(n);
            if (! dest.getParentDirectory().isDirectory()) dest = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(n);
            bool ok = false;
            if (in != nullptr)
            {
                dest.deleteFile();
                if (auto out = dest.createOutputStream())
                {
                    char buf[65536]; int got;
                    while ((got = in->read(buf, (int) sizeof(buf))) > 0) out->write(buf, (size_t) got);
                    out->flush(); ok = dest.getSize() > 100000;
                }
            }
            std::lock_guard<std::mutex> l(mx);
            if (ok) { msg = "Restart your DAW now please"; installerStarted = true; dest.startAsProcess(); }
            else msg = "Download failed";
        });
    }

private:
    std::atomic<bool> checked { false }, found { false }, working { false }, dismissed { false }, installerStarted { false };
    mutable std::mutex mx;
    juce::String ver, url, name, msg;
    std::thread th;

    void run(std::function<void()> f)
    {
        working = true;
        std::thread([this, f] { f(); working = false; }).detach();
    }
    static bool newer(const juce::String& a, const juce::String& b)
    {
        auto pa = juce::StringArray::fromTokens(a, ".", ""), pb = juce::StringArray::fromTokens(b, ".", "");
        for (int i = 0; i < 3; ++i) { const int x = pa[i].getIntValue(), y = pb[i].getIntValue(); if (x != y) return x > y; }
        return false;
    }
};
}
