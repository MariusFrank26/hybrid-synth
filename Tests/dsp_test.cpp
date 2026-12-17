#include <chrono>
#include <juce_audio_basics/juce_audio_basics.h>
#include "../Source/Dsp.h"
#include "../Source/Library.h"
#include "../Source/Arp.h"
#include <cstdio>
#include <cstdlib>
int main()
{

    if (std::getenv("HPS_ARPTEST"))
    {
        for (int mode : { 0, 1, 2, 4, 5 })
        {
            hps::Arp a; hps::Arp::Settings st; st.on = true; st.mode = mode; st.rate = 3; st.oct = 1; st.gate = .5f; st.swing = 0.f;
            std::printf("mode %d:", mode); long t0 = 0;
            for (int blk = 0; blk < 120; ++blk)
            {
                juce::MidiBuffer in, out;
                if (blk == 0) { in.addEvent(juce::MidiMessage::noteOn(1, 64, (juce::uint8) 100), 10); in.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8) 100), 20); in.addEvent(juce::MidiMessage::noteOn(1, 67, (juce::uint8) 100), 30); }
                if (blk == 110) { in.addEvent(juce::MidiMessage::noteOff(1, 60), 5); in.addEvent(juce::MidiMessage::noteOff(1, 64), 6); in.addEvent(juce::MidiMessage::noteOff(1, 67), 7); }
                a.process(in, out, 256, 48000.0, 120.0, -1.0, st);
                for (const auto m : out) { const auto mm = m.getMessage(); if (blk < 50 && mm.isNoteOn()) std::printf(" %d@%ld", mm.getNoteNumber(), t0 + m.samplePosition); if (blk >= 110 && mm.isNoteOff()) std::printf(" off%d", mm.getNoteNumber()); }
                t0 += 256;
            }
            std::printf("\n");
        }
        return 0;
    }
    hps::Engine e; hps::PedalChain fx; e.prepare(48000); fx.prepare(48000);
    int bad = 0;
    // ---- every pedal type in every slot: defaults, all knobs min, all knobs max
    {
        const float sr = 48000.f; const int N = 48000 * 3;
        std::vector<float> in((size_t) N);
        for (int n0 = 0; n0 < N; ++n0) { const float t = (float) n0 / sr; const float env = std::exp(-3.f * std::fmod(t, 1.f)); in[(size_t) n0] = 0.25f * env * (std::sin(2 * 3.14159f * 220.f * t) + 0.5f * std::sin(2 * 3.14159f * 330.f * t) + 0.3f * std::sin(2 * 3.14159f * 880.f * t)); }
        std::printf("pedal  mode      in-rms  out-rms  peak\n");
        for (int t = std::getenv("HPS_FROMTYPE") ? std::atoi(std::getenv("HPS_FROMTYPE")) : 0; t < hps::kNumPedals; ++t)
            for (int mode = 0; mode < 4; ++mode)
            {
                hps::PedalChain pc; pc.prepare(sr);
                hps::Snap s; for (auto& d : hps::paramDefs()) {
#define X(n) if (std::string(d.id) == #n) s.n = d.def;
                    HPS_PARAM_LIST(X)
#undef X
                }
                const auto& pd = hps::kPedals[t];
                float kv[6]; for (int k = 0; k < 6; ++k) kv[k] = mode == 0 ? pd.k[k] : (mode == 1 ? 0.f : (mode == 2 ? 1.f : 0.5f));
#define SETSLOT(P, ISFX) { s.P##_on = 1.f; s.P##_k1 = kv[0]; s.P##_k2 = kv[1]; s.P##_k3 = kv[2]; s.P##_k4 = kv[3]; s.P##_k5 = kv[4]; s.P##_k6 = kv[5]; \
                    s.P##_c1 = (float) pd.c1; s.P##_c2 = (float) pd.c2; s.P##_t = mode == 3 ? 1.f : 0.f; \
                    if (mode == 3) { s.P##_c1 = 1.f; s.P##_c2 = 1.f; } }
                if (hps::isFxType(t)) { s.x1_type = (float) t; SETSLOT(x1, true) }
                else if (t == hps::kPedalLooper) SETSLOT(p1, false)
                else if (t == hps::kPedalTrem) SETSLOT(p2, false)
                else SETSLOT(p3, false)
#undef SETSLOT
                std::vector<float> L(in), R(in);
                for (int b = 0; b < N; b += 256) { { const float fzv = (mode == 0 || mode == 3) && ((b / 24000) % 2 == 1) ? 1.f : 0.f; s.x1_fz = fzv; s.p1_fz = fzv; s.p3_fz = fzv; } pc.process(L.data() + b, R.data() + b, std::min(256, N - b), s); }
                double pk = 0, ss = 0, si = 0; int nb = 0;
                for (int i = 0; i < N; ++i) { const float x = L[i], y = R[i]; if (! std::isfinite(x) || ! std::isfinite(y)) nb++; pk = std::max(pk, (double) std::fabs(x)); ss += x * x; si += in[i] * in[i]; }
                bad += nb;
                const double ri = std::sqrt(si / N), ro = std::sqrt(ss / N);
                const char* mn[4] = { "default", "min", "max", "alt" };
                const bool flag = nb || pk > 1.5 || ro > ri * 4.0 || ro < ri * 0.15;
                if (flag || std::getenv("HPS_VERBOSE")) std::printf("%-7s %-8s %.3f   %.3f   %.2f %s\n", pd.name, mn[mode], ri, ro, pk, flag ? " <-- CHECK" : "");
            }
        std::printf("pedal sweep done, nonfinite=%d\n", bad);
    }
    if (std::getenv("HPS_USERTEST"))
    {
        auto dir = juce::File("/tmp/usertest"); dir.deleteRecursively(); dir.getChildFile("User").createDirectory();
        juce::WavAudioFormat wf;
        auto mk = [&](const char* name, double lead, double amp, double f0)
        {
            const int sr = 44100, n = sr; juce::AudioBuffer<float> b(1, n); b.clear();
            for (int i = (int) (lead * sr); i < n; ++i) { const double t = (i - lead * sr) / sr; b.setSample(0, i, (float) (amp * std::exp(-4 * t) * std::sin(6.2831853 * f0 * t))); }
            b.setSample(0, 10, 0.0008f);          // tiny noise before the hit
            std::unique_ptr<juce::FileOutputStream> os(dir.getChildFile("User").getChildFile(name).createOutputStream());
            std::unique_ptr<juce::AudioFormatWriter> w(wf.createWriterFor(os.release(), sr, 1, 16, {}, 0)); w->writeFromAudioSampleBuffer(b, 0, n);
        };
        mk("kick_late.wav", 0.200, 0.9, 55); mk("quiet_A2.wav", 0.050, 0.05, 220); mk("instant.wav", 0.0, 0.7, 440);
        auto bk = hps::SampleBank::load(dir); bk->loadAllNow();
        for (int i = 0; i < bk->size(); ++i)
        { auto* m = bk->meta(i); float pk = 0; for (float v : m->L) pk = std::max(pk, std::fabs(v));
          std::printf("USER %-14s trim %.3f s  len %.3f s  peak %.2f  root %.0f%s  cat '%s'\n", m->file.toRawUTF8(), m->trimSec, m->dur, pk, m->root, m->rootGuess ? "?" : "", m->cat.toRawUTF8()); }
        std::printf("USER audioCount %d\n", bk->audioCount);
        return 0;
    }
    std::shared_ptr<hps::SampleBank> bank;
    if (auto* env = std::getenv("HPS_SOUNDS")) { bank = hps::SampleBank::load(juce::File(env)); e.setBank(bank.get()); bank->loadAllNow(); std::printf("bank: %d sounds\n", bank->size()); }
    if (bank && std::getenv("HPS_ROUTETEST"))
    {
        hps::Snap s; for (auto& d : hps::paramDefs()) {
#define X(n) if (std::string(d.id) == #n) s.n = d.def;
            HPS_PARAM_LIST(X)
#undef X
        }
        s.m_vol = 0.7f; s.s_lvl = 0.8f; s.s_a = 3 / hps::kSampleDiv; s.s_b = 40 / hps::kSampleDiv; s.s_morph = 0.5f;
        const int N = 256 * 187;
        std::vector<float> L(N), R(N), aL(N), aR(N), bL(N), bR(N);
        e.allOff(); e.noteOn(60, 0.9f, s);
        hps::Engine::Taps tp; tp.aL = aL.data(); tp.aR = aR.data(); tp.bL = bL.data(); tp.bR = bR.data();
        for (int b = 0; b < N; b += 256) { hps::Engine::Taps t2{ tp.aL + b, tp.aR + b, tp.bL + b, tp.bR + b }; e.render(L.data() + b, R.data() + b, 256, s, 0.f, 0.f, &t2); }
        double rm = 0, ra = 0, rb = 0, err = 0;
        for (int i = 0; i < N; ++i) { rm += L[i] * L[i]; ra += aL[i] * aL[i]; rb += bL[i] * bL[i]; const float d = L[i] - aL[i] - bL[i]; err += d * d; }
        std::printf("ROUTE rms main %.4f  A %.4f  B %.4f  residual %.4f\n", std::sqrt(rm / N), std::sqrt(ra / N), std::sqrt(rb / N), std::sqrt(err / N));
        // pedal on A only: B must stay dry
        for (int sel = 0; sel <= 3; ++sel)
        {
            hps::PedalChain pc; pc.prepare(48000);
            hps::Snap q = s; q.p3_on = 1.f; q.p3_in = (float) sel; q.p3_k1 = q.p3_k2 = q.p3_k3 = q.p3_k4 = 0.5f; q.p3_k6 = 1.f;
            std::vector<float> L2(L), R2(R);
            for (int b = 0; b < N; b += 256) pc.process(L2.data() + b, R2.data() + b, 256, q, aL.data() + b, aR.data() + b, bL.data() + b, bR.data() + b);
            double dl = 0; int nb = 0; for (int i = 0; i < N; ++i) { dl += std::fabs(L2[i] - L[i]); if (! std::isfinite(L2[i])) ++nb; }
            std::printf("ROUTE in=%d  mean|change| %.5f  nonfinite %d\n", sel, dl / N, nb);
        }
        // bounce slot: sample from the index range above the bank
        auto smp = std::make_unique<hps::Sample>(); smp->len = 48000; smp->sr = 48000.f; smp->root = 60.f; smp->loop = true; smp->loopS = 0; smp->loopE = 47996; smp->L.assign(48000, 0.f); smp->R = smp->L;
        for (int i = 0; i < 48000; ++i) smp->L[i] = smp->R[i] = 0.5f * std::sin(i * 0.0587f);
        smp->state.store(3); e.setBounce(0, smp.get());
        hps::Snap q = s; q.s_a = (float) hps::kBounceA / hps::kSampleDiv; q.s_loop = 1.f; q.s_morph = 0.f;
        std::vector<float> L3(N), R3(N); e.allOff(); e.noteOn(60, 0.9f, q);
        for (int b = 0; b < N; b += 256) e.render(L3.data() + b, R3.data() + b, 256, q, 0.f, 0.f);
        double r3 = 0; for (int i = 0; i < N; ++i) r3 += L3[i] * L3[i];
        std::printf("ROUTE bounce slot rms %.4f\n", std::sqrt(r3 / N));
        return 0;
    }
    if (bank && ! std::getenv("HPS_SKIP_SWEEP"))
    {
        // every sample, keytracked at 3 pitches, with morph + filter
        for (int i = 0; i < bank->size(); ++i)
        {
            hps::Snap s; for (auto& d : hps::paramDefs()) {
#define X(n) if (std::string(d.id) == #n) s.n = d.def;
                HPS_PARAM_LIST(X)
#undef X
            }
            s.m_vol = 0.7f; s.s_lvl = 0.8f; s.s_a = i / hps::kSampleDiv; s.s_b = ((i + 9) % bank->size()) / hps::kSampleDiv; s.s_morph = 0.35f;
            s.f_cut = 0.9f; s.a_a = 0.f; s.a_s = 1.f; s.a_r = 0.2f; s.w_auto = 0.3f;
            for (int note : { 36, 60, 84 })
            {
                e.allOff(); e.noteOn(note, 0.9f, s);
                const int N = 48000 * 2; std::vector<float> L(N, 0.f), R(N, 0.f);
                for (int b = 0; b < N; b += 256) e.render(L.data() + b, R.data() + b, std::min(256, N - b), s, 0.f, 0.f);
                double pk = 0, ss = 0; for (int k = 0; k < N; ++k) { float x = L[k]; if (! std::isfinite(x)) bad++; pk = std::max(pk, (double) std::fabs(x)); ss += x * x; }
                if (pk < 0.02 || pk > 1.2) std::printf("sample %2d %-18s note %d peak %.3f rms %.3f\n", i, bank->meta(i)->name.toRawUTF8(), note, pk, std::sqrt(ss / N));
            }
        }
        std::printf("sample sweep done, nonfinite=%d\n", bad);
    }
    for (int slot = 0; slot < hps::kFactoryCount; ++slot)
    {
        if (std::getenv("HPS_ONLYOSC") && std::string(hps::kFactory[slot].spec).find("s_a=") != std::string::npos) continue;
        if (std::getenv("HPS_V10"))
        {
            const std::string sp = hps::kFactory[slot].spec; bool hit = false;
            for (const char* k : { "x1_type=14", "x1_type=15", "x1_type=16", "x2_type=15", "x2_type=16", "p1_on=1" }) if (sp.find(k) != std::string::npos) hit = true;
            if (! hit) continue;
        }
        hps::Snap s;
        auto vals = hps::parseSpecRaw(hps::kFactory[slot].spec, bank.get());
        for (auto& d : hps::paramDefs()) {
            float v = vals.count(d.id) ? vals[d.id].v : d.def;
#define X(n) if (std::string(d.id) == #n) s.n = v;
            HPS_PARAM_LIST(X)
#undef X
        }
        s.m_vol = 0.7f;
        e.allOff();
        e.noteOn(48, 1.f, s); e.noteOn(55, 0.8f, s); e.noteOn(64, 0.9f, s);
        double peak = 0, sumsq = 0; const int N = 48000 * 3;
        std::vector<float> L(N, 0.f), R(N, 0.f);
        for (int b = 0; b < N; b += 256) { e.render(L.data() + b, R.data() + b, std::min(256, N - b), s, 0.f, 0.f); }
        fx.process(L.data(), R.data(), N, s);
        for (int i = 0; i < N; ++i) { float x = L[i]; if (!std::isfinite(x)) bad++; peak = std::max(peak, (double) std::fabs(x)); sumsq += x * x; }
        if (std::getenv("HPS_ONLYOSC")) std::printf("OSC %3d %-20s peak %.3f rms %.3f\n", slot, hps::kFactory[slot].name, peak, std::sqrt(sumsq / N));
        if (std::getenv("HPS_PRESET_RMS")) std::printf("RMS %3d %-22s peak %.3f rms %.3f\n", slot, hps::kFactory[slot].name, peak, std::sqrt(sumsq / N));
        if (peak > 1.5 && s.s_lvl < 0.001f) bad++;
        if (peak > 1.2 || peak < 0.04 || sumsq / N > 0.12) std::printf("preset %3d %-20s peak %.3f rms %.3f\n", slot, hps::kFactory[slot].name, peak, std::sqrt(sumsq / N));
    }
    {   // PUMP ducks on the beat, WIDTH keeps mono sum and honours mono check
        hps::PedalChain pc; pc.prepare(48000.0); pc.bpm = 120.f;
        hps::Snap q{}; q.x1_type = 17.f; q.x1_on = 1.f; q.x1_k1 = 1.f; q.x1_k2 = 0.1f; q.x1_k3 = 0.5f; q.x1_k4 = 1.f; q.x1_c1 = 0.f; q.m_vol = 0.7f; q.s_y = 0.5f;
        const int N = 48000 * 2; std::vector<float> L(N, 0.5f), R(N, 0.5f);
        pc.process(L.data(), R.data(), N, q);
        float mn = 9.f, mxv = 0.f; for (int i = 4800; i < N; ++i) { mn = std::min(mn, L[i]); mxv = std::max(mxv, L[i]); }
        std::printf("pump: min %.3f max %.3f\n", mn, mxv); if (! (mn < 0.2f && mxv > 0.45f)) bad++;
        hps::PedalChain pw; pw.prepare(48000.0);
        hps::Snap w{}; w.x1_type = 18.f; w.x1_on = 1.f; w.x1_k1 = 1.f; w.x1_k2 = 0.3f; w.x1_k3 = 0.5f; w.x1_k4 = 1.f; w.s_y = 0.5f;
        std::vector<float> a(N), b(N); for (int i = 0; i < N; ++i) { a[i] = 0.4f * std::sin(i * 0.05f) + 0.2f * std::sin(i * 0.31f); b[i] = 0.4f * std::sin(i * 0.05f + 0.7f); }
        auto a0 = a, b0 = b; pw.process(a.data(), b.data(), N, w);
        double d0 = 0, d1 = 0, ms = 0; for (int i = 9600; i < N; ++i) { d0 += std::fabs(a0[i] - b0[i]); d1 += std::fabs(a[i] - b[i]); ms += std::fabs((a[i] + b[i]) - (a0[i] + b0[i])); if (! std::isfinite(a[i])) bad++; }
        std::printf("width: sideBefore %.1f sideAfter %.1f monoSumDiff %.2f\n", d0, d1, ms); if (d1 < d0 * 1.2) bad++;
        hps::PedalChain pm; pm.prepare(48000.0); w.x1_c1 = 1.f; auto a2 = a0, b2 = b0; pm.process(a2.data(), b2.data(), N, w);
        double dm = 0; for (int i = 9600; i < N; ++i) dm += std::fabs(a2[i] - b2[i]); std::printf("mono check diff %.4f\n", dm); if (dm > 2.0) bad++;
    }
    {   // CPU: 8 voices + five heavy FX for 10 s of 48 kHz audio must run well faster than real time
        juce::File cdir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("hps_cpu_test"); cdir.deleteRecursively(); cdir.createDirectory();
        {   // a 3 s saw-ish tone as the only sound, so the CPU test needs no sample folder
            juce::WavAudioFormat wf; juce::AudioBuffer<float> b(1, 48000 * 3);
            for (int i = 0; i < b.getNumSamples(); ++i) b.setSample(0, i, 0.4f * std::sin(i * 0.0575f) + 0.2f * std::sin(i * 0.17f));
            std::unique_ptr<juce::OutputStream> os(cdir.getChildFile("cpu_A3.wav").createOutputStream());
            if (os) { std::unique_ptr<juce::AudioFormatWriter> w(wf.createWriterFor(os.release(), 48000.0, 1, 16, {}, 0)); w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples()); }
        }
        auto cbank = hps::SampleBank::load(cdir); cbank->loadAllNow();
        hps::Engine ce; ce.prepare(48000.0); ce.setBank(cbank.get()); hps::PedalChain cf; cf.prepare(48000.0); cf.bpm = 120.f;
        hps::Snap s; for (auto& d : hps::paramDefs()) {
#define X(n) if (std::string(d.id) == #n) s.n = d.def;
            HPS_PARAM_LIST(X)
#undef X
        }
        s.m_vol = 0.7f; s.f_res = 0.3f; s.s_lvl = 1.f; s.s_loop = 1.f; s.s_kbd = 1.f; s.s_a = 0.f; s.s_b = 0.f; s.s_morph = 0.4f;
        const float ty[5] = { 13.f, 15.f, 16.f, 3.f, 2.f };
        s.x1_type = ty[0]; s.x2_type = ty[1]; s.x3_type = ty[2]; s.x4_type = ty[3]; s.x5_type = ty[4];
        s.x1_on = s.x2_on = s.x3_on = s.x4_on = s.x5_on = 1.f; s.x1_k6 = s.x2_k6 = s.x3_k6 = s.x4_k4 = s.x5_k6 = 0.5f;
        for (int n : { 36, 43, 48, 52, 55, 60, 64, 67 }) ce.noteOn(n, 0.8f, s);
        const int B = 256, blocks = 48000 * 10 / B; std::vector<float> L(B), R(B);
        const auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocks; ++b) { std::fill(L.begin(), L.end(), 0.f); std::fill(R.begin(), R.end(), 0.f); ce.render(L.data(), R.data(), B, s, 0.f, 0.f); cf.process(L.data(), R.data(), B, s); }
        const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("cpu: %.2f s for 10 s audio (%.1f %% of one core)\n", sec, sec * 10.0);
        if (sec > 6.0) { std::printf("CPU TOO HIGH\n"); bad++; }
    }
    std::printf("presets=%d nonfinite=%d\n", hps::kFactoryCount, bad);
    return bad;
}
