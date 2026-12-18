#!/usr/bin/env python3
"""Analyse a folder of WAV one-shots and write manifest.json (root note, loop points, name, category).
usage: python3 gen_manifest.py <sounds-folder>   (needs numpy). Edit the manifest by hand to fix roots/loops."""
import numpy as np, glob, struct, sys, os, json, re
MAXSEC = 24.0
FAMS = {'OBERHEIM': 'OB8', 'GLEEMAN': 'Gleeman', 'JUNO 60': 'Juno', 'RHODES CHROMA': 'Rhodes', 'SYNTHEX': 'Synthex', 'OLD YAMAHA': 'Yamaha', 'SYNERGY': 'Synergy', 'WURLITZER': 'Wurli'}
OVERRIDE = {23: 48, 24: 48, 71: 48, 34: 48, 72: 48, 45: 48, 47: 48, 73: 48, 62: 36, 67: 72, 68: 78, 32: 48}

def load(f, maxsec=MAXSEC):
    """reads only the first maxsec seconds; handles PCM16/24, float32 and WAVE_FORMAT_EXTENSIBLE"""
    with open(f, 'rb') as fh:
        fh.read(12); fmt = None; d = b''
        while True:
            h = fh.read(8)
            if len(h) < 8: break
            cid, sz = h[:4], struct.unpack('<I', h[4:8])[0]
            if cid == b'fmt ':
                raw = fh.read(sz + (sz & 1)); tag, ch, sr, _, _, bits = struct.unpack('<HHIIHH', raw[:16])
                if tag == 0xFFFE and len(raw) >= 26: tag = struct.unpack('<H', raw[24:26])[0]
                fmt = (tag, ch, sr, bits)
            elif cid == b'data':
                tag, ch, sr, bits = fmt; take = min(sz, int(maxsec * sr) * ch * (bits // 8)); d = fh.read(take); break
            else: fh.seek(sz + (sz & 1), 1)
    tag, ch, sr, bits = fmt
    if tag == 3 and bits == 32: x = np.frombuffer(d[:len(d)//4*4], '<f4')
    elif tag == 1 and bits == 16: x = np.frombuffer(d[:len(d)//2*2], '<i2').astype(np.float32) / 32768
    elif tag == 1 and bits == 24:
        a = np.frombuffer(d[:len(d)//3*3], np.uint8).reshape(-1, 3).astype(np.int32)
        v = a[:, 0] | (a[:, 1] << 8) | (a[:, 2] << 16); v = np.where(v >= 1 << 23, v - (1 << 24), v); x = v.astype(np.float32) / (1 << 23)
    else: raise ValueError("unsupported wav " + f)
    x = x[:len(x)//ch*ch].reshape(-1, ch)
    return x[:int(maxsec * sr)], sr

def analyse(f):
    x, sr = load(f); m = x.mean(1); n = len(m); dur = n / sr
    w = int(sr * .05); env = np.array([np.sqrt((m[i:i+w]**2).mean()) for i in range(0, n - w, w)]); emax = env.max() + 1e-12
    ep = int(env.argmax()); att = ep * .05
    after = np.where(env[ep:] < emax * .01)[0]; dec = after[0] * .05 if len(after) else dur - att
    tail = env[int(len(env)*.6):int(len(env)*.9)]; tailrel = float(tail.mean() / emax) if len(tail) else 0.
    s0 = max(0, min(n - 65536, int(ep * w + .3 * sr))); seg = m[s0:s0+65536]
    if len(seg) < 4096: seg = m[:65536]
    sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), 131072)); fr = np.fft.rfftfreq(131072, 1 / sr)
    cen = float((sp * fr).sum() / max(sp.sum(), 1e-9))
    flat = float(np.exp(np.log(sp[1:20000] + 1e-9).mean()) / (sp[1:20000].mean() + 1e-9))
    a = (seg * np.hanning(len(seg)))[:16384]; ac = np.fft.irfft(np.abs(np.fft.rfft(a, 32768))**2)[:16384]; ac /= ac[0] + 1e-12
    lo, hi = int(sr / 2000), int(sr / 30); lag = lo + int(ac[lo:hi].argmax()); f0 = sr / lag; conf = float(ac[lag])
    th=[float(np.abs(m[i*n//160:max(i*n//160+1,(i+1)*n//160)]).max()) for i in range(160)]; mt=max(th)+1e-9; th=[int(round(100*v/mt)) for v in th]
    seg8=m[:int(8*sr)]; pk=float(np.abs(x).max()); rms=float(np.sqrt((seg8**2).mean()))
    return dict(pk=pk, rms=rms, thumb=th, dur=dur, att=att, dec=dec, tailrel=tailrel, cen=cen, flat=flat, f0=f0, conf=conf, sr=sr, n=n)

def pretty(stem):
    t = re.sub(r'^doza\s*-\s*', 'Doza ', stem, flags=re.I)
    t = t.replace('_', ' '); t = re.sub(r'\s+-\s+', ' ', t); t = re.sub(r'\s*\(1\)$', '', t)
    return re.sub(r'\s+', ' ', t).strip()

def main(folder):
    old = {}
    mf = os.path.join(folder, 'manifest.json')
    if os.path.exists(mf):
        for e in json.load(open(mf)): old[os.path.basename(e['file'])] = e      # keep earlier results (and hand-made fixes)
    files = sorted(glob.glob(os.path.join(folder, '**', '*.wav'), recursive=True),
                   key=lambda p: [os.path.dirname(os.path.relpath(p, folder))] + [int(t) if t.isdigit() else t for t in re.split(r'(\d+)', os.path.basename(p))])
    out = []; new = 0
    for p in files:
        base = os.path.basename(p); stem = base[:-4]; rel = os.path.relpath(p, folder).replace(os.sep, '/'); grp = rel.split('/')[0] if '/' in rel else ''
        if base in old:
            e = dict(old[base]); e['file'] = rel; e['grp'] = grp; e.setdefault('gain', 1.0); out.append(e); continue
        if new >= int(os.environ.get('HPS_MAXNEW', '100000')): continue      # batch mode: run again for the rest
        new += 1
        a = analyse(p)
        fam = grp or 'Sounds'
        root = 48.0; guess = True
        if 40 < a['f0'] < 1500 and a['conf'] >= .85: root = float(round(69 + 12 * np.log2(a['f0'] / 440))); guess = False
        noisy = a['flat'] > .3 or a['conf'] < .8
        if a['dur'] > 12: cat = 'Drone'
        elif noisy: cat = 'Noise' if a['cen'] > 3000 else 'Texture'
        elif a['dur'] < 2.2: cat = 'Hit'
        elif a['att'] >= 1.5: cat = 'Swell'
        elif a['tailrel'] >= .35: cat = 'Pad'
        elif a['att'] < .3 and a['dec'] < 3.5: cat = 'Pluck'
        else: cat = 'Decay'
        if grp == 'Loops': cat = 'Loop'
        loop = None
        if a['dur'] >= 3.0 and a['tailrel'] >= .3 and cat in ('Pad', 'Swell', 'Drone', 'Texture', 'Decay'):
            ls = a['dur'] * .55; le = a['dur'] * .92
            if not noisy:
                per = a['sr'] / (440 * 2 ** ((root - 69) / 12)); L = round((le - ls) * a['sr'] / per) * per; le = ls + L / a['sr']
            loop = [round(ls, 3), round(le, 3)]
        out.append(dict(file=rel, grp=grp, name=pretty(stem), fam=fam, thumb=a['thumb'], pk=round(a['pk'],3), rms=round(a['rms'],4), dec_s=round(a['dec'],2), tailrel=round(a['tailrel'],2), flat=round(a['flat'],3), cat=cat, root=root, rootGuess=guess, loop=loop, maxSec=MAXSEC,
                        dur=round(a['dur'], 2), att=round(a['att'], 2), cen=int(a['cen']), f0=round(a['f0'], 1), conf=round(a['conf'], 2),
                        gain=round(max(1.0, min(0.10 / max(a['rms'], 1e-4), 12.0, 0.9 / max(a['pk'], 1e-4))), 2)))   # quiet sources are lifted when loaded
    json.dump(out, open(mf, 'w'), indent=1)
    from collections import Counter
    print(len(out), 'sounds (', new, 'new )', dict(Counter(o['grp'] for o in out)), dict(Counter(o['cat'] for o in out)), 'loops:', sum(1 for o in out if o['loop']), 'guessed roots:', sum(1 for o in out if o['rootGuess']))

if __name__ == '__main__': main(sys.argv[1])
