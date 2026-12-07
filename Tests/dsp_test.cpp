#include <juce_audio_basics/juce_audio_basics.h>
#include "../Source/Dsp.h"
#include "../Source/Presets.h"
#include <cstdio>
int main()
{
    hps::Engine e; hps::PedalChain fx; e.prepare(48000); fx.prepare(48000);
    int bad = 0;
    for (int slot = 0; slot < 40; ++slot)
    {
        hps::Snap s;
        auto vals = hps::factoryValues(slot);
        for (auto& d : hps::paramDefs()) {
            float v = vals.count(d.id) ? vals[d.id] : d.def;
            if (d.kind == hps::kChoice) {}
#define X(n) if (std::string(d.id) == #n) s.n = v;
            HPS_PARAM_LIST(X)
#undef X
        }
        s.m_vol = 0.7f; s.gr_on = (slot % 3 == 0) ? 1.f : s.gr_on; s.sh_on = (slot % 4 == 0);
        e.allOff();
        e.noteOn(48, 1.f, s); e.noteOn(55, 0.8f, s); e.noteOn(64, 0.9f, s);
        double peak = 0, sumsq = 0; const int N = 48000;
        std::vector<float> L(N, 0.f), R(N, 0.f);
        for (int b = 0; b < N; b += 256) { e.render(L.data() + b, R.data() + b, std::min(256, N - b), s, 0.f, 0.5f); }
        fx.process(L.data(), R.data(), N, s);
        for (int i = 0; i < N; ++i) { float x = L[i]; if (!std::isfinite(x)) bad++; peak = std::max(peak, (double) std::fabs(x)); sumsq += x * x; }
        if (slot < 8 || peak > 1.5 || peak < 0.01) std::printf("slot %2d %-18s peak %.3f rms %.3f\n", slot, hps::factoryName(slot).toRawUTF8(), peak, std::sqrt(sumsq / N));
    }
    std::printf("nonfinite=%d\n", bad);
    return bad;
}
