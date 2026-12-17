"""v34 usability pass: factory presets must be playable out of the box.
No detuned or wobbling pitch: pitch-shifting FX are off, the grain pedal stays at unison, the tremolo never acts on pitch, the
wheel/auto modulation goes to the filter only, analog drift is small, tape/delay wobble is capped and no source sound with a bend,
slide, drop or warp in its name is used."""
import os, re

BAD_SOUND = re.compile(r'wonk|drop|bend|detun|warp|dive|slide|sour|reverse', re.I)
FX_SHIFT, FX_DRIFT, FX_TAPE, FX_SCAN = 2, 0, 3, 16


def _kv(spec):
    d = {}
    for part in spec.split(';'):
        k, _, v = part.partition('=')
        if k: d[k] = v
    return d


def _num(d, k, default=0.0):
    try: return float(d.get(k, default))
    except ValueError: return default


def _cap(d, k, hi):
    if k in d and _num(d, k) > hi: d[k] = f'{hi:g}'


def apply(OUT, ALL):
    stem = lambda e: os.path.splitext(os.path.basename(e['file']))[0]
    byname = {e['name'].lower(): e for e in ALL}
    stats = dict(shift_off=0, grain=0, trem=0, scan=0, wobble=0, sound=0, drift=0, wheel=0)
    for p in OUT:
        d = _kv(p['spec'])
        # 1 pitch-shifting FX off
        for n in range(1, 6):
            t = int(_num(d, f'x{n}_type', -1))
            if d.get(f'x{n}_on') != '1': continue
            if t == FX_SHIFT: d[f'x{n}_on'] = '0'; stats['shift_off'] += 1
            elif t == FX_DRIFT: _cap(d, f'x{n}_k3', .22)                   # tape delay wobble
            elif t == FX_TAPE: _cap(d, f'x{n}_k1', .3); _cap(d, f'x{n}_k2', .25); stats['wobble'] += 1
            elif t == FX_SCAN:
                _cap(d, f'x{n}_k2', .3)
                if d.get(f'x{n}_c2') != '0': d[f'x{n}_c2'] = '0'; stats['scan'] += 1   # taps follow the playing dynamics, not an LFO
        # 2 grain pedal: unison only, little scatter
        if d.get('p3_on') == '1':
            if d.get('p3_c1') != '1': d['p3_c1'] = '1'; stats['grain'] += 1
            _cap(d, 'p3_k3', .35)
        # 3 tremolo never on pitch
        if d.get('p2_on') == '1' and d.get('p2_c2') == '1': d['p2_c2'] = '0'; stats['trem'] += 1
        # 4 the LFO / wheel-mod section is gone from the UI: presets carry no LFO motion, the mod wheel simply opens the filter
        for k in ('l_rate', 'l_delay', 'l_tri', 'l_saw', 'l_sq', 'w_mix', 'w_amt', 'w_auto', 'w_filt', 'w_f1'):
            if k in d: del d[k]
        stats['wheel'] += 1
        # 5 analog drift is a hint, not a detune
        if _num(d, 'm_drift') > .12: d['m_drift'] = '0.12'; stats['drift'] += 1
        # 6 no bend / slide / drop sounds
        for k, sk in (('s_a', 'A'), ('s_b', 'B')):
            nm = d.get(k, '')[1:]
            if not BAD_SOUND.search(nm): continue
            e = byname.get(nm.lower())
            if e is None:                                                   # an accent layer
                d[k] = '@Accent_Ok'; p[sk] = 'Accent_Ok'
            else:
                pool = [x for x in ALL if x['fam'] == e['fam'] and x['cat'] == e['cat'] and not BAD_SOUND.search(x['name'])]
                pool = pool or [x for x in ALL if x['fam'] == e['fam'] and not BAD_SOUND.search(x['name'])]
                best = min(pool, key=lambda x: abs(x['dur'] - e['dur']))
                d[k] = '@' + best['name']; p[sk] = stem(best)
            stats['sound'] += 1
        p['spec'] = ';'.join(f'{k}={v}' for k, v in d.items())
    return stats
