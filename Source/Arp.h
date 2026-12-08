#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include <algorithm>
#include <cmath>

namespace hps
{
// MIDI arpeggiator: turns the held notes into a timed note stream (it runs before the synth engine).
// While the host transport runs the steps are locked to the host grid, otherwise it free-runs at the host tempo (120 bpm if unknown).
class Arp
{
public:
    struct Settings { bool on = false, hold = false; int mode = 0, rate = 3, oct = 0; float gate = .6f, swing = 0.f; bool step[8] = { true, true, true, true, true, true, true, true }; };

    static double stepBeats(int rate)
    {
        static const double b[6] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
        return b[juce::jlimit(0, 5, rate)];
    }

    void reset() { held.clear(); sounding.clear(); idx = 0; dir = 1; stepNo = 0; physical = 0; running = false; offAt = -1.0; }
    int currentStep() const { return shownStep.load(); }      // 0..7 of the step that just played, -1 = idle

    // in: incoming events; out: events for the synth. ppq < 0: transport stopped / unknown.
    void process(const juce::MidiBuffer& in, juce::MidiBuffer& out, int n, double sr, double bpm, double ppq, const Settings& s)
    {
        if (! s.on)
        {
            if (wasOn) { silence(out, 0, 0.0); held.clear(); physical = 0; running = false; shownStep = -1; }
            wasOn = false; out.addEvents(in, 0, n, 0); return;
        }
        wasOn = true;
        sampleRate = sr;
        spb = sr * 60.0 / juce::jmax(20.0, bpm);
        sb = stepBeats(s.rate); stepLen = spb * sb;
        blockStart = clock; blockLen = n;
        gridPpq = ppq;
        if (running && ppq >= 0.0)
        {   // follow the host grid (tempo changes, loops, jumps)
            if (gridStart < 0.0) gridStart = std::floor(ppq / sb) * sb;
            const double k = std::ceil((ppq - gridStart) / sb - 1e-6);
            if (std::abs(k - (double) stepNo) > 1.0) stepNo = (long) juce::jmax(0.0, k);
            baseT = clock + (gridStart + (double) stepNo * sb - ppq) * spb;
        }
        for (const auto meta : in)
        {
            runUntil(out, clock + meta.samplePosition, s);
            const auto m = meta.getMessage();
            if (m.isNoteOn()) noteOn(m.getNoteNumber(), m.getVelocity(), s, clock + meta.samplePosition);
            else if (m.isNoteOff()) noteOff(m.getNoteNumber(), s, out, clock + meta.samplePosition);
            else if (m.isAllNotesOff() || m.isAllSoundOff()) { silence(out, meta.samplePosition, 0.0); held.clear(); physical = 0; running = false; out.addEvent(m, meta.samplePosition); }
            else out.addEvent(m, meta.samplePosition);          // wheels, sustain pedal ...
        }
        runUntil(out, clock + n, s);
        clock += n;
    }

private:
    struct Held { int note, vel; };
    std::vector<Held> held;
    std::vector<int> sounding;
    int idx = 0, dir = 1, physical = 0;
    long stepNo = 0;
    double clock = 0.0, blockStart = 0.0, nextAt = 0.0, baseT = 0.0, offAt = -1.0, spb = 24000.0, sb = .25, stepLen = 6000.0, gridPpq = -1.0, gridStart = -1.0;
    int blockLen = 0;
    double sampleRate = 48000.0;
    bool running = false, wasOn = false;
    std::atomic<int> shownStep { -1 };
    juce::Random rnd;

    int pos(double t) const { return juce::jlimit(0, juce::jmax(0, blockLen - 1), (int) std::floor(t - blockStart)); }
    void silence(juce::MidiBuffer& out, int at, double)
    {
        for (int nn : sounding) out.addEvent(juce::MidiMessage::noteOff(1, nn), at);
        sounding.clear(); offAt = -1.0;
    }
    double swingOffset(long k, const Settings& s) const { return (k & 1) ? (double) s.swing * 0.33 * stepLen : 0.0; }

    void noteOn(int note, int vel, const Settings& s, double t)
    {
        if (s.hold && physical == 0) held.clear();         // a new chord replaces the held one
        ++physical;
        for (auto& h : held) if (h.note == note) { h.vel = vel; return; }
        held.push_back({ note, vel });
        if (! running)
        {
            running = true; stepNo = 0; idx = 0; dir = 1; gridStart = -1.0;
            if (gridPpq >= 0.0)                              // transport running: start on the next grid step
            {
                const double q = gridPpq / sb + (t - clock) / stepLen;
                gridStart = std::ceil(q - 1e-6) * sb;
                baseT = t + (gridStart - gridPpq - (t - clock) / spb) * spb;
            }
            else baseT = t + 0.012 * sampleRate;           // short grace so a chord arrives complete
        }
    }
    void noteOff(int note, const Settings& s, juce::MidiBuffer& out, double t)
    {
        physical = juce::jmax(0, physical - 1);
        if (! s.hold)
            for (size_t i = 0; i < held.size(); ++i) if (held[i].note == note) { held.erase(held.begin() + (long) i); break; }
        if (held.empty()) { silence(out, pos(t), 0.0); running = false; shownStep = -1; }
    }

    void runUntil(juce::MidiBuffer& out, double T, const Settings& s)
    {
        for (int guard = 0; guard < 256; ++guard)
        {
            const double stepT = running ? baseT + swingOffset(stepNo, s) : 1e300;
            const double offT = (offAt >= 0.0 && ! sounding.empty()) ? offAt : 1e300;
            if (offT < stepT && offT < T) { for (int nn : sounding) out.addEvent(juce::MidiMessage::noteOff(1, nn), pos(offT)); sounding.clear(); offAt = -1.0; continue; }
            if (stepT < T) { fire(out, stepT, s); baseT += stepLen; ++stepNo; continue; }
            break;
        }
    }

    void fire(juce::MidiBuffer& out, double t, const Settings& s)
    {
        for (int nn : sounding) out.addEvent(juce::MidiMessage::noteOff(1, nn), pos(t));
        sounding.clear(); offAt = -1.0;
        if (held.empty()) { running = false; return; }
        shownStep = (int) (stepNo & 7);
        if (! s.step[stepNo & 7]) return;                    // rest
        std::vector<Held> base = held;
        if (s.mode != 4 && s.mode != 5) std::sort(base.begin(), base.end(), [](const Held& a, const Held& b) { return a.note < b.note; });
        const int octs = juce::jlimit(1, 4, s.oct + 1);
        const double end = t + stepLen * juce::jlimit(.05f, 1.f, s.gate) - 1.0;
        if (s.mode == 5)                                      // chord: everything at once (octaves stack on top)
        {
            for (int o = 0; o < octs; ++o)
                for (auto& h : base) if (h.note + 12 * o <= 127) { out.addEvent(juce::MidiMessage::noteOn(1, h.note + 12 * o, (juce::uint8) h.vel), pos(t)); sounding.push_back(h.note + 12 * o); }
            offAt = end; return;
        }
        std::vector<Held> seq;
        for (int o = 0; o < octs; ++o) for (auto& h : base) if (h.note + 12 * o <= 127) seq.push_back({ h.note + 12 * o, h.vel });
        const int n = (int) seq.size(); if (n == 0) return;
        int i;
        if (s.mode == 3) i = rnd.nextInt(n);
        else if (s.mode == 1) { i = n - 1 - (idx % n); ++idx; }
        else if (s.mode == 2)                                  // up / down, ends are not repeated
        {
            if (n == 1) i = 0;
            else { idx = juce::jlimit(0, n - 1, idx); i = idx; if (idx >= n - 1) dir = -1; else if (idx <= 0) dir = 1; idx += dir; }
        }
        else { i = idx % n; ++idx; }                           // up / played order
        out.addEvent(juce::MidiMessage::noteOn(1, seq[(size_t) i].note, (juce::uint8) seq[(size_t) i].vel), pos(t));
        sounding.push_back(seq[(size_t) i].note); offAt = end;
    }
};
} // namespace hps
