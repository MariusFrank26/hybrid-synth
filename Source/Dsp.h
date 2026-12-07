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
    Ladder lad, ladS;
    double pA = 0.0, pB = 0.0; bool doneA = false, doneB = false;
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

    void render(float* L, float* R, int n, const Snap& p, float bend, float wheel)
    {
        for (auto& vo : v) if (vo.active) setEnv(vo, p);

        const float tune = (p.m_tune - 0.5f) * 2.f;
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
        const float gA = std::cos(p.s_morph * kPi * 0.5f), gB = std::sin(p.s_morph * kPi * 0.5f), sLvl = p.s_lvl * 0.9f;
        const bool useSmp = sLvl > 0.001f && (sA != nullptr || sB != nullptr);
        const bool rev = p.s_rev > 0.5f, loopOn = p.s_loop > 0.5f && ! rev, kbdT = p.s_kbd > 0.5f;
        const float tuneB = (p.s_tune - 0.5f) * 48.f;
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

                float s1 = vo.curNote + tune + bend * 2.f + o1semi + vo.dP * dr * 0.22f + (p.pm_f1 > 0.5f ? pm * 24.f : 0.f) + (p.w_f1 > 0.5f ? wm * 3.f : 0.f);
                float s2 = (p.o2_kbd > 0.5f ? vo.curNote : 60.f) + tune + bend * 2.f + o2semi + fine - vo.dP * dr * 0.13f + vo.dC * dr * 0.1f + (p.pm_f2 > 0.5f ? pm * 24.f : 0.f) + (p.w_f2 > 0.5f ? wm * 3.f : 0.f);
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
                if (useSmp)
                {
                    const float modSemi = s1 - vo.curNote - (float) o1semi;   // tune, bend, drift, poly-mod, wheel
                    float mA = 0.f, sdA = 0.f, mB = 0.f, sdB = 0.f;
                    if (sA) playSample(sA, vo.pA, (rev ? -1.0 : 1.0) * (double) std::exp2((modSemi + (kbdT ? vo.curNote - sA->root : 0.f)) / 12.f) * (double) (sA->sr / fs), loopOn, vo.doneA, mA, sdA);
                    if (sB) playSample(sB, vo.pB, (rev ? -1.0 : 1.0) * (double) std::exp2((modSemi + tuneB + (kbdT ? vo.curNote - sB->root : 0.f)) / 12.f) * (double) (sB->sr / fs), loopOn, vo.doneB, mB, sdB);
                    mix += (mA * gA + mB * gB) * sLvl;
                    mixS = (sdA * gA + sdB * gB) * sLvl;
                    if (oscSilent && (vo.doneA || ! sA) && (vo.doneB || ! sB)) { vo.active = false; continue; }
                }

                float oct = p.f_env * 7.f * fE
                          + p.f_kbd * (vo.curNote - 60.f) / 12.f
                          + (p.pm_filt > 0.5f ? pm * 5.f : 0.f)
                          + (p.w_filt > 0.5f ? wm * 4.f : 0.f)
                          + vo.dC * dr * 0.35f;
                const float cut = baseCut * std::exp2(oct);
                const float vg = aE * (0.4f + 0.6f * vo.vel);
                const float y = vo.lad.process(mix, cut, p.f_res, fs) * vg;
                const float ys = useSmp ? vo.ladS.process(mixS, cut, p.f_res, fs) * vg : 0.f;

                outL += (y + ys) * (1.f - vo.pan);
                outR += (y - ys) * (1.f + vo.pan);
            }
            L[i] += std::tanh(outL * master * 0.95f * drv) * drvComp;
            R[i] += std::tanh(outR * master * 0.95f * drv) * drvComp;
        }
    }

private:
    const Sample* smp(float v) const { return bank ? bank->get((int) std::round(v * kSampleDiv)) : nullptr; }
    void startSamples(Voice& vo, const Snap& p)
    {
        auto st = [&](const Sample* s, double& pos, bool& done)
        {
            done = (s == nullptr);
            if (s == nullptr) return;
            if (p.s_rev > 0.5f) pos = (double) (s->len - 3) - (double) p.s_start * 0.6 * s->len;
            else pos = (double) p.s_start * 0.6 * s->len;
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
    Rng rng;
    Voice v[kVoices];
};

//==================================================================== pedals
struct FxMod { float mix = 0.f, pitch = 0.f, tone = 0.f; };
inline float toneCoef(float t) { t = juce::jlimit(0.f, 1.f, t); return 0.12f + 0.88f * t * t * t; }

struct DriftFx
{
    std::vector<float> bl, br;
    int w = 0, size = 0;
    float fs = 44100.f, lpl = 0, lpr = 0, ph = 0, tsm = 0.3f, rnd = 0, rndT = 0, wet = 0.f;
    Rng rng;
    void prepare(float sr) { fs = sr; size = (int) (sr * 2.6f); bl.assign((size_t) size, 0.f); br = bl; w = 0; }
    float rd(const std::vector<float>& b, float d) const
    {
        float pos = (float) w - d; while (pos < 0) pos += (float) size;
        int i0 = (int) pos; float fr = pos - (float) i0; int i1 = (i0 + 1) % size;
        return b[(size_t) (i0 % size)] * (1.f - fr) + b[(size_t) i1] * fr;
    }
    void process(float& l, float& r, const Snap& p, const FxMod& m)
    {
        const bool on = p.d_on > 0.5f;
        const int tail = (int) p.d_tail; // 0 cut 1 trail 2 freeze
        const float target = 0.04f * std::pow(25.f, p.d_time) * (1.f + m.pitch * 0.02f);
        tsm += (target - tsm) * 0.0004f;
        ph += (((int) p.d_wave == 2) ? 2.5f : 0.7f) / fs; if (ph >= 1.f) { ph -= 1.f; rndT = rng.next(); }
        rnd += (rndT - rnd) * 0.0008f;
        float wv = ((int) p.d_wave == 0) ? std::sin(2.f * kPi * ph) : ((int) p.d_wave == 1 ? 1.f - 4.f * std::fabs(ph - 0.5f) : rnd);
        const float d = juce::jlimit(32.f, (float) size - 4.f, (tsm + wv * p.d_wob * 0.006f) * fs);
        float yl = rd(bl, d), yr = rd(br, juce::jmin(d * 1.11f, (float) size - 4.f));

        const bool frozen = ! on && tail == 2;
        float fb = frozen ? 1.f : p.d_rep * 0.93f;
        const float lpc = frozen ? 1.f : 0.08f + 0.6f * toneCoef(p.p_tone + m.tone);
        lpl += (yl - lpl) * lpc; lpr += (yr - lpr) * lpc;
        const float inGain = on ? 1.f : 0.f;
        bl[(size_t) w] = std::tanh(l * inGain + lpl * fb);
        br[(size_t) w] = std::tanh(r * inGain + lpr * fb);
        w = (w + 1) % size;

        const float wetTarget = (on || tail != 0) ? 1.f : 0.f;
        wet += (wetTarget - wet) * 0.002f;
        if (wet < 0.0005f && wetTarget == 0.f) { std::fill(bl.begin(), bl.end(), 0.f); std::fill(br.begin(), br.end(), 0.f); }
        const float mix = juce::jmax(0.f, p.d_mix * (1.f + m.mix)) * wet;
        l = l * (1.f - mix * 0.4f) + yl * mix * 1.2f;
        r = r * (1.f - mix * 0.4f) + yr * mix * 1.2f;
    }
};

struct GrainFx
{
    struct G { bool on = false; float pos = 0, inc = 1, age = 0, len = 1, pl = 1, pr = 1; };
    std::vector<float> bl, br;
    int size = 0, w = 0;
    float fs = 44100.f, acc = 0.f;
    G g[48];
    float fl = 0.f, fr2 = 0.f;
    Rng rng;
    void prepare(float sr) { fs = sr; size = (int) (sr * 3.f); bl.assign((size_t) size, 0.f); br = bl; w = 0; for (auto& x : g) x.on = false; }
    float rd(const std::vector<float>& b, float pos) const
    {
        while (pos < 0.f) pos += (float) size;
        while (pos >= (float) size) pos -= (float) size;
        const int i0 = (int) pos; const float fr = pos - (float) i0; const int i1 = (i0 + 1) % size;
        return b[(size_t) i0] * (1.f - fr) + b[(size_t) i1] * fr;
    }
    void process(float& l, float& r, const Snap& p, const FxMod& m)
    {
        if (p.gr_hold < 0.5f) { bl[(size_t) w] = l; br[(size_t) w] = r; w = (w + 1) % size; }
        if (p.gr_on < 0.5f) { for (auto& x : g) x.on = false; return; }

        const float len = fs * 0.02f * std::pow(15.f, p.gr_size);
        const float dens = 4.f + p.gr_dens * 60.f;
        acc += dens / fs;
        if (acc >= 1.f)
        {
            acc -= 1.f;
            for (auto& x : g)
                if (! x.on)
                {
                    static const float st[4] = { -12.f, 0.f, 7.f, 12.f };
                    const float delay = fs * (0.06f + p.gr_scat * 0.9f * (rng.next() * 0.5f + 0.5f));
                    const float semis = st[juce::jlimit(0, 3, (int) p.gr_pitch)] + p.gr_scat * 5.f * rng.next() + m.pitch * 0.5f;
                    float inc = std::exp2(semis / 12.f);
                    const int dir = (int) p.gr_dir;
                    const bool rev = dir == 1 || (dir == 2 && rng.next() < 0.f);
                    x.pos = (float) w - delay + (rev ? len * inc : 0.f);
                    x.inc = rev ? -inc : inc;
                    x.age = 0.f; x.len = len; x.on = true;
                    const float pan = rng.next() * 0.6f;
                    x.pl = 1.f - pan; x.pr = 1.f + pan;
                    break;
                }
        }
        float yl = 0.f, yr = 0.f;
        for (auto& x : g)
        {
            if (! x.on) continue;
            const float sn = std::sin(kPi * x.age / x.len);
            const float win = sn * sn;
            yl += rd(bl, x.pos) * win * x.pl;
            yr += rd(br, x.pos) * win * x.pr;
            x.pos += x.inc; x.age += 1.f;
            if (x.age >= x.len) x.on = false;
        }
        const float overlap = dens * len / fs;
        const float gain = 1.f / std::max(1.f, std::sqrt(overlap));
        const float tc = toneCoef(p.p_tone + m.tone);
        fl += (yl * gain - fl) * tc; fr2 += (yr * gain - fr2) * tc;
        const float gm = juce::jlimit(0.f, 1.2f, p.gr_mix * (1.f + m.mix));
        l = l * (1.f - gm * 0.4f) + fl * gm * 1.6f;
        r = r * (1.f - gm * 0.4f) + fr2 * gm * 1.6f;
    }
};

struct ShiftFx
{
    std::vector<float> bl, br;
    int size = 0, w = 0;
    float fs = 44100.f, p1 = 0.f, semi = 0.f, ramp = 0.f, rdir = 1.f, lastL = 0.f, lastR = 0.f, fL = 0.f, fR = 0.f;
    bool prevRamp = false;
    void prepare(float sr) { fs = sr; size = 1 << 17; bl.assign((size_t) size, 0.f); br = bl; w = 0; }
    float rd(const std::vector<float>& b, float d) const
    {
        float pos = (float) w - d; while (pos < 0) pos += (float) size;
        int i0 = (int) pos & (size - 1); float fr = pos - std::floor(pos); int i1 = (i0 + 1) & (size - 1);
        return b[(size_t) i0] * (1.f - fr) + b[(size_t) i1] * fr;
    }
    void process(float& l, float& r, const Snap& p, const FxMod& m)
    {
        const bool on = p.sh_on > 0.5f;
        const float fb = on ? std::min(0.85f, p.sh_rep * 0.9f) : 0.f;
        bl[(size_t) w] = std::tanh(l + lastL * fb); br[(size_t) w] = std::tanh(r + lastR * fb);
        w = (w + 1) & (size - 1);
        if (! on) { semi *= 0.999f; lastL = lastR = 0.f; return; }

        const int range = (int) p.sh_range; // 0 -oct 1 5th 2 +oct
        float target = range == 0 ? -12.f * p.sh_pitch : (range == 1 ? (p.sh_pitch - 0.5f) * 14.f : 12.f * p.sh_pitch);

        if (p.sh_rampon > 0.5f)
        {
            if (! prevRamp) { ramp = 0.f; rdir = 1.f; }
            const float rate = 1.f / (fs * (0.3f + 9.7f * p.sh_ramp));
            ramp += rate * rdir;
            const int sw = (int) p.sh_sweep; // 0 up 1 both 2 down
            if (sw == 1) { if (ramp >= 1.f) { ramp = 1.f; rdir = -1.f; } if (ramp <= 0.f) { ramp = 0.f; rdir = 1.f; } }
            else if (ramp >= 1.f) ramp = 0.f;
            const float f = sw == 2 ? 1.f - ramp : ramp;
            target *= f;
        }
        target += m.pitch;
        prevRamp = p.sh_rampon > 0.5f;

        const float sl = p.sh_glide < 0.01f ? 1.f : 1.f - std::exp(-1.f / (fs * (0.001f + 0.6f * p.sh_glide)));
        semi += (target - semi) * sl;
        const float ratio = std::exp2(semi / 12.f);
        const float W = 0.09f * fs;
        p1 += (1.f - ratio) / W;
        p1 -= std::floor(p1);
        const float p2 = std::fmod(p1 + 0.5f, 1.f);
        const float s1 = std::sin(kPi * p1), s2 = std::sin(kPi * p2);
        const float w1 = s1 * s1, w2 = s2 * s2;
        const float base = (0.03f + p.sh_time * 0.9f) * fs;
        const float yl = rd(bl, base + p1 * W + 2.f) * w1 + rd(bl, base + p2 * W + 2.f) * w2;
        const float yr = rd(br, base + p1 * W + 2.f) * w1 + rd(br, base + p2 * W + 2.f) * w2;
        const float tc = toneCoef(p.p_tone + m.tone);
        fL += (yl - fL) * tc; fR += (yr - fR) * tc;
        lastL = fL; lastR = fR;
        const float sm = juce::jlimit(0.f, 1.2f, p.sh_mix * (1.f + m.mix));
        l = l * (1.f - sm * 0.5f) + fL * sm;
        r = r * (1.f - sm * 0.5f) + fR * sm;
    }
};

struct PedalChain
{
    DriftFx drift; GrainFx grain; ShiftFx shift;
    float spaceMod = 0.f, mph = 0.f, fsr = 44100.f;
    void prepare(double sr) { fsr = (float) sr; drift.prepare((float) sr); grain.prepare((float) sr); shift.prepare((float) sr); }
    void process(float* L, float* R, int n, const Snap& p)
    {
        const float rate = 0.05f * std::pow(160.f, p.p_rate);   // 0.05 .. 8 Hz
        const int dest = (int) p.p_dest;
        for (int i = 0; i < n; ++i)
        {
            mph += rate / fsr; if (mph >= 1.f) mph -= 1.f;
            const float lf = std::sin(2.f * kPi * mph) * p.p_depth;
            FxMod m;
            if (dest == 0) m.mix = lf * 0.9f; else if (dest == 1) m.pitch = lf * 3.f; else if (dest == 2) m.tone = lf * 0.45f;
            m.mix += (p.s_y - 0.5f) * 1.8f;                     // XY pad vertical: pedal wet macro
            spaceMod = (dest == 3 ? lf : 0.f) + (p.s_y - 0.5f);
            float l = L[i], r = R[i];
            drift.process(l, r, p, m);
            grain.process(l, r, p, m);
            shift.process(l, r, p, m);
            L[i] = l; R[i] = r;
        }
    }
};
} // namespace hps
