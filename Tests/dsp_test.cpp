#include <juce_audio_basics/juce_audio_basics.h>
#include "../Source/Dsp.h"
#include "../Source/Library.h"
#include <cstdio>
#include <cstdlib>
int main()
{
    hps::Engine e; hps::PedalChain fx; e.prepare(48000); fx.prepare(48000);
    int bad = 0;
    std::shared_ptr<hps::SampleBank> bank;
    if (auto* env = std::getenv("HPS_SOUNDS")) { bank = hps::SampleBank::load(juce::File(env)); e.setBank(bank.get()); bank->loadAllNow(); std::printf("bank: %d sounds\n", bank->size()); }
    if (bank)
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
        if (peak > 1.2 || peak < 0.04 || sumsq / N > 0.12) std::printf("preset %3d %-20s peak %.3f rms %.3f\n", slot, hps::kFactory[slot].name, peak, std::sqrt(sumsq / N));
    }
    std::printf("presets=%d nonfinite=%d\n", hps::kFactoryCount, bad);
    return bad;
}
