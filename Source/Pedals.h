#pragma once
// pedal effects: 17 types, 3 slots (see PedalDefs.h). Included at the end of Dsp.h.
#include <algorithm>
#include <atomic>
#include "PedalDefs.h"

namespace hps
{
struct SlotP { float k[6] = {}; int c1 = 0, c2 = 0; bool t = false, on = false, fz = false; float bpm = 120.f; unsigned dip = 0; int in = 0; float xenv = -1.f; };
//==================================================================== pedals
struct FxMod { float mix = 0.f, pitch = 0.f, tone = 0.f; };
inline float toneCoef(float t) { t = juce::jlimit(0.f, 1.f, t); return 0.12f + 0.88f * t * t * t; }

struct DriftFx
{
    std::vector<float> bl, br;
    int w = 0, size = 0;
    float fs = 44100.f, lpl = 0, lpr = 0, ph = 0, tsm = 0.3f, rnd = 0, rndT = 0, wet = 0.f;
    Rng rng;
    void prepare(float sr) { fs = sr; size = (int) (sr * 2.6f); bl.assign((size_t) size, 0.f); br = bl; w = 0; lpl = lpr = 0.f; wet = 0.f; }
    void reset() { std::fill(bl.begin(), bl.end(), 0.f); std::fill(br.begin(), br.end(), 0.f); lpl = lpr = 0.f; wet = 0.f; }
    float rd(const std::vector<float>& b, float d) const
    {
        float pos = (float) w - d; while (pos < 0) pos += (float) size;
        int i0 = (int) pos; float fr = pos - (float) i0; int i1 = (i0 + 1) % size;
        return b[(size_t) (i0 % size)] * (1.f - fr) + b[(size_t) i1] * fr;
    }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float tone)
    {
        const bool on = p.on > 0.5f;
        const int tail = (int) p.c2; // 0 cut 1 trail 2 freeze
        const float target = 0.04f * std::pow(25.f, p.k[0]) * (1.f + m.pitch * 0.02f);
        tsm += (target - tsm) * 0.0004f;
        ph += (((int) p.c1 == 2) ? 2.5f : 0.7f) / fs; if (ph >= 1.f) { ph -= 1.f; rndT = rng.next(); }
        rnd += (rndT - rnd) * 0.0008f;
        float wv = ((int) p.c1 == 0) ? std::sin(2.f * kPi * ph) : ((int) p.c1 == 1 ? 1.f - 4.f * std::fabs(ph - 0.5f) : rnd);
        const float d = juce::jlimit(32.f, (float) size - 4.f, (tsm + wv * p.k[2] * 0.006f) * fs);
        float yl = rd(bl, d), yr = rd(br, juce::jmin(d * 1.11f, (float) size - 4.f));

        const bool frozen = ! on && tail == 2;
        float fb = frozen ? 1.f : p.k[1] * 0.93f;
        const float lpc = frozen ? 1.f : 0.08f + 0.6f * toneCoef(tone + m.tone);
        lpl += (yl - lpl) * lpc; lpr += (yr - lpr) * lpc;
        const float inGain = on ? 1.f : 0.f;
        bl[(size_t) w] = std::tanh(l * inGain + lpl * fb);
        br[(size_t) w] = std::tanh(r * inGain + lpr * fb);
        w = (w + 1) % size;

        const float wetTarget = (on || tail != 0) ? 1.f : 0.f;
        wet += (wetTarget - wet) * 0.002f;
        if (wet < 0.0005f && wetTarget == 0.f) { std::fill(bl.begin(), bl.end(), 0.f); std::fill(br.begin(), br.end(), 0.f); }
        const float mix = juce::jmax(0.f, p.k[3] * (1.f + m.mix)) * wet;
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
    void reset() { std::fill(bl.begin(), bl.end(), 0.f); std::fill(br.begin(), br.end(), 0.f); for (auto& x : g) x.on = false; fl = fr2 = 0.f; }
    float rd(const std::vector<float>& b, float pos) const
    {
        while (pos < 0.f) pos += (float) size;
        while (pos >= (float) size) pos -= (float) size;
        const int i0 = (int) pos; const float fr = pos - (float) i0; const int i1 = (i0 + 1) % size;
        return b[(size_t) i0] * (1.f - fr) + b[(size_t) i1] * fr;
    }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float tone)
    {
        if (p.t < 0.5f) { bl[(size_t) w] = l; br[(size_t) w] = r; w = (w + 1) % size; }
        if (p.on < 0.5f) { for (auto& x : g) x.on = false; return; }

        const float len = fs * 0.02f * std::pow(15.f, p.k[0]);
        const float dens = 4.f + p.k[1] * 60.f;
        acc += dens / fs;
        if (acc >= 1.f)
        {
            acc -= 1.f;
            for (auto& x : g)
                if (! x.on)
                {
                    static const float st[4] = { -12.f, 0.f, 7.f, 12.f };
                    const float delay = fs * (0.06f + p.k[2] * 0.9f * (rng.next() * 0.5f + 0.5f));
                    const float semis = st[juce::jlimit(0, 3, (int) p.c1)] + p.k[2] * 5.f * rng.next() + m.pitch * 0.5f;
                    float inc = std::exp2(semis / 12.f);
                    const int dir = (int) p.c2;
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
        const float tc = toneCoef(tone + m.tone);
        fl += (yl * gain - fl) * tc; fr2 += (yr * gain - fr2) * tc;
        const float gm = juce::jlimit(0.f, 1.2f, p.k[3] * (1.f + m.mix));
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
    void reset() { std::fill(bl.begin(), bl.end(), 0.f); std::fill(br.begin(), br.end(), 0.f); lastL = lastR = fL = fR = 0.f; semi = 0.f; }
    float rd(const std::vector<float>& b, float d) const
    {
        float pos = (float) w - d; while (pos < 0) pos += (float) size;
        int i0 = (int) pos & (size - 1); float fr = pos - std::floor(pos); int i1 = (i0 + 1) & (size - 1);
        return b[(size_t) i0] * (1.f - fr) + b[(size_t) i1] * fr;
    }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float tone)
    {
        const bool on = p.on > 0.5f;
        const float fb = on ? std::min(0.85f, p.k[2] * 0.9f) : 0.f;
        bl[(size_t) w] = std::tanh(l + lastL * fb); br[(size_t) w] = std::tanh(r + lastR * fb);
        w = (w + 1) & (size - 1);
        if (! on) { semi *= 0.999f; lastL = lastR = 0.f; return; }

        const int range = (int) p.c1; // 0 -oct 1 5th 2 +oct
        float target = range == 0 ? -12.f * p.k[0] : (range == 1 ? (p.k[0] - 0.5f) * 14.f : 12.f * p.k[0]);

        if (p.t > 0.5f)
        {
            if (! prevRamp) { ramp = 0.f; rdir = 1.f; }
            const float rate = 1.f / (fs * (0.3f + 9.7f * p.k[4]));
            ramp += rate * rdir;
            const int sw = (int) p.c2; // 0 up 1 both 2 down
            if (sw == 1) { if (ramp >= 1.f) { ramp = 1.f; rdir = -1.f; } if (ramp <= 0.f) { ramp = 0.f; rdir = 1.f; } }
            else if (ramp >= 1.f) ramp = 0.f;
            const float f = sw == 2 ? 1.f - ramp : ramp;
            target *= f;
        }
        target += m.pitch;
        prevRamp = p.t > 0.5f;

        const float sl = p.k[3] < 0.01f ? 1.f : 1.f - std::exp(-1.f / (fs * (0.001f + 0.6f * p.k[3])));
        semi += (target - semi) * sl;
        const float ratio = std::exp2(semi / 12.f);
        const float W = 0.09f * fs;
        p1 += (1.f - ratio) / W;
        p1 -= std::floor(p1);
        const float p2 = std::fmod(p1 + 0.5f, 1.f);
        const float s1 = std::sin(kPi * p1), s2 = std::sin(kPi * p2);
        const float w1 = s1 * s1, w2 = s2 * s2;
        const float base = (0.03f + p.k[1] * 0.9f) * fs;
        const float yl = rd(bl, base + p1 * W + 2.f) * w1 + rd(bl, base + p2 * W + 2.f) * w2;
        const float yr = rd(br, base + p1 * W + 2.f) * w1 + rd(br, base + p2 * W + 2.f) * w2;
        const float tc = toneCoef(tone + m.tone);
        fL += (yl - fL) * tc; fR += (yr - fR) * tc;
        lastL = fL; lastR = fR;
        const float sm = juce::jlimit(0.f, 1.2f, p.k[5] * (1.f + m.mix));
        l = l * (1.f - sm * 0.5f) + fL * sm;
        r = r * (1.f - sm * 0.5f) + fR * sm;
    }
};


//------------------------------------------------------------------ shared helpers
struct Dly
{
    std::vector<float> b; int n = 1, w = 0;
    void prepare(int len) { n = std::max(8, len); b.assign((size_t) n, 0.f); w = 0; }
    void reset() { std::fill(b.begin(), b.end(), 0.f); w = 0; }
    void push(float x) { b[(size_t) w] = x; if (++w >= n) w = 0; }
    float read(float d) const
    {
        float pos = (float) w - d; while (pos < 0.f) pos += (float) n;
        int i0 = (int) pos; const float fr = pos - (float) i0; if (i0 >= n) i0 -= n;
        int i1 = i0 + 1; if (i1 >= n) i1 = 0;
        return b[(size_t) i0] * (1.f - fr) + b[(size_t) i1] * fr;
    }
};
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float mixm(float mix, const FxMod& m) { return juce::jlimit(0.f, 1.f, mix * (1.f + m.mix)); }
inline float ssin(float ph) { return std::sin(2.f * kPi * ph); }

//------------------------------------------------------------------ REVERSE
struct ReverseFx
{
    Dly dl, dr; float fs = 44100.f, ph = 0.f, fl = 0.f, fr2 = 0.f, lastL = 0.f, lastR = 0.f;
    void prepare(float sr) { fs = sr; const int n = (int) (sr * 3.9f); dl.prepare(n); dr.prepare(n); reset(); }
    void reset() { dl.reset(); dr.reset(); ph = 0.f; fl = fr2 = lastL = lastR = 0.f; }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        const float speeds[3] = { 1.f, 0.5f, 2.f };
        const float v = speeds[juce::jlimit(0, 2, p.c1)];
        const float T = fs * (0.08f + p.k[0] * 1.1f);
        dl.push(std::tanh(l + lastL * p.k[1] * 0.85f)); dr.push(std::tanh(r + lastR * p.k[1] * 0.85f));
        ph += 1.f / T; if (ph >= 1.f) ph -= 1.f;
        const float ph2 = ph >= 0.5f ? ph - 0.5f : ph + 0.5f;
        const float d1 = ph * (1.f + v) * T + 2.f, d2 = ph2 * (1.f + v) * T + 2.f;
        const float s1 = ssin(ph * 0.5f), s2 = ssin(ph2 * 0.5f), w1 = s1 * s1, w2 = s2 * s2;
        const float yl = dl.read(d1) * w1 + dl.read(d2) * w2, yr = dr.read(d1) * w1 + dr.read(d2) * w2;
        const float c = 0.06f + 0.94f * p.k[2] * p.k[2];
        fl += (yl - fl) * c; fr2 += (yr - fr2) * c; lastL = fl; lastR = fr2;
        const float mx = mixm(p.k[3], m);
        l = l * (1.f - 0.4f * mx) + fl * mx * 1.2f; r = r * (1.f - 0.4f * mx) + fr2 * mx * 1.2f;
    }
};

//------------------------------------------------------------------ TAPE (lo-fi cassette)
struct TapeFx
{
    Dly dl, dr; float fs = 44100.f, pw = 0, pf = 0, rw = 0, rwT = 0, lpl = 0, lpr = 0, hpl = 0, hpr = 0, hs = 0, dropG = 1, dropT = 1; int dropCnt = 0, rwCnt = 0;
    Rng rng;
    void prepare(float sr) { fs = sr; const int n = (int) (sr * 0.06f); dl.prepare(n); dr.prepare(n); reset(); }
    void reset() { dl.reset(); dr.reset(); lpl = lpr = hpl = hpr = hs = 0.f; dropG = dropT = 1.f; dropCnt = 0; }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        static const float wowHz[3] = { 0.6f, 0.35f, 1.1f }, fluHz[3] = { 7.f, 4.5f, 9.5f }, lpHi[3] = { 11000.f, 15000.f, 7500.f };
        const int ty = juce::jlimit(0, 2, p.c1);
        pw += wowHz[ty] / fs; if (pw >= 1.f) pw -= 1.f;
        pf += fluHz[ty] / fs; if (pf >= 1.f) pf -= 1.f;
        if (--rwCnt <= 0) { rwCnt = (int) (fs * 0.25f); rwT = rng.next(); }
        rw += (rwT - rw) * 0.0003f;
        const float wow = p.k[0] * 0.0035f * fs * (0.7f * ssin(pw) + 0.3f * rw), flu = p.k[1] * 0.0006f * fs * ssin(pf);
        const float d = 0.012f * fs + wow + flu + 2.f;
        float yl = dl.read(d), yr = dr.read(d + 0.0002f * fs * p.k[0]);
        dl.push(l); dr.push(r);
        const float fc = lerpf(lpHi[ty], 2400.f, p.k[2]) * (0.9f + 0.2f * toneCoef(m.tone + 0.5f));
        const float a = 1.f - std::exp(-2.f * kPi * fc / fs), hc = 1.f - std::exp(-2.f * kPi * lerpf(25.f, 140.f, p.k[2]) / fs);
        lpl += (yl - lpl) * a; lpr += (yr - lpr) * a; hpl += (lpl - hpl) * hc; hpr += (lpr - hpr) * hc;
        yl = lpl - hpl; yr = lpr - hpr;
        const float g = 1.f + p.k[3] * 4.f, nrm = 1.f / (1.f + 0.35f * (g - 1.f));
        yl = std::tanh(yl * g) * nrm * (g > 1.f ? 1.f : 1.f); yr = std::tanh(yr * g) * nrm;
        hs += (rng.next() - hs) * 0.35f;
        yl += hs * p.k[4] * 0.05f; yr += hs * p.k[4] * 0.05f * 0.93f;
        if (p.c2 > 0)
        {
            if (--dropCnt <= 0)
            {
                dropG = 1.f; dropT = 1.f;
                const float rate = p.c2 == 1 ? 0.3f : 1.8f;
                if (rng.next() * 0.5f + 0.5f < rate * 0.05f) { dropT = 0.15f + 0.4f * (rng.next() * 0.5f + 0.5f); dropCnt = (int) (fs * (0.015f + 0.07f * (rng.next() * 0.5f + 0.5f))); }
                else dropCnt = (int) (fs * 0.05f);
            }
            dropG += (dropT - dropG) * 0.01f;
        }
        else dropG += (1.f - dropG) * 0.01f;
        yl *= dropG; yr *= dropG;
        const float mx = juce::jlimit(0.f, 1.f, p.k[5] * (1.f + m.mix));
        l = l * (1.f - mx) + yl * mx; r = r * (1.f - mx) + yr * mx;
    }
};

//------------------------------------------------------------------ VINYL
struct VinylFx
{
    Dly dl, dr; float fs = 44100.f, ph = 0.f, ph2 = 0.f, hsL = 0, hsR = 0, rum = 0, lpl = 0, lpr = 0, hpl = 0, hpr = 0, cl = 0, cr = 0;
    Rng rng;
    void prepare(float sr) { fs = sr; const int n = (int) (sr * 0.05f); dl.prepare(n); dr.prepare(n); reset(); }
    void reset() { dl.reset(); dr.reset(); hsL = hsR = rum = lpl = lpr = hpl = hpr = cl = cr = 0.f; }
    void process(float& l, float& r, const SlotP& p, const FxMod&, float)
    {
        static const float rpm[3] = { 0.555f, 0.75f, 1.3f };
        const int sp = juce::jlimit(0, 2, p.c1);
        ph += rpm[sp] / fs; if (ph >= 1.f) ph -= 1.f;
        ph2 += rpm[sp] * 2.31f / fs; if (ph2 >= 1.f) ph2 -= 1.f;
        const float warp = p.k[2] * 0.004f * fs * (ssin(ph) * 0.8f + ssin(ph2) * 0.2f);
        const float d = 0.008f * fs + warp + 2.f;
        float yl = dl.read(d), yr = dr.read(d + 6.f * p.k[2]);
        dl.push(l); dr.push(r);
        const float fc = lerpf(16000.f, 3200.f, p.k[3]) * (sp == 2 ? 0.8f : 1.f);
        const float a = 1.f - std::exp(-2.f * kPi * fc / fs), hc = 1.f - std::exp(-2.f * kPi * lerpf(30.f, 110.f, p.k[3]) / fs);
        lpl += (yl - lpl) * a; lpr += (yr - lpr) * a; hpl += (lpl - hpl) * hc; hpr += (lpr - hpr) * hc;
        yl = lpl - hpl; yr = lpr - hpr;
        // surface noise + rumble
        hsL += (rng.next() - hsL) * 0.2f; hsR += (rng.next() - hsR) * 0.2f; rum += (rng.next() - rum) * 0.003f;
        const float nz = p.k[1] * (sp == 2 ? 1.5f : 1.f);
        yl += hsL * nz * 0.035f + rum * nz * 0.5f; yr += hsR * nz * 0.035f + rum * nz * 0.5f * 0.9f;
        // dust + pops
        const float dust = p.k[0] * (sp == 2 ? 1.6f : 1.f), rateTick = dust * 70.f / fs, ratePop = dust * 2.5f / fs;
        float ci = 0.f, cj = 0.f;
        if (rng.next() * 0.5f + 0.5f < rateTick) ci = rng.next() * 0.06f;
        if (rng.next() * 0.5f + 0.5f < rateTick) cj = rng.next() * 0.06f;
        if (rng.next() * 0.5f + 0.5f < ratePop) { const float a2 = rng.next() * 0.25f; ci += a2; cj += a2 * 0.7f; }
        cl += (ci - cl) * 0.6f; cr += (cj - cr) * 0.6f;
        l = yl + cl; r = yr + cr;
    }
};

//------------------------------------------------------------------ CRUSH
struct CrushFx
{
    float ph = 0.f, curL = 0, curR = 0, prvL = 0, prvR = 0, jit = 1.f; Rng rng;
    void prepare(float) { reset(); }
    void reset() { ph = 0.f; curL = curR = prvL = prvR = 0.f; jit = 1.f; }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        const float bits = 2.f + p.k[0] * 14.f, step = std::exp2(1.f - bits);
        const float inv = 1.f - p.k[1], ratio = 1.f + inv * inv * 40.f;
        ph += 1.f / (ratio * jit);
        if (ph >= 1.f)
        {
            ph -= 1.f; prvL = curL; prvR = curR;
            curL = std::round(l / step) * step; curR = std::round(r / step) * step;
            jit = 1.f + p.k[2] * 0.8f * rng.next();
        }
        const float f = p.c1 == 1 ? ph : 0.f;
        const float yl = prvL + (curL - prvL) * f, yr = prvR + (curR - prvR) * f;
        const float mx = mixm(p.k[3], m);
        l = l * (1.f - mx) + yl * mx; r = r * (1.f - mx) + yr * mx;
    }
};

//------------------------------------------------------------------ DRIVE
struct DriveFx
{
    float hl = 0, hr = 0, lpl = 0, lpr = 0, fs = 44100.f;
    void prepare(float sr) { fs = sr; reset(); }
    void reset() { hl = hr = lpl = lpr = 0.f; }
    static float shape(float x, int ty)
    {
        switch (ty)
        {
            case 0: return std::tanh(x);
            case 1: { const float y = x > 0.f ? 1.f - std::exp(-x) : -(1.f - std::exp(x * 0.55f)) * 0.9f; return y; }
            case 2: return juce::jlimit(-0.75f, 0.75f, x) * 1.2f;
            default: return std::sin(juce::jlimit(-6.f, 6.f, x * 0.9f)) * 0.8f;
        }
    }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        const int ty = juce::jlimit(0, 3, p.c1);
        const float gain = ty == 1 ? 2.f + p.k[0] * 40.f : 1.f + p.k[0] * p.k[0] * 30.f;
        const float hc = 1.f - std::exp(-2.f * kPi * (ty == 0 ? 160.f : 60.f) / fs);
        hl += (l - hl) * hc; hr += (r - hr) * hc;
        float xl = (l - hl * (ty == 0 ? 0.9f : 0.f)) * gain, xr = (r - hr * (ty == 0 ? 0.9f : 0.f)) * gain;
        float yl = shape(xl, ty), yr = shape(xr, ty);
        const float fc = lerpf(900.f, 11000.f, p.k[1] * p.k[1]);
        const float a = 1.f - std::exp(-2.f * kPi * fc / fs);
        lpl += (yl - lpl) * a; lpr += (yr - lpr) * a;
        const float lev = (0.15f + p.k[2] * 1.1f) * (ty == 2 ? 0.8f : 1.f);
        const float mx = mixm(p.k[3], m);
        l = l * (1.f - mx) + lpl * lev * mx; r = r * (1.f - mx) + lpr * lev * mx;
    }
};

//------------------------------------------------------------------ CHORUS / ENSEMBLE / FLANGE / VIBE
struct ChorusFx
{
    Dly dl, dr; float fs = 44100.f, ph = 0.f, fbL = 0, fbR = 0;
    void prepare(float sr) { fs = sr; const int n = (int) (sr * 0.05f); dl.prepare(n); dr.prepare(n); reset(); }
    void reset() { dl.reset(); dr.reset(); ph = 0.f; fbL = fbR = 0.f; }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        const int md = juce::jlimit(0, 3, p.c1);
        const float rate = (md == 2 ? 0.05f : 0.1f) * std::pow(md == 2 ? 60.f : 80.f, p.k[0]);
        ph += rate / fs; if (ph >= 1.f) ph -= 1.f;
        const float ms = fs * 0.001f, dep = p.k[1];
        float yl = 0.f, yr = 0.f;
        if (md == 3)
        {
            for (int i = 0; i < 3; ++i)
            {
                const float o = (float) i / 3.f, sl = ssin(ph + o), sr2 = ssin(ph * 1.7f + o + 0.5f);
                yl += dl.read((13.f + 4.f * dep * sl + 1.5f * dep * sr2) * ms);
                yr += dr.read((13.f + 4.f * dep * ssin(ph + o + 0.5f) + 1.5f * dep * ssin(ph * 1.7f + o)) * ms);
            }
            yl *= 0.4f; yr *= 0.4f;
        }
        else
        {
            const float base = md == 0 ? 11.f : (md == 1 ? 6.f : 1.8f), amp = md == 0 ? 5.f : (md == 1 ? 3.5f : 1.6f);
            yl = dl.read(juce::jmax(1.f, base + amp * dep * ssin(ph)) * ms);
            yr = dr.read(juce::jmax(1.f, base + amp * dep * ssin(ph + 0.25f)) * ms);
        }
        const float fb = p.k[3] * (md == 2 ? 0.85f : 0.35f) * (md == 1 ? 0.f : 1.f) * (md == 2 ? -1.f : 1.f);
        dl.push(std::tanh(l + fbL * fb)); dr.push(std::tanh(r + fbR * fb));
        fbL = yl; fbR = yr;
        const float mx = md == 1 ? 1.f : mixm(p.k[2], m);
        l = l * (1.f - mx * 0.5f) + yl * mx * (md == 2 ? 0.8f : 0.9f);
        r = r * (1.f - mx * 0.5f) + yr * mx * (md == 2 ? 0.8f : 0.9f);
    }
};

//------------------------------------------------------------------ PHASER
struct PhaserFx
{
    float zl[8] = {}, zr[8] = {}, fbL = 0, fbR = 0, ph = 0, fs = 44100.f;
    void prepare(float sr) { fs = sr; reset(); }
    void reset() { for (auto& z : zl) z = 0.f; for (auto& z : zr) z = 0.f; fbL = fbR = 0.f; }
    float ap(float x, float a, float& z) { const float y = a * x + z; z = x - a * y; return y; }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        const int st = 4 + 2 * juce::jlimit(0, 2, p.c1);
        ph += 0.05f * std::pow(160.f, p.k[0]) / fs; if (ph >= 1.f) ph -= 1.f;
        const float dep = p.k[1];
        auto coef = [&](float lfo) { const float t = (lfo * 0.5f + 0.5f) * dep + (1.f - dep) * 0.35f; const float f = 180.f * std::pow(24.f, t); const float tn = std::tan(kPi * juce::jmin(f, 0.45f * fs) / fs); return (tn - 1.f) / (tn + 1.f); };
        const float aL = coef(ssin(ph)), aR = coef(ssin(ph + 0.12f));
        const float fb = p.k[2] * 0.88f;
        float xl = l + fbL * fb, xr = r + fbR * fb;
        for (int i = 0; i < st; ++i) { xl = ap(xl, aL, zl[i]); xr = ap(xr, aR, zr[i]); }
        fbL = std::tanh(xl); fbR = std::tanh(xr);
        const float mx = mixm(p.k[3], m);
        l = l * (1.f - 0.5f * mx) + xl * 0.5f * mx * 1.4f; r = r * (1.f - 0.5f * mx) + xr * 0.5f * mx * 1.4f;
    }
};

//------------------------------------------------------------------ TREM
struct TremFx
{
    float ph = 0, fs = 44100.f, lfo = 0.f;               // lfo: bipolar motion output for the FX section
    void prepare(float sr) { fs = sr; ph = 0.f; lfo = 0.f; }
    void reset() { ph = 0.f; lfo = 0.f; }
    static float wave(float x, int ty, float shape)
    {
        x -= std::floor(x);
        float u;
        if (ty == 0) u = 0.5f + 0.5f * ssin(x);
        else if (ty == 1) u = 1.f - std::fabs(2.f * x - 1.f);
        else u = 0.5f + 0.5f * std::tanh(ssin(x) * 8.f);
        return std::pow(u, 1.f + shape * 2.5f);
    }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        float hz = 0.4f * std::pow(35.f, p.k[0]);
        if (p.k[5] > 0.1f)                                                   // SYNC: 1/1 .. 1/16 of the host tempo
        {
            static const float beats[5] = { 4.f, 2.f, 1.f, 0.5f, 0.25f };
            hz = std::max(40.f, p.bpm) / 60.f / beats[juce::jlimit(0, 4, (int) ((p.k[5] - 0.1f) / 0.18f))];
        }
        ph += hz * (1.f + m.pitch * 0.02f) / fs; if (ph >= 1.f) ph -= 1.f;
        const int ty = juce::jlimit(0, 2, p.c1);
        lfo = 2.f * wave(ph, ty, 0.f) - 1.f;
        const float dep = juce::jlimit(0.f, 1.f, p.k[1]);
        if (dep < 0.002f) return;
        if (! p.t)
        {
            const float ul = wave(ph, ty, p.k[3]), ur = wave(ph + p.k[2] * 0.5f, ty, p.k[3]);
            l *= 1.f - dep * (1.f - ul); r *= 1.f - dep * (1.f - ur);
        }
        else
        {
            const float u = wave(ph, ty, p.k[3]);
            const float pan = 0.5f + (u - 0.5f) * dep;
            l *= std::cos(pan * kPi * 0.5f) * 1.414f; r *= std::sin(pan * kPi * 0.5f) * 1.414f;
        }
    }
};

//------------------------------------------------------------------ FILTER (envelope / LFO)
struct FilterFx
{
    float ic1L = 0, ic2L = 0, ic1R = 0, ic2R = 0, env = 0, ph = 0, fcS = 1000.f, fs = 44100.f;
    void prepare(float sr) { fs = sr; reset(); }
    void reset() { ic1L = ic2L = ic1R = ic2R = env = 0.f; ph = 0.f; }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        const float lv = std::max(std::fabs(l), std::fabs(r));
        const float ca = 1.f - std::exp(-1.f / (0.004f * fs)), cr = 1.f - std::exp(-1.f / (0.14f * fs));
        env += (lv - env) * (lv > env ? ca : cr);
        ph += 0.15f * std::pow(60.f, p.k[3]) / fs; if (ph >= 1.f) ph -= 1.f;
        const int src = juce::jlimit(0, 2, p.c2);
        float oct = 0.f;
        if (src != 1) oct += juce::jlimit(0.f, 1.5f, env * 4.f) * p.k[2] * 5.f;
        if (src != 0) oct += ssin(ph) * (src == 1 ? 2.2f : 1.4f);
        oct += m.tone * 2.f;
        const float fc = juce::jlimit(40.f, 0.45f * fs, 70.f * std::pow(120.f, p.k[0]) * std::exp2(oct));
        fcS += (fc - fcS) * 0.02f;
        const float g = std::tan(kPi * fcS / fs), k = 1.f / (0.55f + p.k[1] * 11.f);
        const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        auto run = [&](float x, float& c1, float& c2) {
            const float v3 = x - c2, v1 = a1 * c1 + a2 * v3, v2 = c2 + a2 * c1 + a3 * v3;
            c1 = 2.f * v1 - c1; c2 = 2.f * v2 - c2;
            const int md = juce::jlimit(0, 2, p.c1);
            return md == 0 ? v2 : (md == 1 ? v1 * k * 1.6f : x - k * v1 - v2);
        };
        l = run(l, ic1L, ic2L); r = run(r, ic1R, ic2R);
    }
};

//------------------------------------------------------------------ COMP
struct CompFx
{
    float env = 0.f, gS = 1.f, fs = 44100.f;
    void prepare(float sr) { fs = sr; reset(); }
    void reset() { env = 0.f; gS = 1.f; }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        static const float ratios[4] = { 2.f, 4.f, 8.f, 20.f };
        const float ratio = ratios[juce::jlimit(0, 3, p.c1)];
        const float thr = -6.f - p.k[0] * 30.f;
        const float at = 1.f - std::exp(-1.f / (fs * 0.0005f * std::pow(120.f, p.k[1]))), rl = 1.f - std::exp(-1.f / (fs * (0.03f + 0.8f * p.k[2])));
        const float lv = std::max(std::fabs(l), std::fabs(r));
        env += (lv - env) * (lv > env ? at : rl);
        const float db = 20.f * std::log10(std::max(env, 1e-6f));
        const float over = std::max(0.f, db - thr), gr = over * (1.f - 1.f / ratio);
        const float makeup = (-thr) * (1.f - 1.f / ratio) * 0.45f;
        const float gain = std::pow(10.f, (makeup - gr) / 20.f);
        gS += (gain - gS) * 0.2f;
        const float mx = mixm(p.k[3], m);
        l = l * (1.f - mx) + l * gS * mx; r = r * (1.f - mx) + r * gS * mx;
    }
};

//------------------------------------------------------------------ VERB (room / plate / hall / cloud + shimmer)
struct VerbFx
{
    static constexpr int NC = 8, NA = 4;
    struct Comb { std::vector<float> b; int w = 0; float lp = 0.f, len = 1000.f; };
    struct Ap { std::vector<float> b; int w = 0, len = 100; };
    Comb cl[NC], cr[NC]; Ap al[NA], ar[NA];
    Dly pre; std::vector<float> pb; int pw = 0;
    std::vector<float> sb; int sw = 0; float sp1 = 0.f, sOut = 0.f, fs = 44100.f, lastT = -1.f, szS = 1.f;
    static constexpr int cT[NC] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    static constexpr int aT[NA] = { 556, 441, 341, 225 };
    void prepare(float sr)
    {
        fs = sr; const float k = sr / 44100.f;
        for (int i = 0; i < NC; ++i) { const int mx = (int) (cT[i] * k * 1.7f * 1.4f) + 8; cl[i].b.assign((size_t) mx, 0.f); cr[i].b.assign((size_t) (mx + 40), 0.f); }
        for (int i = 0; i < NA; ++i) { al[i].len = (int) (aT[i] * k); ar[i].len = (int) ((aT[i] + 23) * k); al[i].b.assign((size_t) al[i].len, 0.f); ar[i].b.assign((size_t) ar[i].len, 0.f); }
        pre.prepare((int) (sr * 0.14f)); pb.clear();
        sb.assign((size_t) (1 << 14), 0.f); reset();
    }
    void reset()
    {
        for (auto& c : cl) { std::fill(c.b.begin(), c.b.end(), 0.f); c.lp = 0.f; c.w = 0; }
        for (auto& c : cr) { std::fill(c.b.begin(), c.b.end(), 0.f); c.lp = 0.f; c.w = 0; }
        for (auto& a : al) { std::fill(a.b.begin(), a.b.end(), 0.f); a.w = 0; }
        for (auto& a : ar) { std::fill(a.b.begin(), a.b.end(), 0.f); a.w = 0; }
        pre.reset(); std::fill(sb.begin(), sb.end(), 0.f); sw = 0; sp1 = 0.f; sOut = 0.f; lastT = -1.f; szS = 1.f;
    }
    static float rdc(const Comb& c, float d)
    {
        const int n = (int) c.b.size(); float pos = (float) c.w - d; while (pos < 0.f) pos += (float) n;
        int i0 = (int) pos; const float fr = pos - (float) i0; if (i0 >= n) i0 -= n; int i1 = i0 + 1; if (i1 >= n) i1 = 0;
        return c.b[(size_t) i0] * (1.f - fr) + c.b[(size_t) i1] * fr;
    }
    float apf(Ap& a, float x)
    {
        const float bo = a.b[(size_t) a.w], y = bo - x * 0.5f;
        a.b[(size_t) a.w] = x + bo * 0.5f; if (++a.w >= a.len) a.w = 0; return y;
    }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        static const float tySz[4] = { 0.42f, 0.7f, 1.f, 1.55f }, tyDm[4] = { 0.f, -0.25f, 0.f, 0.1f };
        const int ty = juce::jlimit(0, 3, p.c1);
        const float k = fs / 44100.f;
        const float szT = tySz[ty] * (0.55f + 0.9f * p.k[0]);
        szS += (szT - szS) * 0.0003f;
        const float fb = juce::jmin(0.968f, 0.62f + p.k[1] * 0.36f + (ty == 3 ? 0.01f : 0.f));
        const float damp = juce::jlimit(0.02f, 0.92f, 0.05f + 0.85f * p.k[2] + tyDm[ty]);
        // predelay
        pre.push(0.5f * (l + r));
        const float inMono = pre.read(2.f + p.k[4] * 0.12f * fs);
        // shimmer: octave-up of previous wet, fed back into the tank
        const float sh = p.k[3];
        sb[(size_t) sw] = sOut; sw = (sw + 1) & ((1 << 14) - 1);
        sp1 += (1.f - 2.f) / (0.05f * fs); sp1 -= std::floor(sp1);
        const float sp2 = std::fmod(sp1 + 0.5f, 1.f);
        auto rs = [&](float ph) { float pos = (float) sw - (ph * 0.05f * fs + 2.f); while (pos < 0.f) pos += (float) (1 << 14); const int i0 = (int) pos & ((1 << 14) - 1); const float fr = pos - std::floor(pos); return sb[(size_t) i0] * (1.f - fr) + sb[(size_t) ((i0 + 1) & ((1 << 14) - 1))] * fr; };
        const float w1 = ssin(sp1 * 0.5f), w2 = ssin(sp2 * 0.5f);
        const float up = rs(sp1) * w1 * w1 + rs(sp2) * w2 * w2;
        const float in = (inMono + up * sh * 0.4f) * 0.03f * ((1.f - fb) / 0.16f);
        float sumL = 0.f, sumR = 0.f;
        for (int i = 0; i < NC; ++i)
        {
            const float dl = juce::jmax(8.f, cT[i] * k * szS), dr = juce::jmax(8.f, (cT[i] + 23) * k * szS);
            float y = rdc(cl[i], dl); cl[i].lp = y * (1.f - damp) + cl[i].lp * damp; cl[i].b[(size_t) cl[i].w] = in + cl[i].lp * fb; if (++cl[i].w >= (int) cl[i].b.size()) cl[i].w = 0; sumL += y;
            y = rdc(cr[i], dr); cr[i].lp = y * (1.f - damp) + cr[i].lp * damp; cr[i].b[(size_t) cr[i].w] = in + cr[i].lp * fb; if (++cr[i].w >= (int) cr[i].b.size()) cr[i].w = 0; sumR += y;
        }
        for (int i = 0; i < NA; ++i) { sumL = apf(al[i], sumL); sumR = apf(ar[i], sumR); }
        sOut = std::tanh(0.5f * (sumL + sumR));
        const float mx = mixm(p.k[5], m);
        const float wl = 1.6f * std::tanh(sumL * 2.2f / 1.6f), wr = 1.6f * std::tanh(sumR * 2.2f / 1.6f);
        l = l * (1.f - 0.5f * mx) + wl * mx; r = r * (1.f - 0.5f * mx) + wr * mx;
    }
};


//------------------------------------------------------------------ LOOPER (always-listening, layered)
// GRAB (2nd footswitch) starts a take, GRAB again ends it (up to 24 s). The first take sets the loop. CHOP re-arranges it in slices, MUTATE re-rolls the pattern, STACK adds octave voices
// that starts looping at once. LAYERS steps back through the layer history, STABLE ages the loop (wow, flutter, dull, crunch).
struct LooperFx
{
    static constexpr int NL = 3;
    static constexpr float kMaxSec = 24.f;                 // longest take
    // read-only picture of the loop for the UI (peaks only, written by the audio thread, read by the editor)
    struct Viz
    {
        static constexpr int NB = 192;                   // overview bins per layer and channel
        static constexpr int LB = 240;                   // listening history, 20 ms per bin (4.8 s)
        std::atomic<float> lay[NL][2][NB];
        std::atomic<float> live[LB];
        std::atomic<int> liveHead { 0 }, nLay { 0 }, newest { 0 }, len { 1 }, grabs { 0 };
        std::atomic<int> rec { 0 };                      // 0 idle, 1 first take, 2 overdub
        std::atomic<int> recN { 0 }, recLim { 1 }, recLayer { 0 };   // samples taken so far, limit of the take, layer being written
        std::atomic<float> pos { 0.f }, sr { 44100.f }, wet { 0.f };
        std::atomic<bool> clearReq { false }, reroll { false };
        std::atomic<int> pat[32], nSl { 8 };             // chop pattern for the display: slice | reverse << 8 | mute << 9
        Viz() { wipe(); for (auto& a : pat) a.store(0); }
        void wipe()
        {
            for (auto& a : lay) for (auto& b : a) for (auto& v : b) v.store(0.f, std::memory_order_relaxed);
            for (auto& v : live) v.store(0.f, std::memory_order_relaxed);
            nLay.store(0); newest.store(0); len.store(1); pos.store(0.f); wet.store(0.f); rec.store(0); recN.store(0);
        }
    } viz;
    float liveAcc = 0.f; int liveN = 0;
    std::vector<float> lL[NL], lR[NL];
    int cap = 8, nLay = 0, wl = -1, loopLen = 1; float pos = 0.f, fs = 44100.f, g = 0.f;
    int rec = 0, recN = 0, recLim = 1, recLayer = 0, lastW = -1; float recAccL = 0.f, recAccR = 0.f;
    // chop pattern (CHOP, MUTATE) and the two pitched ghost voices (STACK)
    uint32_t seed = 12345u, rng = 1u; float uu[32][5] = {}; int patSrc[32] = {}; bool patRev[32] = {}, patMute[32] = {};
    float keyCh = -1.f; int keyN = -1; uint32_t keySeed = 0u; float pos1 = 0.f, pos2 = 0.f;
    float rnd() { rng = rng * 1664525u + 1013904223u; return (float) (rng >> 8) * (1.f / 16777216.f); }
    bool lastFz = false; float wph = 0.f, fph = 0.f, lpL = 0.f, lpR = 0.f, hL = 0.f, hR = 0.f; int hc = 0;
    void prepare(float sr)
    {
        fs = sr; cap = std::max(64, (int) (sr * kMaxSec));
        for (int i = 0; i < NL; ++i) { lL[i].assign((size_t) cap, 0.f); lR[i].assign((size_t) cap, 0.f); }
        reset();
    }
    void reset()
    {
        for (int i = 0; i < NL; ++i) { std::fill(lL[i].begin(), lL[i].end(), 0.f); std::fill(lR[i].begin(), lR[i].end(), 0.f); }
        nLay = 0; wl = -1; loopLen = 1; pos = 0.f; g = 0.f; lastFz = false; wph = fph = lpL = lpR = hL = hR = 0.f; hc = 0;
        rec = 0; recN = 0; lastW = -1; pos1 = pos2 = 0.f; keyN = -1;
        liveAcc = 0.f; liveN = 0; wetEnv = 0.f; viz.wipe(); viz.sr.store(fs);
    }
    static float rd(const std::vector<float>& b, float ps, int len)
    {
        while (ps < 0.f) ps += (float) len; while (ps >= (float) len) ps -= (float) len;
        const int i0 = (int) ps; const float fr = ps - (float) i0; const int i1 = i0 + 1 >= len ? 0 : i0 + 1;
        return b[(size_t) i0] * (1.f - fr) + b[(size_t) i1] * fr;
    }
    void peaks(int layer)
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto& buf = ch == 0 ? lL[layer] : lR[layer];
            for (int b = 0; b < Viz::NB; ++b)
            {
                const int i0 = (int) ((int64_t) b * loopLen / Viz::NB), i1 = std::max(i0 + 1, (int) ((int64_t) (b + 1) * loopLen / Viz::NB));
                float pk = 0.f; for (int i = i0; i < i1 && i < loopLen; ++i) pk = std::max(pk, std::fabs(buf[(size_t) i]));
                viz.lay[layer][ch][b].store(pk, std::memory_order_relaxed);
            }
        }
    }
    // press 1 (footswitch on) starts a take, press 2 (off) ends it. The first take sets the loop length, later takes overdub one pass
    void startTake(const SlotP&)
    {
        if (nLay == 0)
        {
            recLim = cap - 1; recLayer = 0; wl = -1; pos = 0.f; pos1 = pos2 = 0.f;
            rec = 1;
        }
        else
        {
            recLayer = (wl + 1) % NL; recLim = loopLen; rec = 2; lastW = -1;
            std::fill(lL[recLayer].begin(), lL[recLayer].end(), 0.f); std::fill(lR[recLayer].begin(), lR[recLayer].end(), 0.f);
        }
        if (rec == 1) { std::fill(lL[0].begin(), lL[0].end(), 0.f); std::fill(lR[0].begin(), lR[0].end(), 0.f); }
        recN = 0; recAccL = recAccR = 0.f;
        for (auto& a : viz.lay[recLayer]) for (auto& v : a) v.store(0.f, std::memory_order_relaxed);
        viz.recLim.store(recLim); viz.recLayer.store(recLayer); viz.recN.store(0); viz.rec.store(rec, std::memory_order_release);
    }
    void makePattern(float ch, int N)
    {
        if (seed != keySeed) { rng = seed * 2654435761u + 7u; for (auto& r : uu) for (auto& v : r) v = rnd(); keySeed = seed; keyN = -1; }
        if (ch == keyCh && N == keyN) return;
        keyCh = ch; keyN = N;
        for (int s = 0; s < N; ++s)
        {
            const float* u = uu[s]; int src = s;
            if (u[3] < ch * 0.45f) src = s & ~1;                      // stutter: repeat the slice before
            if (u[0] < ch) src = juce::jmin(N - 1, (int) (u[1] * (float) N));   // jump to any slice
            patSrc[s] = src; patRev[s] = u[2] < ch * 0.5f; patMute[s] = u[4] < ch * 0.25f;
            viz.pat[s].store(src | (patRev[s] ? 256 : 0) | (patMute[s] ? 512 : 0), std::memory_order_relaxed);
        }
        viz.nSl.store(N);
    }
    // position in the loop -> position in the recording after chopping, plus a click-free slice envelope
    void mapPos(float pp, int N, bool chop, float& mp, float& env) const
    {
        if (! chop) { mp = pp; env = 1.f; return; }
        const float sl = (float) loopLen / (float) N;
        int sidx = juce::jlimit(0, N - 1, (int) (pp / sl)); const float off = pp - (float) sidx * sl;
        mp = (float) patSrc[sidx] * sl + (patRev[sidx] ? sl - off : off);
        const float ramp = std::max(8.f, fs * 0.004f);
        env = patMute[sidx] ? 0.f : std::min(1.f, std::min(off, sl - off) / ramp);
    }
    void endTake()
    {
        if (rec == 1)
        {
            if (recN < 512) { rec = 0; viz.rec.store(0); return; }                // too short to be a loop: ignore
            loopLen = recN;
            const int fd = std::min(192, loopLen / 8);                           // soften the loop seam
            for (int i = 0; i < fd; ++i)
            {
                const float a = (float) i / (float) fd;
                lL[0][(size_t) i] *= a; lR[0][(size_t) i] *= a;
                lL[0][(size_t) (loopLen - 1 - i)] *= a; lR[0][(size_t) (loopLen - 1 - i)] *= a;
            }
            pos = 0.f;
        }
        wl = recLayer; nLay = std::min(nLay + 1, NL);
        peaks(wl);
        rec = 0; viz.rec.store(0);
        viz.len.store(loopLen); viz.sr.store(fs); viz.newest.store(wl); viz.nLay.store(nLay, std::memory_order_release); viz.grabs.fetch_add(1);
    }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        liveAcc = std::max(liveAcc, std::max(std::fabs(l), std::fabs(r)));
        if (++liveN >= std::max(1, (int) (fs * 0.02f)))
        {
            const int h = viz.liveHead.load(std::memory_order_relaxed);
            viz.live[h].store(liveAcc, std::memory_order_relaxed);
            viz.liveHead.store(h + 1 >= Viz::LB ? 0 : h + 1, std::memory_order_release);
            liveAcc = 0.f; liveN = 0;
        }
        if (viz.clearReq.exchange(false, std::memory_order_relaxed))   // CLEAR (from the display)
        {
            for (int i = 0; i < NL; ++i) { std::fill(lL[i].begin(), lL[i].end(), 0.f); std::fill(lR[i].begin(), lR[i].end(), 0.f); }
            nLay = 0; wl = -1; rec = 0; viz.wipe(); viz.sr.store(fs);
        }
        if (p.fz && ! lastFz) startTake(p);                          // GRAB on: record
        else if (! p.fz && lastFz && rec != 0) endTake();           // GRAB off: stop
        lastFz = p.fz;
        if (rec == 1)                                                // first take: straight into layer 0
        {
            lL[0][(size_t) recN] = l; lR[0][(size_t) recN] = r;
            recAccL = std::max(recAccL, std::fabs(l)); recAccR = std::max(recAccR, std::fabs(r));
            const int bin = (int) ((int64_t) recN * Viz::NB / recLim);
            if (bin < Viz::NB)
            {
                const float o0 = viz.lay[0][0][bin].load(std::memory_order_relaxed), o1 = viz.lay[0][1][bin].load(std::memory_order_relaxed);
                viz.lay[0][0][bin].store(std::max(o0, std::fabs(l)), std::memory_order_relaxed); viz.lay[0][1][bin].store(std::max(o1, std::fabs(r)), std::memory_order_relaxed);
            }
            if (++recN >= recLim) { loopLen = recN; recN = loopLen; endTake(); }   // limit reached: the take ends itself (switch stays lit until pressed)
            else if ((recN & 1023) == 0) viz.recN.store(recN, std::memory_order_relaxed);
        }
        else if (rec == 2)                                           // overdub: write the input into the new layer at the playhead
        {
            const int ip = juce::jlimit(0, loopLen - 1, (int) pos);
            if (ip != lastW)
            {
                lL[recLayer][(size_t) ip] = l; lR[recLayer][(size_t) ip] = r; lastW = ip;
                const int bin = (int) ((int64_t) ip * Viz::NB / loopLen);
                const float o0 = viz.lay[recLayer][0][bin].load(std::memory_order_relaxed), o1 = viz.lay[recLayer][1][bin].load(std::memory_order_relaxed);
                viz.lay[recLayer][0][bin].store(std::max(o0, std::fabs(l)), std::memory_order_relaxed); viz.lay[recLayer][1][bin].store(std::max(o1, std::fabs(r)), std::memory_order_relaxed);
            }
            if ((++recN & 1023) == 0) viz.recN.store(recN, std::memory_order_relaxed);
            if (recN >= loopLen * 2) endTake();                       // two passes at most
        }
        g += ((p.on ? 1.f : 0.f) - g) * 0.004f;
        if (nLay == 0 || g < 0.0005f) return;
        const float deg = 1.f - p.k[1];
        static const float spd[4] = { 0.5f, 1.f, 2.f, -1.f };
        static const int slN[4] = { 4, 8, 16, 32 };
        const int N = slN[juce::jlimit(0, 3, p.c2)];
        const float chop = p.k[0]; const bool chopOn = chop > 0.01f;
        if (viz.reroll.exchange(false, std::memory_order_relaxed)) ++seed;
        makePattern(chop, N);
        wph += 0.31f / fs; if (wph >= 1.f) wph -= 1.f; fph += 7.3f / fs; if (fph >= 1.f) fph -= 1.f;
        const float wob = 1.f + deg * (0.012f * ssin(wph) + 0.004f * ssin(fph)) + m.pitch * 0.02f;
        const float sp = spd[juce::jlimit(0, 3, p.c1)] * wob;
        pos += sp; pos1 += sp * 0.5f; pos2 += sp * 2.f;
        const float LL = (float) loopLen;
        bool wrapped = false;
        while (pos >= LL) { pos -= LL; wrapped = true; } while (pos < 0.f) { pos += LL; wrapped = true; }
        while (pos1 >= LL) pos1 -= LL; while (pos1 < 0.f) pos1 += LL; while (pos2 >= LL) pos2 -= LL; while (pos2 < 0.f) pos2 += LL;
        if (wrapped && p.k[2] > 0.01f && rnd() < std::min(1.f, p.k[2] * 1.3f)) ++seed;   // MUTATE: a new pattern now and then
        viz.pos.store(pos / LL, std::memory_order_relaxed);
        const float off = p.k[4] * 0.06f * LL;
        auto voice = [&](float pp, float& oL, float& oR)
        {
            float mp, env; mapPos(pp, N, chopOn, mp, env);
            float gl = 0.f, gr = 0.f, gain = 1.f;
            for (int a = 0; a < nLay; ++a)
            {
                const int li = ((wl - a) % NL + NL) % NL;
                gl += rd(lL[li], mp, loopLen) * gain; gr += rd(lR[li], mp + off, loopLen) * gain; gain *= 0.8f;
            }
            oL = gl * env; oR = gr * env;
        };
        float aL, aR; voice(pos, aL, aR);
        const float g1 = p.k[3] * 0.9f, g2 = std::max(0.f, (p.k[3] - 0.35f) / 0.65f) * 0.7f;   // STACK: octave down, then octave up
        if (g1 > 0.01f) { float bL, bR; voice(pos1, bL, bR); aL += bL * g1; aR += bR * g1; }
        if (g2 > 0.01f) { float cL, cR; voice(pos2, cL, cR); aL += cL * g2; aR += cR * g2; }
        const float c = 1.f - 0.93f * deg * deg;                  // roll-off
        lpL += (aL - lpL) * c; lpR += (aR - lpR) * c;
        const int hold = 1 + (int) (deg * deg * 6.f);             // sample-rate drop
        if (++hc >= hold) { hc = 0; hL = lpL; hR = lpR; }
        const float yl = std::tanh(hL * 1.1f), yr = std::tanh(hR * 1.1f);
        const float mx = mixm(p.k[5], m) * g;
        l += yl * mx * 1.4f; r += yr * mx * 1.4f;
        const float ow = std::max(std::fabs(yl), std::fabs(yr)) * mx * 1.4f;
        wetEnv += (ow - wetEnv) * (ow > wetEnv ? 0.02f : 0.0004f); viz.wet.store(wetEnv, std::memory_order_relaxed);
    }
    float wetEnv = 0.f;
};

//------------------------------------------------------------------ STRETCH (clocked micro-loops of the live buffer)
struct StretchFx
{
    struct Ap { std::vector<float> b; int w = 0; };
    std::vector<float> rL, rR; Ap ap[4][2];
    int cap = 8, rw = 0, fEnd = 0; float fs = 44100.f, d1 = 0.f, dirv = 1.f, g = 0.f, fl = 0.f, fr = 0.f, lpl = 0.f, lpr = 0.f; bool wasF = false;
    void prepare(float sr)
    {
        fs = sr; cap = std::max(64, (int) (sr * 2.5f));
        rL.assign((size_t) cap, 0.f); rR.assign((size_t) cap, 0.f);
        static const int base[4] = { 113, 337, 521, 811 };
        for (int i = 0; i < 4; ++i) for (int c = 0; c < 2; ++c) { ap[i][c].b.assign((size_t) ((float) base[i] * sr / 44100.f * (c ? 1.07f : 1.f)) + 4, 0.f); ap[i][c].w = 0; }
        reset();
    }
    void reset()
    {
        std::fill(rL.begin(), rL.end(), 0.f); std::fill(rR.begin(), rR.end(), 0.f);
        for (auto& a : ap) for (auto& x : a) { std::fill(x.b.begin(), x.b.end(), 0.f); x.w = 0; }
        rw = 0; d1 = 0.f; dirv = 1.f; g = 0.f; fl = fr = lpl = lpr = 0.f; wasF = false; fEnd = 0;
    }
    static float apRun(Ap& a, float x, float k)
    {
        const int n = (int) a.b.size(); const float z = a.b[(size_t) a.w]; const float v = x - k * z;
        a.b[(size_t) a.w] = v; if (++a.w >= n) a.w = 0; return z + k * v;
    }
    float rd(const std::vector<float>& b, float ps) const
    {
        while (ps < 0.f) ps += (float) cap; while (ps >= (float) cap) ps -= (float) cap;
        const int i0 = (int) ps; const float f = ps - (float) i0; const int i1 = i0 + 1 >= cap ? 0 : i0 + 1;
        return b[(size_t) i0] * (1.f - f) + b[(size_t) i1] * f;
    }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        g += ((p.on ? 1.f : 0.f) - g) * 0.004f;
        float W = p.c2 == 0 ? fs * 0.03f * std::pow(50.f, p.k[1])
                            : fs * 60.f / std::max(40.f, p.bpm) * (p.c2 == 1 ? 0.5f : p.c2 == 2 ? 1.f : 2.f);
        W = juce::jlimit(64.f, (float) cap - 8.f, W);
        const float rate = std::pow(2.f, (p.k[0] - 0.5f) * 4.f + m.pitch / 12.f);
        if (p.fz && ! wasF) fEnd = rw;
        wasF = p.fz;
        const float end = p.fz ? (float) fEnd : (float) rw;
        const float dr = (p.fz ? 0.f : 1.f) - rate * dirv;
        d1 += dr;
        if (d1 < 0.f || d1 > W) { d1 = d1 < 0.f ? d1 + W : d1 - W; if (p.c1 == 2) dirv = -dirv; }
        d1 = juce::jlimit(0.f, W, d1);
        const float dd = p.c1 == 1 ? W - d1 : d1;
        const float off = p.k[2] * 0.37f * W;
        auto head = [&](float d, const std::vector<float>& b)
        {
            float d2 = d + 0.5f * W; if (d2 >= W) d2 -= W;
            const float w1 = ssin(0.5f * d / W), w2 = ssin(0.5f * d2 / W);
            return rd(b, end - d - 1.f) * (w1 * w1) + rd(b, end - d2 - 1.f) * (w2 * w2);
        };
        float oL = head(dd, rL);
        float dR = dd + off; while (dR >= W) dR -= W;
        float oR = head(dR, rR);
        const float k = 0.25f + 0.5f * p.k[3];
        float sl = oL, sr = oR;
        for (int i = 0; i < 4; ++i) { sl = apRun(ap[i][0], sl, k); sr = apRun(ap[i][1], sr, k); }
        const float sm = p.k[3];
        oL = oL * (1.f - sm * 0.6f) + sl * sm * 0.9f; oR = oR * (1.f - sm * 0.6f) + sr * sm * 0.9f;
        lpl += (oL - lpl) * 0.5f; lpr += (oR - lpr) * 0.5f;
        const float fb = p.k[4] * 0.8f;
        if (! p.fz) { rL[(size_t) rw] = std::tanh(l + lpl * fb); rR[(size_t) rw] = std::tanh(r + lpr * fb); if (++rw >= cap) rw = 0; }
        const float mx = mixm(p.k[5], m) * g;
        l = l * (1.f - 0.3f * mx) + lpl * mx * 1.3f; r = r * (1.f - 0.3f * mx) + lpr * mx * 1.3f;
    }
};

//------------------------------------------------------------------ SCAN (multi-tap echo scanned by the playing dynamics)
struct ScanFx
{
    Dly dl, dr; float fs = 44100.f, env = 0.f, scn = 0.f, lph = 0.f, g = 0.f, fl = 0.f, fr = 0.f;
    void prepare(float sr) { fs = sr; const int n = (int) (sr * 2.6f); dl.prepare(n); dr.prepare(n); reset(); }
    void reset() { dl.reset(); dr.reset(); env = scn = lph = g = fl = fr = 0.f; }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        g += ((p.on ? 1.f : 0.f) - g) * 0.004f;
        const float a = std::max(std::fabs(l), std::fabs(r));
        env += (a - env) * (a > env ? 0.01f : 0.0006f);
        if (p.xenv >= 0.f) env = p.xenv;
        lph += 0.27f / fs; if (lph >= 1.f) lph -= 1.f;
        const float lf = ssin(lph);
        const float e = juce::jlimit(0.f, 1.f, env * 3.f);
        const float src = p.c2 == 0 ? e * 2.f - 0.5f : p.c2 == 1 ? lf : 0.5f * (e * 2.f - 0.5f + lf);
        const float T = fs * (0.06f + 1.1f * std::pow(p.k[0], 1.5f));
        scn += (src * p.k[1] - scn) * 0.0004f;                       // slow slew: moving taps give pitched repeats
        static const float rat[3][3] = { { 0.3333f, 0.6667f, 1.f }, { 0.25f, 0.5625f, 0.75f }, { 0.2222f, 0.4444f, 0.6667f } };
        const auto* rt = rat[juce::jlimit(0, 2, p.c1)];
        const float sc = 1.f + scn * 0.45f;
        const float t1 = juce::jlimit(8.f, (float) dl.n - 8.f, T * rt[0] * sc), t2 = juce::jlimit(8.f, (float) dl.n - 8.f, T * rt[1] * sc), t3 = juce::jlimit(8.f, (float) dl.n - 8.f, T * rt[2] * sc);
        const float g2 = juce::jlimit(0.f, 1.f, p.k[2] * 2.f), g3 = juce::jlimit(0.f, 1.f, p.k[2] * 2.f - 1.f);
        const float norm = 1.f / (1.f + 0.7f * g2 + 0.5f * g3);
        const float xl = dl.read(t1) + g2 * 0.7f * dl.read(t2) + g3 * 0.5f * dl.read(t3);
        const float xr = dr.read(t1 * 1.01f) + g2 * 0.7f * dr.read(t2 * 0.99f) + g3 * 0.5f * dr.read(t3 * 1.02f);
        const float tapL = dl.read(t3), tapR = dr.read(t3 * 1.02f);
        const float dark = 0.12f + 0.88f * (1.f - p.k[4]) * (1.f - p.k[4]);
        fl += (tapL - fl) * dark; fr += (tapR - fr) * dark;
        const float fb = p.fz ? 0.985f : p.k[3] * 0.92f;
        const float in = p.fz ? 0.f : 1.f;
        dl.push(std::tanh(l * in + fl * fb)); dr.push(std::tanh(r * in + fr * fb));
        const float mx = mixm(p.k[5], m) * g;
        l += xl * norm * mx * 1.3f; r += xr * norm * mx * 1.3f;
    }
};

//------------------------------------------------------------------ PUMP (tempo-synced ducking)
struct PumpFx
{
    float ph = 0.f, fs = 44100.f, g = 1.f;
    void prepare(float sr) { fs = sr; reset(); }
    void reset() { ph = 0.f; g = 1.f; }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        static const float beats[4] = { 1.f, 0.5f, 2.f, 4.f };
        const float cyc = 60.f / std::max(40.f, p.bpm) * beats[juce::jlimit(0, 3, p.c1)];
        ph += 1.f / (fs * cyc); if (ph >= 1.f) ph -= 1.f;
        const float depth = 0.92f * p.k[0], a = 0.005f + 0.2f * p.k[1], shape = 0.6f + 3.f * (1.f - p.k[2]);
        const float env = ph < a ? ph / a : std::pow(juce::jlimit(0.f, 1.f, 1.f - (ph - a) / (1.f - a)), shape);
        const float tgt = 1.f - depth * env;
        g += (tgt - g) * 0.02f;
        const float mx = mixm(p.k[3], m);
        l = l * (1.f - mx) + l * g * mx; r = r * (1.f - mx) + r * g * mx;
    }
};

//------------------------------------------------------------------ WIDTH (M/S width, mono bass, mono-safe haas)
struct WidthFx
{
    std::vector<float> d; int w = 0, size = 1; float lp = 0.f, fs = 44100.f;
    void prepare(float sr) { fs = sr; size = (int) (sr * 0.02f) + 4; d.assign((size_t) size, 0.f); reset(); }
    void reset() { std::fill(d.begin(), d.end(), 0.f); w = 0; lp = 0.f; }
    void process(float& l, float& r, const SlotP& p, const FxMod& m, float)
    {
        float mid = 0.5f * (l + r), side = 0.5f * (l - r);
        if (p.c1 == 1) { const float mx = mixm(p.k[3], m); l = l * (1.f - mx) + mid * mx; r = r * (1.f - mx) + mid * mx; return; }
        side *= p.k[0] * 2.f;
        if (p.k[1] > 0.01f)                                               // everything below the corner is mono
        {
            const float fc = 40.f + 360.f * p.k[1], a = 1.f - std::exp(-2.f * kPi * fc / fs);
            lp += (side - lp) * a; side -= lp;
        }
        d[(size_t) w] = mid; w = (w + 1) % size;
        const int dl = juce::jlimit(1, size - 1, (int) (fs * (0.003f + 0.012f * p.k[2])));
        const float del = d[(size_t) ((w - dl + size * 2) % size)];
        side += del * p.k[2] * 0.45f;                                     // side-only: cancels in mono
        const float yl = mid + side, yr = mid - side;
        const float mx = mixm(p.k[3], m);
        l = l * (1.f - mx) + yl * mx; r = r * (1.f - mx) + yr * mx;
    }
};

//------------------------------------------------------------------ slots
struct Slot
{
    DriftFx drift; GrainFx grain; ShiftFx shift; ReverseFx rev; TapeFx tape; VinylFx vinyl; CrushFx crush; DriveFx drive;
    ChorusFx chorus; PhaserFx phaser; TremFx trem; FilterFx filt; CompFx comp; VerbFx verb;
    LooperFx looper; StretchFx stretch; ScanFx scan; PumpFx pump; WidthFx width;
    int lastType = -1; float g = 0.f; bool active = false;
    // mask: which effect types this slot may ever run (their buffers are allocated here, never on the audio thread)
    void prepare(float sr, unsigned mask = 0x7FFFFu)
    {
        auto on = [&](int t) { return (mask >> t) & 1u; };
        if (on(0)) drift.prepare(sr); if (on(1)) grain.prepare(sr); if (on(2)) shift.prepare(sr); if (on(3)) rev.prepare(sr); if (on(4)) tape.prepare(sr);
        if (on(5)) vinyl.prepare(sr); if (on(6)) crush.prepare(sr); if (on(7)) drive.prepare(sr); if (on(8)) chorus.prepare(sr); if (on(9)) phaser.prepare(sr);
        if (on(10)) trem.prepare(sr); if (on(11)) filt.prepare(sr); if (on(12)) comp.prepare(sr); if (on(13)) verb.prepare(sr);
        if (on(14)) looper.prepare(sr); if (on(15)) stretch.prepare(sr); if (on(16)) scan.prepare(sr); if (on(17)) pump.prepare(sr); if (on(18)) width.prepare(sr);
        lastType = -1; g = 0.f; active = false; allowed = mask;
    }
    unsigned allowed = 0x7FFFFu;
    void reset(int t)
    {
        switch (t)
        {
            case 0: drift.reset(); break; case 1: grain.reset(); break; case 2: shift.reset(); break; case 3: rev.reset(); break;
            case 4: tape.reset(); break; case 5: vinyl.reset(); break; case 6: crush.reset(); break; case 7: drive.reset(); break;
            case 8: chorus.reset(); break; case 9: phaser.reset(); break; case 10: trem.reset(); break; case 11: filt.reset(); break;
            case 12: comp.reset(); break; case 13: verb.reset(); break;
            case 14: looper.reset(); break; case 15: stretch.reset(); break; case 16: scan.reset(); break; case 17: pump.reset(); break; default: width.reset(); break;
        }
    }
    void run(int t, float& l, float& r, const SlotP& p, const FxMod& m, float tone)
    {
        switch (t)
        {
            case 0: drift.process(l, r, p, m, tone); break; case 1: grain.process(l, r, p, m, tone); break; case 2: shift.process(l, r, p, m, tone); break;
            case 3: rev.process(l, r, p, m, tone); break; case 4: tape.process(l, r, p, m, tone); break; case 5: vinyl.process(l, r, p, m, tone); break;
            case 6: crush.process(l, r, p, m, tone); break; case 7: drive.process(l, r, p, m, tone); break; case 8: chorus.process(l, r, p, m, tone); break;
            case 9: phaser.process(l, r, p, m, tone); break; case 10: trem.process(l, r, p, m, tone); break; case 11: filt.process(l, r, p, m, tone); break;
            case 12: comp.process(l, r, p, m, tone); break; case 13: verb.process(l, r, p, m, tone); break;
            case 14: looper.process(l, r, p, m, tone); break; case 15: stretch.process(l, r, p, m, tone); break; case 16: scan.process(l, r, p, m, tone); break; case 17: pump.process(l, r, p, m, tone); break; default: width.process(l, r, p, m, tone); break;
        }
    }
    void process(int t, float& l, float& r, const SlotP& p, const FxMod& m, float tone)
    {
        t = juce::jlimit(0, kNumPedals - 1, t);
        if (! ((allowed >> t) & 1u)) return;                         // type not prepared in this slot
        if (t != lastType) { reset(t); lastType = t; g = 0.f; active = false; }
        if (t <= 2 || (t >= 14 && t <= 16)) { run(t, l, r, p, m, tone); return; }      // these keep their own tails / bypass handling
        g += ((p.on ? 1.f : 0.f) - g) * 0.004f;
        if (! p.on && g < 0.001f) { if (active) { reset(t); active = false; } return; }
        active = true;
        float yl = l, yr = r; run(t, yl, yr, p, m, tone);
        l = l * (1.f - g) + yl * g; r = r * (1.f - g) + yr * g;
    }
};

struct PedalChain
{
    Slot slot[kNumFixed];               // the looper pedal
    Slot fxs[5];                        // FX section
    float mph = 0.f, fsr = 44100.f, bpm = 120.f, envf[3] = {}, envB = 0.f, lfoNow = 0.f;
    void prepare(double sr)
    {
        fsr = (float) sr;
        for (int i = 0; i < kNumFixed; ++i) slot[i].prepare((float) sr, 1u << kFixedPedal[i]);
        unsigned fxMask = 0; for (int t = 0; t < kNumPedals; ++t) if (isFxType(t)) fxMask |= 1u << t;
        for (auto& f : fxs) f.prepare((float) sr, fxMask);
    }
    static SlotP slotOf(const Snap& p, int n)
    {
        SlotP s;
#define HPS_FILL(N) { s.k[0] = p.p##N##_k1; s.k[1] = p.p##N##_k2; s.k[2] = p.p##N##_k3; s.k[3] = p.p##N##_k4; s.k[4] = p.p##N##_k5; s.k[5] = p.p##N##_k6; \
                      s.c1 = (int) std::lround(p.p##N##_c1); s.c2 = (int) std::lround(p.p##N##_c2); s.t = p.p##N##_t > 0.5f; s.on = p.p##N##_on > 0.5f; s.fz = p.p##N##_fz > 0.5f; s.in = (int) std::lround(p.p##N##_in); \
                      s.dip = (p.p##N##_d1 > .5f ? 1u : 0u) | (p.p##N##_d2 > .5f ? 2u : 0u) | (p.p##N##_d3 > .5f ? 4u : 0u) | (p.p##N##_d4 > .5f ? 8u : 0u) | (p.p##N##_d5 > .5f ? 16u : 0u) | (p.p##N##_d6 > .5f ? 32u : 0u) | (p.p##N##_d7 > .5f ? 64u : 0u) | (p.p##N##_d8 > .5f ? 128u : 0u); }
        (void) n; HPS_FILL(1)
#undef HPS_FILL
        return s;
    }
    static SlotP fxOf(const Snap& p, int n, int& type)
    {
        SlotP s;
#define HPS_FILLX(N) { s.k[0] = p.x##N##_k1; s.k[1] = p.x##N##_k2; s.k[2] = p.x##N##_k3; s.k[3] = p.x##N##_k4; s.k[4] = p.x##N##_k5; s.k[5] = p.x##N##_k6; \
                       s.c1 = (int) std::lround(p.x##N##_c1); s.c2 = (int) std::lround(p.x##N##_c2); s.t = p.x##N##_t > 0.5f; s.on = p.x##N##_on > 0.5f; s.fz = p.x##N##_fz > 0.5f; type = (int) std::lround(p.x##N##_type); }
        switch (n) { case 0: HPS_FILLX(1) break; case 1: HPS_FILLX(2) break; case 2: HPS_FILLX(3) break; case 3: HPS_FILLX(4) break; default: HPS_FILLX(5) break; }
#undef HPS_FILLX
        return s;
    }
    // taps (optional): sample A / B alone. A pedal whose input is A, B or Cross processes that tap and swaps it for the original in the mix.
    void process(float* L, float* R, int n, const Snap& p, const float* aL = nullptr, const float* aR = nullptr, const float* bL = nullptr, const float* bR = nullptr)
    {
        SlotP sp[1] = { slotOf(p, 0) };
        for (auto& q : sp) { q.bpm = bpm; if (aL == nullptr) q.in = 0; }
        SlotP fp[5]; int fty[5];
        for (int i = 0; i < 5; ++i) { fp[i] = fxOf(p, i, fty[i]); fp[i].bpm = bpm; }
        int tremSlot = -1;                                         // the first Trem in the FX rack is the motion LFO
        for (int f = 0; f < 5; ++f) if (fty[f] == kPedalTrem && fp[f].on) { tremSlot = f; break; }
        const int dest = tremSlot >= 0 ? juce::jlimit(0, 2, fp[tremSlot].c2) : 0;
        const float motion = tremSlot >= 0 ? fp[tremSlot].k[4] : 0.f;
        const float tone = 0.75f;
        for (int i = 0; i < n; ++i)
        {
            FxMod m0;                                              // looper: untouched
            FxMod m;                                               // FX section: motion LFO + the XY pad's vertical wet macro
            const float lf = lfoNow * motion;
            if (dest == 0) m.mix = lf * 0.9f; else if (dest == 1) m.pitch = lf * 3.f; else m.tone = lf * 0.45f;
            m.mix += (p.s_y - 0.5f) * 1.8f;
            float l = L[i], r = R[i];
            float tA[2] = { 0.f, 0.f }, tB[2] = { 0.f, 0.f };
            if (aL != nullptr) { tA[0] = aL[i]; tA[1] = aR[i]; tB[0] = bL[i]; tB[1] = bR[i]; }
            if (aL != nullptr) { const float a = std::max(std::fabs(tB[0]), std::fabs(tB[1])); envB += (a - envB) * (a > envB ? 0.01f : 0.0006f); }
            const float lfr = lfoNow;                              // DIP "L" source = the motion LFO of the Trem effect
            for (int s = 0; s < kNumFixed; ++s)
            {
                const int sel = sp[s].in;                         // 0 mix, 1 A, 2 B, 3 cross (A, clocked by B's dynamics)
                float* t = sel == 2 ? tB : tA;
                float il = sel == 0 ? l : t[0], ir = sel == 0 ? r : t[1];
                const SlotP* q = &sp[s]; SlotP mq;
                const bool needDip = (sp[s].dip & 0x3Fu) != 0, cross = sel == 3;
                if (needDip || cross)
                {
                    mq = sp[s];
                    const float a = cross ? envB : std::max(std::fabs(il), std::fabs(ir));
                    if (needDip)                                    // DIP bank: shared LFO / envelope follower -> knobs 1..6
                    {
                        if (! cross) { envf[s] += (a - envf[s]) * (a > envf[s] ? 0.01f : 0.0008f); }
                        const float ev = cross ? a : envf[s];
                        const float src = (sp[s].dip & 128u) ? juce::jlimit(0.f, 1.f, ev * 3.f) * 1.4f - 0.2f : lfr;
                        const float mv = ((sp[s].dip & 64u) ? -0.4f : 0.4f) * src;
                        for (int k = 0; k < 6; ++k) if (mq.dip & (1u << k)) mq.k[k] = juce::jlimit(0.f, 1.f, mq.k[k] + mv);
                    }
                    if (cross) mq.xenv = envB;
                    q = &mq;
                }
                float yl = il, yr = ir;
                slot[s].process(kFixedPedal[s], yl, yr, *q, m0, tone);
                if (sel == 0) { l = yl; r = yr; }
                else { l += yl - il; r += yr - ir; t[0] = yl; t[1] = yr; }
            }
            for (int f = 0; f < 5; ++f) fxs[f].process(juce::jlimit(0, kNumPedals - 1, fty[f]), l, r, fp[f], m, tone);
            lfoNow = tremSlot >= 0 ? fxs[tremSlot].trem.lfo : 0.f;
            L[i] = l; R[i] = r;
        }
    }
};
} // namespace hps
