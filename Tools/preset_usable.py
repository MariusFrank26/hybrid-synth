"""v34 usability pass: factory presets must be playable out of the box.
No detuned or wobbling pitch: pitch-shifting FX are off, the grain pedal stays at unison, the tremolo never acts on pitch, the
wheel/auto modulation goes to the filter only, analog drift is small, tape/delay wobble is capped and no source sound with a bend,
slide, drop or warp in its name is used."""
import os, re

BAD_SOUND = re.compile(r'wonk|drop|bend|detun|warp|dive|slide|sour|reverse', re.I)
FX_SHIFT, FX_DRIFT, FX_TAPE, FX_SCAN, FX_GRAIN, FX_TREM = 2, 0, 3, 16, 1, 10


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


def migrate(d, st):
    """v35: Trem and Grain are ordinary FX types now. Move the old pedal slots p2 (Trem) / p3 (Grain) into free FX slots."""
    if 'p1_type' in d: return
    for pn, ty in ((2, FX_TREM), (3, FX_GRAIN)):
        pre = f'p{pn}_'
        on = d.get(pre + 'on') == '1'
        if on:
            free = [n for n in range(1, 6) if d.get(f'x{n}_on') != '1']
            # prefer a slot that is off and, if all five are used, drop the last one (usually the reverb tail is kept)
            if free:
                n = free[0] if ty == FX_GRAIN else free[-1]
                x = f'x{n}_'
                d[x + 'type'] = str(ty); d[x + 'on'] = '1'
                for k in ('k1', 'k2', 'k3', 'k4', 'k5', 'k6', 'c1', 'c2', 't', 'fz'):
                    d[x + k] = d.get(pre + k, '0.5' if k.startswith('k') else '0')
                st['moved'] += 1
            else: st['dropped'] += 1
        for k in [k for k in d if k.startswith(pre)]: del d[k]
    # the looper is the only pedal left
    for k in [k for k in d if k.startswith(('p2_', 'p3_'))]: del d[k]


def apply(OUT, ALL):
    stem = lambda e: os.path.splitext(os.path.basename(e['file']))[0]
    byname = {e['name'].lower(): e for e in ALL}
    stats = dict(moved=0, dropped=0, shift_neutral=0, grain=0, trem=0, scan=0, wobble=0, sound=0, drift=0, wheel=0)
    for p in OUT:
        d = _kv(p['spec'])
        migrate(d, stats)
        # 1 pitch-shifting FX off
        for n in range(1, 6):
            t = int(_num(d, f'x{n}_type', -1))
            if d.get(f'x{n}_on') != '1': continue
            if t == FX_SHIFT:                                              # pitch echo: pitch always neutral (5th range, knob at 50% = 0 semitones), no ramp
                d[f'x{n}_c1'] = '1'; d[f'x{n}_k1'] = '0.5'; d[f'x{n}_t'] = '0'; stats['shift_neutral'] += 1
            elif t == FX_GRAIN:
                if d.get(f'x{n}_c1') != '1': d[f'x{n}_c1'] = '1'; stats['grain'] += 1
                _cap(d, f'x{n}_k3', .35)
            elif t == FX_TREM:
                if d.get(f'x{n}_c2') == '1': d[f'x{n}_c2'] = '0'; stats['trem'] += 1
            elif t == FX_DRIFT: _cap(d, f'x{n}_k3', .22)                   # tape delay wobble
            elif t == FX_TAPE: _cap(d, f'x{n}_k1', .3); _cap(d, f'x{n}_k2', .25); stats['wobble'] += 1
            elif t == FX_SCAN:
                _cap(d, f'x{n}_k2', .3)
                if d.get(f'x{n}_c2') != '0': d[f'x{n}_c2'] = '0'; stats['scan'] += 1   # taps follow the playing dynamics, not an LFO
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
