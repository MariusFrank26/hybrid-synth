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
                s.p1_type = (float) t; s.p1_on = 1.f; s.p1_k1 = kv[0]; s.p1_k2 = kv[1]; s.p1_k3 = kv[2]; s.p1_k4 = kv[3]; s.p1_k5 = kv[4]; s.p1_k6 = kv[5];
                s.p1_c1 = (float) pd.c1; s.p1_c2 = (float) pd.c2; s.p1_t = mode == 3 ? 1.f : 0.f; s.p_tone = 0.8f;
                if (mode == 3) { s.p1_c1 = 1.f; s.p1_c2 = 1.f; s.p1_d1 = 1.f; s.p1_d2 = 1.f; s.p1_d7 = 1.f; s.p1_d8 = 1.f; }
                if (mode == 2) { s.p1_d3 = 1.f; s.p1_d4 = 1.f; }
                std::vector<float> L(in), R(in);
                for (int b = 0; b < N; b += 256) { s.p1_fz = (mode == 0 || mode == 3) && ((b / 24000) % 2 == 1) ? 1.f : 0.f; pc.process(L.data() + b, R.data() + b, std::min(256, N - b), s); }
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
    std::shared_ptr<hps::SampleBank> bank;
    if (auto* env = std::getenv("HPS_SOUNDS")) { bank = hps::SampleBank::load(juce::File(env)); e.setBank(bank.get()); bank->loadAllNow(); std::printf("bank: %d sounds\n", bank->size()); }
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
            s.m_vol = 0.7f; s.s_lvl = 0.8f; s.s_a = i / hps::kSampleDiv; s.s_b = ((i + 9) % bank->size()) / hps::kSampleDiv; s.s_morph = 0.35f; s.mx_o1 = 0.f; s.mx_o2 = 0.f;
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
        if (peak > 1.2 || peak < 0.04 || sumsq / N > 0.12) std::printf("preset %3d %-20s peak %.3f rms %.3f\n", slot, hps::kFactory[slot].name, peak, std::sqrt(sumsq / N));
    }
    std::printf("presets=%d nonfinite=%d\n", hps::kFactoryCount, bad);
    return bad;
}
