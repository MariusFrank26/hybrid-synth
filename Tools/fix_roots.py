#!/usr/bin/env python3
"""Second opinion for sounds whose root note could not be heard (rootGuess = true): harmonic product spectrum on a long window.
usage: python3 fix_roots.py <sounds-folder> [--write]   prints midi estimates; with --write, confident ones are stored in manifest.json"""
import sys, os, json, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_manifest import load
folder = sys.argv[1]; write = '--write' in sys.argv
mf = os.path.join(folder, 'manifest.json'); L = json.load(open(mf)); n = 0
for e in L:
    if not e.get('rootGuess') or e['cat'] in ('Noise', 'Drone') and e['grp'] == 'Texture': continue
    if e['grp'] in ('Texture', 'Accents') or os.path.basename(e['file']).startswith('RIO'): continue   # the original RIO roots stay (presets were tuned against them)
    x, sr = load(os.path.join(folder, e['file']), 12.0); m = x.mean(1)
    st = int(min(len(m) - 1, (e['att'] + 0.15) * sr)); seg = m[st:st + 2 ** 17]
    if len(seg) < 8192: seg = m[:2 ** 17]
    N = 2 ** 18; sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), N)); fr = np.fft.rfftfreq(N, 1 / sr)
    hps = sp.copy()
    for h in (2, 3, 4):
        d = sp[::h]; hps[:len(d)] *= d
    lo, hi = np.searchsorted(fr, 25), np.searchsorted(fr, 1500)
    i = lo + int(hps[lo:hi].argmax()); f0 = fr[i]
    # refine with parabolic interpolation
    a, b, c = np.log(hps[i - 1] + 1e-30), np.log(hps[i] + 1e-30), np.log(hps[i + 1] + 1e-30)
    f0 *= 2 ** ((0.5 * (a - c) / (a - 2 * b + c + 1e-30)) * (fr[1] / f0)) if f0 > 0 else 1
    midi = 69 + 12 * np.log2(f0 / 440); cents = (midi - round(midi)) * 100
    peak = hps[lo:hi].max() / (np.median(hps[lo:hi]) + 1e-30)
    ok = peak > 2e4 and abs(cents) < 25
    print(f"{e['file'][:44]:44s} f0 {f0:7.1f} midi {round(midi):4d} ({cents:+5.0f}c) strength {np.log10(peak):4.1f} {'OK' if ok else '--'}")
    if write and ok: e['root'] = float(round(midi)); e['rootGuess'] = False; n += 1
if write: json.dump(L, open(mf, 'w'), indent=1); print('stored', n)
