#pragma once
#include "Params.h"
#include "Samples.h"
#include <cmath>
#include <vector>
#include <cstdint>

namespace hps
{
constexpr int kVoices = 8;
constexpr float kPi = 3.14159265358979f;

inline float polyBlep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}

struct Rng
{
    uint32_t s = 22222u;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.f / 2147483648.f); }
};

struct Ladder
{
    float s[4] { 0, 0, 0, 0 };
    void reset() { for (auto& x : s) x = 0; }
    float process(float x, float fc, float res, float fs)
    {
        fc = juce::jlimit(15.f, 0.45f * fs, fc);
        const float g = std::tan(kPi * fc / fs);
        const float G = g / (1.f + g);
        const float k = res * 3.95f;
        const float c = 1.f - G;
        const float G2 = G * G, G4 = G2 * G2;
        const float S = c * (G2 * G * s[0] + G2 * s[1] + G * s[2] + s[3]);
        float in = std::tanh((x - k * S) / (1.f + k * G4));
        for (int i = 0; i < 4; ++i)
        {
            const float v = (in - s[i]) * G;
            const float y = v + s[i];
            s[i] = y + v;
            in = y;
        }
        return in * (1.f + res * 0.7f);
    }
};

struct Voice
{
    bool active = false, keyDown = false, sustained = false;
    int note = 60;
    float vel = 1.f, curNote = 60.f, ph1 = 0.f, ph2 = 0.f, last2 = 0.f, pan = 0.f;
    float dP = 0.f, dC = 0.f, tP = 0.f, tC = 0.f; int dCnt = 0;   // analog drift state
    uint64_t age = 0;
    Ladder lad, ladS, ladAm, ladAs, ladBm, ladBs;   // the last four feed the per-sample pedal sends
    double pA = 0.0, pB = 0.0; bool doneA = false, doneB = false;
    float rrPitch = 0.f, rrCut = 0.f, rrGain = 1.f, gAv = 1.f, gBv = 0.f;   // round-robin variation + per-voice morph gains
    juce::ADSR amp, flt;
};

// 4-point Hermite read at fractional position
inline float hermite(const std::vector<float>& d, int n, double pos)
{
    const int i = (int) pos; const float f = (float) (pos - i);
    auto at = [&](int k) { return d[(size_t) juce::jlimit(0, n - 1, k)]; };
    const float y0 = at(i - 1), y1 = at(i), y2 = at(i + 1), y3 = at(i + 2);
    const float c0 = y1, c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + c0;
}
// returns mid/side at pos, then advances; sets done at the end of a non-looping sample
inline void playSample(const Sample* s, double& pos, double step, bool loopOn, bool& done, float& mid, float& side)
{
    mid = side = 0.f;
    if (s == nullptr || done) return;
    const float l = hermite(s->L, s->len, pos);
    const float r = s->R.empty() ? l : hermite(s->R, s->len, pos);
    mid = 0.5f * (l + r); side = 0.5f * (l - r);
    pos += step;
    if (step > 0 && loopOn && s->loop) { if (pos >= s->loopE) pos -= (s->loopE - s->loopS); }
    if (pos >= (double) (s->len - 2) || pos < 0.0) done = true;
}

inline float envTime(float v) { return 0.002f * std::pow(3000.f, v); }

class Engine
{
public:
    void prepare(double sr)
    {
        fs = (float) sr;
        for (int i = 0; i < kVoices; ++i)
        {
            v[i] = Voice();
            v[i].amp.setSampleRate(sr);
            v[i].flt.setSampleRate(sr);
            v[i].pan = ((i * 5) % kVoices - kVoices / 2) * 0.07f;
        }
    }

    void setBank(const SampleBank* b) { bank = b; }

    void noteOn(int note, float vel, const Snap& p)
    {
        int idx = -1;
        for (int i = 0; i < kVoices; ++i)
            if (! v[i].active) { idx = i; break; }
        if (idx < 0)
        {
            uint64_t oldest = ~0ull;
            for (int i = 0; i < kVoices; ++i)
                if (v[i].age < oldest) { oldest = v[i].age; idx = i; }
        }
        auto& vo = v[idx];
        const bool fresh = ! vo.active;
        vo.active = true; vo.keyDown = true; vo.sustained = false;
        vo.note = note; vo.vel = vel; vo.age = ++ageCounter;
        vo.curNote = (p.m_glide > 0.01f && lastNote >= 0) ? (float) lastNote : (float) note;
        if (fresh) { vo.ph1 = vo.ph2 = 0.f; vo.lad.reset(); vo.ladS.reset(); }
        vo.rrPitch = rng.next() * p.s_var * 0.14f; vo.rrCut = rng.next() * p.s_var * 0.18f; vo.rrGain = 1.f + rng.next() * p.s_var * 0.12f;
        startSamples(vo, p);
        vo.dP = vo.tP = rng.next(); vo.dC = vo.tC = rng.next(); vo.dCnt = (int) (fs * (0.5f + 0.5f * std::fabs(rng.next())));  // every note a little different
        setEnv(vo, p);
        vo.amp.noteOn();
        vo.flt.noteOn();
        if (activeCount() == 1) lfoFade = 0.f;
        lastNote = note;
    }

    void noteOff(int note, bool sustain)
    {
        for (auto& vo : v)
            if (vo.active && vo.keyDown && vo.note == note)
            {
                vo.keyDown = false;
                if (sustain) vo.sustained = true;
                else { vo.amp.noteOff(); vo.flt.noteOff(); }
            }
    }

    void sustainPedal(bool down)
    {
        if (down) return;
        for (auto& vo : v)
            if (vo.active && vo.sustained && ! vo.keyDown) { vo.sustained = false; vo.amp.noteOff(); vo.flt.noteOff(); }
    }

    void allOff() { for (auto& vo : v) { vo.active = false; vo.amp.reset(); vo.flt.reset(); } }

    int activeCount() const { int n = 0; for (auto& vo : v) n += vo.active ? 1 : 0; return n; }

    struct Taps { float *aL = nullptr, *aR = nullptr, *bL = nullptr, *bR = nullptr; };
    void setBounce(int w, const Sample* s) { bounce[w & 1] = s; }

    // taps (optional): the filtered sample-A and sample-B signals alone, for the pedals' input selectors
    void render(float* L, float* R, int n, const Snap& p, float bend, float wheel, const Taps* taps = nullptr)
    {
        for (auto& vo : v) if (vo.active)
        {
            setEnv(vo, p);
            const float mo = juce::jlimit(0.f, 1.f, p.s_morph + std::max(0.f, vo.vel - 0.7f) * p.m_velo * 0.6f);   // hard hits bring in more of B
            vo.gAv = std::cos(mo * kPi * 0.5f); vo.gBv = std::sin(mo * kPi * 0.5f);
        }

        const float tune = std::round((p.m_tune - 0.5f) * 24.f);   // master tune: whole semitones, +/- 12
        const int o1semi = (int) std::round((p.o1_freq - 0.5f) * 48.f);
        const int o2semi = (int) std::round((p.o2_freq - 0.5f) * 48.f);
        const float fine = (p.o2_fine - 0.5f) * 1.5f;
        const float pw1b = 0.05f + 0.9f * p.o1_pw, pw2b = 0.05f + 0.9f * p.o2_pw;
        const float lfoRate = 0.1f * std::pow(300.f, p.l_rate);
        const float lfoDelay = 0.01f + p.l_delay * 4.f;
        const float glide = p.m_glide < 0.01f ? 0.f : 1.f - std::exp(-1.f / (fs * (0.01f + 0.8f * p.m_glide * p.m_glide)));
        const float baseCut = 20.f * std::pow(2.f, p.f_cut * 10.f);
        const float master = p.m_vol * p.m_vol * 0.9f;
        const Sample* sA = smp(p.s_a); const Sample* sB = smp(p.s_b);
        const float sLvl = p.s_lvl * 0.9f;
        const bool useSmp = sLvl > 0.001f && (sA != nullptr || sB != nullptr);
        const bool rev = p.s_rev > 0.5f, loopOn = p.s_loop > 0.5f && ! rev, kbdT = p.s_kbd > 0.5f;
        const float tuneB = std::round((p.s_tune - 0.5f) * 48.f);
        const bool oscSilent = p.mx_o1 < 0.001f && p.mx_o2 < 0.001f && p.mx_noise < 0.001f;
        const float drv = 1.f + p.m_drive * 3.5f, drvComp = 1.f / (1.f + p.m_drive * 1.1f);

        for (int i = 0; i < n; ++i)
        {
            // LFO / wheel-mod source
            lfoPh += lfoRate / fs; if (lfoPh >= 1.f) lfoPh -= 1.f;
            float lfo = 0.f;
            if (p.l_tri > 0.5f) lfo += 1.f - 4.f * std::fabs(lfoPh - 0.5f) * 1.f + 0.f;
            if (p.l_saw > 0.5f) lfo += 1.f - 2.f * lfoPh;
            if (p.l_sq > 0.5f) lfo += lfoPh < 0.5f ? 1.f : -1.f;
            lfo = juce::jlimit(-1.f, 1.f, lfo);
            lfoFade = std::min(1.f, lfoFade + 1.f / (fs * lfoDelay));
            const float nz = rng.next();
            nzLp += (nz - nzLp) * 0.15f;
            const float src = ((1.f - p.w_mix) * lfo * lfoFade + p.w_mix * nzLp * 2.5f);
            const float wm = src * p.w_amt * (wheel + p.w_auto);

            float outL = 0.f, outR = 0.f;
            for (auto& vo : v)
            {
                if (! vo.active) continue;

                const float aE = vo.amp.getNextSample();
                const float fE = vo.flt.getNextSample();
                if (! vo.amp.isActive()) { vo.active = false; continue; }

                if (glide > 0.f) vo.curNote += ((float) vo.note - vo.curNote) * glide; else vo.curNote = (float) vo.note;

                // analog drift: slow random walk of pitch and cutoff per voice
                if (--vo.dCnt <= 0) { vo.tP = rng.next(); vo.tC = rng.next(); vo.dCnt = (int) (fs * (0.5f + 0.9f * std::fabs(rng.next()))); }
                vo.dP += (vo.tP - vo.dP) * 0.00012f; vo.dC += (vo.tC - vo.dC) * 0.00012f;
                const float dr = p.m_drift;

                // poly-mod source
                const float pm = p.pm_env * fE + p.pm_osc * vo.last2;

                float s1 = vo.curNote + vo.rrPitch + tune + bend * 2.f + o1semi + vo.dP * dr * 0.22f + (p.pm_f1 > 0.5f ? pm * 24.f : 0.f) + (p.w_f1 > 0.5f ? wm * 3.f : 0.f);
                float s2 = (p.o2_kbd > 0.5f ? vo.curNote : 60.f) + vo.rrPitch + tune + bend * 2.f + o2semi + fine - vo.dP * dr * 0.13f + vo.dC * dr * 0.1f + (p.pm_f2 > 0.5f ? pm * 24.f : 0.f) + (p.w_f2 > 0.5f ? wm * 3.f : 0.f);
                const float f1 = 440.f * std::exp2((s1 - 69.f) / 12.f);
                float f2 = 440.f * std::exp2((s2 - 69.f) / 12.f);
                if (p.o2_lo > 0.5f) f2 = 0.2f * std::pow(250.f, p.o2_freq) * std::exp2(fine / 12.f);

                const float pw1 = juce::jlimit(0.05f, 0.95f, pw1b + (p.pm_p1 > 0.5f ? pm * 0.4f : 0.f) + (p.w_p1 > 0.5f ? wm * 0.4f : 0.f));
                const float pw2 = juce::jlimit(0.05f, 0.95f, pw2b + (p.pm_p2 > 0.5f ? pm * 0.4f : 0.f) + (p.w_p2 > 0.5f ? wm * 0.4f : 0.f));

                const float d1 = juce::jlimit(1e-5f, 0.45f, f1 / fs), d2 = juce::jlimit(1e-5f, 0.45f, f2 / fs);
                vo.ph1 += d1;
                bool wrapped = false;
                if (vo.ph1 >= 1.f) { vo.ph1 -= 1.f; wrapped = true; }
                vo.ph2 += d2;
                if (vo.ph2 >= 1.f) vo.ph2 -= 1.f;
                if (wrapped && p.o1_sync > 0.5f) vo.ph2 = std::fmod(vo.ph1 * (d2 / d1), 1.f);

                float o1 = 0.f, o2 = 0.f;
                if (p.o1_saw > 0.5f) o1 += 2.f * vo.ph1 - 1.f - polyBlep(vo.ph1, d1);
                if (p.o1_pulse > 0.5f)
                    o1 += (vo.ph1 < pw1 ? 1.f : -1.f) + polyBlep(vo.ph1, d1) - polyBlep(std::fmod(vo.ph1 + 1.f - pw1, 1.f), d1);
                if (p.o2_saw > 0.5f) o2 += 2.f * vo.ph2 - 1.f - polyBlep(vo.ph2, d2);
                if (p.o2_tri > 0.5f) o2 += 2.f * std::fabs(2.f * vo.ph2 - 1.f) - 1.f;
                if (p.o2_pulse > 0.5f)
                    o2 += (vo.ph2 < pw2 ? 1.f : -1.f) + polyBlep(vo.ph2, d2) - polyBlep(std::fmod(vo.ph2 + 1.f - pw2, 1.f), d2);
                o1 *= 0.6f; o2 *= 0.6f;
                vo.last2 = o2;

                float mix = o1 * p.mx_o1 + o2 * p.mx_o2 + nz * p.mx_noise * 0.6f, mixS = 0.f;
                float mA = 0.f, sdA = 0.f, mB = 0.f, sdB = 0.f;
                if (useSmp)
                {
                    const float modSemi = s1 - vo.curNote - (float) o1semi;   // includes round-robin pitch   // tune, bend, drift, poly-mod, wheel
                    if (sA) playSample(sA, vo.pA, (rev ? -1.0 : 1.0) * (double) std::exp2((modSemi + (kbdT ? vo.curNote - sA->root : 0.f)) / 12.f) * (double) (sA->sr / fs), loopOn, vo.doneA, mA, sdA);
                    if (sB) playSample(sB, vo.pB, (rev ? -1.0 : 1.0) * (double) std::exp2((modSemi + tuneB + (kbdT ? vo.curNote - sB->root : 0.f)) / 12.f) * (double) (sB->sr / fs), loopOn, vo.doneB, mB, sdB);
                    mix += (mA * vo.gAv + mB * vo.gBv) * sLvl;
                    mixS = (sdA * vo.gAv + sdB * vo.gBv) * sLvl;
                    if (oscSilent && (vo.doneA || ! sA) && (vo.doneB || ! sB)) { vo.active = false; continue; }
                }

                float oct = p.f_env * 7.f * fE
                          + p.f_kbd * (vo.curNote - 60.f) / 12.f
                          + (p.pm_filt > 0.5f ? pm * 5.f : 0.f)
                          + (p.w_filt > 0.5f ? wm * 4.f : 0.f)
                          + vo.dC * dr * 0.35f
                          + vo.rrCut + (vo.vel - 0.75f) * p.m_velo * 2.5f;
                const float cut = baseCut * std::exp2(oct);
                const float vg = aE * (0.4f + 0.6f * vo.vel) * vo.rrGain;
                const float y = vo.lad.process(mix, cut, p.f_res, fs) * vg;
                const float ys = useSmp ? vo.ladS.process(mixS, cut, p.f_res, fs) * vg : 0.f;

                outL += (y + ys) * (1.f - vo.pan);
                outR += (y - ys) * (1.f + vo.pan);
                if (taps != nullptr && useSmp)
                {
                    const float ts = master * 0.95f * drv * drvComp;
                    const float ya = vo.ladAm.process(mA * vo.gAv * sLvl, cut, p.f_res, fs) * vg * ts, yas = vo.ladAs.process(sdA * vo.gAv * sLvl, cut, p.f_res, fs) * vg * ts;
                    const float yb = vo.ladBm.process(mB * vo.gBv * sLvl, cut, p.f_res, fs) * vg * ts, ybs = vo.ladBs.process(sdB * vo.gBv * sLvl, cut, p.f_res, fs) * vg * ts;
                    taps->aL[i] += (ya + yas) * (1.f - vo.pan); taps->aR[i] += (ya - yas) * (1.f + vo.pan);
                    taps->bL[i] += (yb + ybs) * (1.f - vo.pan); taps->bR[i] += (yb - ybs) * (1.f + vo.pan);
                }
            }
            L[i] += std::tanh(outL * master * 0.95f * drv) * drvComp;
            R[i] += std::tanh(outR * master * 0.95f * drv) * drvComp;
        }
    }

private:
    const Sample* smp(float v) const
    {
        const int i = (int) std::round(v * kSampleDiv);
        if (i >= kBounceA) return bounce[i - kBounceA];
        return bank ? bank->get(i) : nullptr;
    }
    void startSamples(Voice& vo, const Snap& p)
    {
        auto st = [&](const Sample* s, double& pos, bool& done)
        {
            done = (s == nullptr);
            if (s == nullptr) return;
            if (p.s_rev > 0.5f) pos = (double) (s->len - 3) - (double) p.s_start * 0.6 * s->len;
            else pos = (double) p.s_start * 0.6 * s->len + (double) (0.5f + 0.5f * rng.next()) * p.s_var * 0.006 * s->len;
        };
        st(smp(p.s_a), vo.pA, vo.doneA);
        st(smp(p.s_b), vo.pB, vo.doneB);
    }

    void setEnv(Voice& vo, const Snap& p)
    {
        juce::ADSR::Parameters a { envTime(p.a_a), envTime(p.a_d), p.a_s, envTime(p.a_r) };
        juce::ADSR::Parameters f { envTime(p.f_a), envTime(p.f_d), p.f_s, envTime(p.f_r) };
        vo.amp.setParameters(a);
        vo.flt.setParameters(f);
    }

    float fs = 44100.f, lfoPh = 0.f, lfoFade = 1.f, nzLp = 0.f;
    int lastNote = -1;
    uint64_t ageCounter = 0;
    const SampleBank* bank = nullptr;
    const Sample* bounce[2] = { nullptr, nullptr };
    Rng rng;
    Voice v[kVoices];
};
} // namespace hps

#include "Pedals.h"
