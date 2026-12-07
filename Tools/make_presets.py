#!/usr/bin/env python3
"""Builds the factory preset library (Source/FactoryPresets.h) from the sounds manifest.
usage: python3 Tools/make_presets.py <manifest.json> [calib.json]
Presets reference sounds by file name, so adding sounds later never breaks them. calib.json ({name: rms}) from DspTest rescales levels."""
import json, random, math, sys, collections, os

MAN = sys.argv[1]; CAL = json.load(open(sys.argv[2])) if len(sys.argv) > 2 and os.path.exists(sys.argv[2]) else {}
M = [e for e in json.load(open(MAN)) if not (e['cat'] == 'Drone' and e['dur'] > 20)]   # endless drones make poor presets
rng = random.Random(1207)
use = collections.Counter()

def stem(e): return e['file'][:-4]
def pool(fams=None, cats=None, att=None, dec=None, root=None, cen=None, ex=()):
    out = []
    for e in M:
        if fams and e['fam'] not in fams: continue
        if cats and e['cat'] not in cats: continue
        if att and not (att[0] <= e['att'] <= att[1]): continue
        if dec and not (dec[0] <= e.get('dec_s', 0) <= dec[1]): continue
        if root and not (root[0] <= e['root'] <= root[1]): continue
        if cen and not (cen[0] <= e['cen'] <= cen[1]): continue
        if e in ex: continue
        out.append(e)
    return out
def pick(p, avoid=()):
    p = [e for e in p if e not in avoid] or p
    m = min(use[stem(e)] for e in p)
    c = [e for e in p if use[stem(e)] <= m + 1]
    e = rng.choice(c); use[stem(e)] += 1; return e
def R(a, b, n=2): return round(rng.uniform(a, b), n)
def chance(p): return rng.random() < p

MOOD = {'Dark': (1100, 2600), 'Warm': (2600, 5200), 'Bright': (6500, 12500)}
def mood(w=(.45, .4, .15)): return rng.choices(['Dark', 'Warm', 'Bright'], w)[0]
def cutoff(m): lo, hi = MOOD[m]; return int(math.exp(rng.uniform(math.log(lo), math.log(hi))))

def blend_rms(A, B, morph):
    ga, gb = math.cos(morph * math.pi / 2), math.sin(morph * math.pi / 2)
    return math.sqrt((ga * A['rms']) ** 2 + (gb * (B or A)['rms']) ** 2) + 1e-6
def level(A, B, morph, target=0.2):
    return round(max(0.4, min(1.0, 0.85 * target / blend_rms(A, B, morph))), 2)

def skip_swell(e, lo=.55, hi=.85):
    """start offset (param s_start 0..1, = offset/(0.6*len)) that jumps past a slow attack"""
    if e['att'] < .6: return 0.0
    return round(min(.95, e['att'] * R(lo, hi) / (0.6 * e['dur'])), 2)

# pedal catalogue ids (must match Source/PedalDefs.h)
P_DRIFT, P_GRAIN, P_SHIFT, P_REVERSE, P_TAPE, P_VINYL, P_CRUSH, P_DRIVE, P_CHORUS, P_PHASER, P_TREM, P_FILTER, P_COMP, P_VERB = range(14)

def pedal_settings(t, mood_='Warm', lush=False):
    """returns (k1..k6 list, c1, c2, t_toggle)"""
    k = [.5] * 6; c1 = c2 = 0; tg = 0
    if t == P_DRIFT:   k = [R(.38, .66), R(.22, .45), R(.3, .7), R(.12, .26), 0, 0]; c1 = rng.choice([0, 2, 2]); c2 = 1
    elif t == P_GRAIN: k = [R(.45, .9), R(.45, .85), R(.15, .6), R(.14, .34), 0, 0]; c1 = rng.choice([1, 1, 2, 3]); c2 = rng.choice([0, 0, 1])
    elif t == P_SHIFT:
        k = [R(.5, 1.0), R(.3, .6), R(.3, .55), R(.15, .3), R(.3, .7), R(.16, .36)]; c1 = rng.choice([1, 2, 2]); c2 = rng.choice([0, 1, 2]); tg = 1 if chance(.3) else 0
    elif t == P_REVERSE: k = [R(.4, .6), R(.25, .4), R(.4, .6), R(.2, .4), 0, 0]; c1 = rng.choice([0, 0, 1])
    elif t == P_TAPE:  k = [R(.2, .5), R(.15, .4), R(.3, .6), R(.2, .45), R(.05, .2), R(.6, 1.0)]; c1 = 0; c2 = rng.choice([0, 1, 1])
    elif t == P_VINYL: k = [R(.25, .5), R(.1, .3), R(.15, .4), R(.3, .6), 0, 0]; c1 = rng.choice([0, 0, 1])
    elif t == P_CRUSH: k = [R(.55, .8), R(.5, .75), R(.05, .2), R(.3, .5), 0, 0]; c1 = rng.choice([0, 1])
    elif t == P_DRIVE: k = [R(.2, .4), R(.45, .65), R(.45, .55), R(.3, .5), 0, 0]; c1 = rng.choice([0, 0, 1])
    elif t == P_CHORUS: k = [R(.15, .4), R(.3, .6), R(.3, .55), R(.1, .4), 0, 0]; c1 = rng.choice([0, 0, 1, 3])
    elif t == P_PHASER: k = [R(.15, .35), R(.4, .7), R(.2, .5), R(.35, .6), 0, 0]; c1 = rng.choice([0, 1, 1])
    elif t == P_TREM:  k = [R(.25, .5), R(.3, .6), R(.3, .6), R(.2, .5), 0, 0]; c1 = rng.choice([0, 0, 1]); c2 = rng.choice([0, 0, 1])
    elif t == P_FILTER: k = [R(.4, .6), R(.2, .45), R(.3, .6), R(.2, .4), 0, 0]; c1 = 0; c2 = rng.choice([0, 2, 2])
    elif t == P_COMP:  k = [R(.4, .6), R(.3, .5), R(.3, .5), R(.8, 1.0), 0, 0]; c1 = 1
    elif t == P_VERB:  k = [R(.4, .7), R(.45, .7), R(.35, .6), R(.05, .25) if not lush else R(.2, .4), R(.1, .2), R(.15, .3) if not lush else R(.25, .4)]; c1 = rng.choice([1, 2, 2, 3])
    return [round(x, 2) for x in k], c1, c2, tg

def put_slot(sp, n, t, **kw):
    k, c1, c2, tg = pedal_settings(t, **kw)
    sp[f'p{n}_type'] = t; sp[f'p{n}_on'] = 1
    for j, v in enumerate(k): sp[f'p{n}_k{j+1}'] = v
    sp[f'p{n}_c1'] = c1; sp[f'p{n}_c2'] = c2; sp[f'p{n}_t'] = tg

def fx_kit(sp, kind, tags, mood_, space=None, heavy=False):
    """pedals + bus; mutates spec and tag set. slot1 = colour pedal, slot2/3 = time + space pedals"""
    times = [{'tape': P_DRIFT, 'grain': P_GRAIN, 'shift': P_SHIFT}[x] for x in kind.split('+') if x in ('tape', 'grain', 'shift')]
    if kind == 'all': times = [P_GRAIN, P_SHIFT, P_DRIFT]
    lush = (space or 0) > .5
    # slot 1: colour / movement pedal
    if kind != 'none' and chance(.75):
        col = rng.choices([P_TAPE, P_VINYL, P_CHORUS, P_PHASER, P_TREM, P_COMP, P_DRIVE, P_FILTER], [5, 2, 3, 1, 1, 1, 1, 1])[0]
        if kind == 'all': col = P_TAPE
        put_slot(sp, 1, col, mood_=mood_)
        if col in (P_TAPE, P_VINYL): tags.add('Lofi')
    # slot 2 / 3: time pedal(s), then reverb
    s = 2
    for t in times[:2]:
        put_slot(sp, s, t, mood_=mood_); s += 1
        if t == P_GRAIN: tags.add('Dreamy')
        if t == P_SHIFT: tags.add('Shimmer')
    if kind == 'all' and len(times) > 2: pass
    if s <= 3 and (lush or chance(.45)):
        put_slot(sp, s, P_VERB, mood_=mood_, lush=lush); s += 1
        if sp.get(f'p{s-1}_k4', 0) > .15: tags.add('Shimmer')
    for n in range(1, 4):
        if f'p{n}_type' not in sp: sp[f'p{n}_type'] = n - 1; sp[f'p{n}_on'] = 0
    sp['fx_space'] = space if space is not None else R(.25, .65)
    sp['p_tone'] = {'Dark': R(.4, .6), 'Warm': R(.55, .75), 'Bright': R(.7, .9)}[mood_]
    if chance(.65):
        sp.update(p_depth=R(.12, .42), p_rate=R(.05, .32), p_dest=rng.choice([0, 1, 2, 3]))
    if sp['fx_space'] > .5: tags.add('Lush')

def base(A, B, morph, **kw):
    sp = dict(mx_o1=0, mx_o2=0, mx_noise=0, s_a='@' + stem(A), s_b='@' + stem(B or A), s_morph=morph, s_y=R(.4, .65), s_kbd=1, s_loop=1)
    sp['s_lvl'] = level(A, B, morph, kw.pop('target', .2))
    sp.update(kw); sp['s_tune'] = .5   # TUNE B stays at 0 in every preset (anything else sounds too out of tune)
    return sp

NAMES = {
 'adj': "Velvet Midnight Smoke Neon Hazy Silent Marble Cold Golden Lunar Faded Crimson Ghost Dusty Liquid Frozen Burnt Hollow Phantom Paper Glass Satin Coral Onyx Amber Violet Cobalt Static Ashen Moonlit Rusty Silk Violent Tender Distant Lonely Heavy Soft Bitter Sweet Cloudy Wired Sunken Mirror Stolen Blue Black Slow Late Empty Lost Hidden Burning Frosted Pearl Ivory Smoked Twilight Neon Candle Rain Velour".split(),
 'Keys': "Keys Rhodes Chords Tines Ballad Lounge Suite Room Basement Piano Nights Muse Loop Stab Memory Chop Session".split(),
 'Pad': "Pad Bloom Haze Drift Cloud Aura Canopy Tide Glow Mist Halo Choir Sky Veil Wash Orbit Fog Dream Cascade Horizon".split(),
 'Pluck': "Pluck Pick Strum Tap Spark Tick Snap Stab Flick Chop Sting".split(),
 'Bell': "Bell Chime Glass Crystal Ice Drop Shimmer Charm Music-Box Ring Toll".split(),
 'Lead': "Lead Cry Wail Glide Siren Flight Call Solo Voice Whistle".split(),
 'Bass': "Sub Bass Low Rumble Thump 808 Slide Weight Boom Drop".split(),
 'Atmos': "Atmos Fog Static Night Rain Air Drone Ruins Distance Vapor Haunt Space".split(),
 'FX': "Rise Sweep Swell Reverse Drop Surge Wave Lift Fall".split(),
}
CITY = ["Atlanta", "Memphis", "Houston", "Dallas", "Detroit", "Miami", "Compton", "Harlem"]
names_used = set()
def name_for(t):
    for _ in range(400):
        n = (rng.choice(CITY) + ' ' if chance(.12) else rng.choice(NAMES['adj']) + ' ') + rng.choice(NAMES[t])
        if n not in names_used and len(n) <= 22: names_used.add(n); return n
    n = f'{t} {len(names_used)}'; names_used.add(n); return n

OUT = []
def emit(t, tags, sp, A, B=None):
    tg = set(tags); tg.add(A['fam'])
    if B and B['fam'] != A['fam']: tg.add(B['fam'])
    n = name_for(t)
    spec = ';'.join(f'{k}={v}' for k, v in sp.items())
    OUT.append(dict(name=n, type=t, tags=' '.join(sorted(tg, key=lambda x: (x not in ('Trap', 'RnB', 'Melodic', 'Dark', 'Warm', 'Bright'), x)))[:200], spec=spec, A=stem(A), B=stem(B or A)))

KEYFAM = ['Rhodes', 'Wurli', 'Yamaha', 'Synergy']
PADFAM = ['Gleeman', 'Juno', 'OB8', 'Synthex', 'Synergy']

def keys():
    m = mood((.4, .45, .15))
    A = pick(pool(KEYFAM, ['Decay', 'Pluck', 'Pad', 'Hit']))
    B = pick(pool(PADFAM, ['Pad', 'Swell'])) if chance(.6) else A
    morph = R(.0, .3) if B is not A else 0.0
    short = chance(.5)
    sp = base(A, B, morph, s_loop=0, s_tune=R(.5, .5) if B is A else rng.choice([.5, .5, .75]))
    if B is A: sp['s_tune'] = .5
    sp.update(f_cut=f'{cutoff(m)}Hz', f_res=R(.04, .2), f_env=R(.1, .4), f_a=.002, f_d=R(.3, 1.2), f_s=R(.2, .6), f_kbd=R(.3, .7),
              a_a=R(.002, .01), a_d=R(1.6, 3.4), a_s=(R(0, .12) if short else 1), a_r=R(.3, .9), m_drift=R(.25, .55))
    if sp['s_b'] != sp['s_a']: sp['s_start'] = skip_swell(B)
    tags = {m, rng.choice(['RnB', 'Trap']), rng.choice(['Soulful', 'Sad', 'Melodic', 'Smooth', 'Late Night'.replace(' ', '')])}
    if chance(.35): sp['m_drive'] = R(.18, .4); tags.add('Gritty')
    fx_kit(sp, rng.choices(['tape', 'tape+grain', 'tape+shift', 'grain'], [5, 2, 2, 1])[0], tags, m)
    emit('Keys', tags, sp, A, B if B is not A else None)

def pad():
    m = mood((.5, .38, .12))
    A = pick(pool(PADFAM, ['Pad', 'Swell']))
    B = pick(pool(PADFAM + KEYFAM, ['Pad', 'Swell', 'Decay']), avoid=[A])
    morph = R(.25, .7)
    sp = base(A, B, morph, s_tune=rng.choice([.5, .5, .5, .75, .25, .625]))
    sp.update(f_cut=f'{cutoff(m)}Hz', f_res=R(.03, .18), f_env=R(.05, .25), f_a=R(.2, .6), f_d=R(.8, 2.0), f_s=R(.5, .9), f_kbd=R(.3, .6),
              a_a=R(.08, .7), a_d=1.0, a_s=1, a_r=R(.9, 2.4), m_drift=R(.3, .6), w_auto=R(.2, .7), w_amt=R(.12, .3), w_filt=1, l_rate=R(.1, .3))
    sp['s_start'] = max(skip_swell(A), 0) if chance(.5) else 0
    tags = {m, rng.choice(['Trap', 'RnB', 'Melodic']), rng.choice(['Wide', 'Smooth', 'Evolving', 'Sad', 'Dreamy'])}
    if chance(.25): sp['m_drive'] = R(.15, .35); tags.add('Gritty')
    fx_kit(sp, rng.choices(['tape', 'grain', 'tape+grain', 'tape+shift', 'all'], [2, 3, 3, 2, 1])[0], tags, m, space=R(.4, .8))
    emit('Pad', tags, sp, A, B)

def atmos():
    m = mood((.6, .3, .1))
    A = pick(pool(None, ['Texture', 'Noise', 'Drone', 'Swell', 'Pad'], att=(0, 2.2), ex=[e for e in M if e['fam'] in KEYFAM]))
    B = pick(pool(PADFAM, ['Pad', 'Swell', 'Texture'], att=(0, 2.2)), avoid=[A])
    morph = R(.3, .7)
    sp = base(A, B, morph, s_tune=rng.choice([.5, .5, .25, .75, .375]), target=.17)
    if chance(.3): sp['s_rev'] = 1; sp['s_loop'] = 0
    sp.update(f_cut=f'{cutoff(m)}Hz', f_res=R(.05, .3), f_env=R(.1, .4), f_a=R(.3, .9), f_d=R(1, 3), f_s=R(.5, 1), a_a=R(.3, .9), a_d=1.0, a_s=1, a_r=R(1.5, 3.2),
              m_drift=R(.4, .7), w_auto=R(.4, .9), w_amt=R(.2, .4), w_filt=1, l_rate=R(.05, .2), s_start=skip_swell(A, .3, .7), s_kbd=rng.choice([1, 1, 0]))
    tags = {m, 'Trap', rng.choice(['Eerie', 'Dark', 'Cinematic', 'Haunted', 'Cold']), 'Evolving'}
    fx_kit(sp, rng.choice(['grain', 'tape+grain', 'all']), tags, m, space=R(.55, .85))
    emit('Atmos', tags, sp, A, B)

def pluck():
    m = mood((.35, .3, .35))
    A = pick(pool(None, ['Pluck', 'Hit', 'Decay'], dec=(0, 3.5)))
    B = pick(pool(None, ['Pluck', 'Hit', 'Decay'], dec=(0, 4)), avoid=[A])
    morph = R(.15, .55)
    sp = base(A, B, morph, s_loop=0, s_tune=rng.choice([.5, .5, .75, .625, .25]), target=.2)
    sp.update(f_cut=f'{cutoff(m)}Hz', f_res=R(.05, .3), f_env=R(.2, .55), f_a=.002, f_d=R(.12, .5), f_s=R(.05, .3), f_kbd=R(.4, .8),
              a_a=.002, a_d=R(.3, .9), a_s=0, a_r=R(.15, .4), m_drift=R(.15, .4))
    tags = {m, rng.choice(['Trap', 'Plugg', 'Melodic']), rng.choice(['Hard', 'Short', 'Bouncy', 'Dark', 'Crisp'])}
    if chance(.4): sp['m_drive'] = R(.15, .4); tags.add('Gritty')
    fx_kit(sp, rng.choices(['tape', 'tape+grain', 'tape+shift', 'shift'], [4, 2, 2, 1])[0], tags, m, space=R(.15, .45))
    emit('Pluck', tags, sp, A, B)

def bell():
    m = mood((.2, .3, .5))
    A = pick(pool(['Rhodes', 'Wurli', 'Yamaha', 'Synthex', 'Gleeman', 'Synergy'], ['Decay', 'Pluck', 'Hit'], cen=(1200, 9000), root=(48, 96)))
    B = pick(pool(['Rhodes', 'Wurli', 'Yamaha', 'Synthex', 'Gleeman', 'Synergy'], ['Decay', 'Pluck', 'Hit'], cen=(900, 9000)), avoid=[A])
    sp = base(A, B, R(.2, .5), s_loop=0, s_tune=rng.choice([.75, .75, .6875, .875]), target=.18)
    sp.update(f_cut=f'{cutoff(m if m != "Dark" else "Warm")}Hz', f_res=R(.05, .25), f_env=R(.1, .4), f_d=R(.2, .7), f_s=R(.2, .6), a_a=.002, a_d=R(1.6, 3.6), a_s=0, a_r=R(.6, 1.4), m_drift=R(.2, .4))
    tags = {m, rng.choice(['Trap', 'Plugg', 'Melodic']), rng.choice(['Icy', 'Eerie', 'Sparkly', 'Dark', 'Haunted'])}
    fx_kit(sp, rng.choice(['shift', 'tape+shift', 'tape+grain']), tags, m, space=R(.4, .75))
    emit('Bell', tags, sp, A, B if B is not A else None)

def lead():
    m = mood((.25, .5, .25))
    A = pick(pool(['Gleeman', 'Synthex', 'OB8', 'Juno', 'Yamaha', 'Synergy'], ['Pad', 'Swell', 'Decay'], att=(0, 1.2)))
    B = pick(pool(['Gleeman', 'Synthex', 'OB8', 'Juno', 'Yamaha'], ['Pad', 'Swell'], att=(0, 1.5)), avoid=[A])
    sp = base(A, B, R(.2, .5), s_tune=rng.choice([.5, .5, .75, .5208]), target=.19)
    sp.update(f_cut=f'{cutoff(m)}Hz', f_res=R(.1, .4), f_env=R(.15, .45), f_a=R(.005, .05), f_d=R(.3, .8), f_s=R(.4, .8), f_kbd=R(.5, .9),
              a_a=R(.004, .03), a_d=1.0, a_s=1, a_r=R(.25, .6), m_glide=R(.12, .42), m_drift=R(.3, .5), l_rate=R(.4, .6), l_delay=R(.3, .6), w_auto=R(.15, .45), w_amt=R(.1, .25), w_filt=1)
    sp['s_start'] = skip_swell(A, .5, .9)
    tags = {m, rng.choice(['Trap', 'RnB', 'Melodic']), rng.choice(['Glide', 'Smooth', 'Cry', 'Mono-ish'.replace('-ish', 'ish')]), 'Portamento'}
    fx_kit(sp, rng.choice(['tape', 'tape+shift', 'tape+grain']), tags, m, space=R(.25, .55))
    emit('Lead', tags, sp, A, B)

def bass():
    m = mood((.55, .35, .1))
    A = pick(pool(['Juno', 'Gleeman', 'OB8', 'Rhodes', 'Yamaha', 'Synergy'], ['Decay', 'Pad', 'Pluck', 'Swell'], cen=(0, 1400)))
    sp = base(A, A, R(.35, .55), s_loop=1, s_tune=.25, target=.2)      # layer B = same sound one octave down
    sp.update(mx_o2=R(.25, .5), o2_saw=0, o2_tri=1, o2_pulse=0, o2_freq='-12st', o2_kbd=1,
              f_cut=f'{int(math.exp(rng.uniform(math.log(450), math.log(1500))))}Hz', f_res=R(.08, .3), f_env=R(.2, .5), f_a=.002, f_d=R(.15, .5), f_s=R(.2, .5), f_kbd=R(.5, .9),
              a_a=.003, a_d=1.0, a_s=1, a_r=R(.12, .35), m_glide=R(.08, .35), m_drive=R(.25, .6), m_drift=R(.1, .3), s_start=skip_swell(A, .4, .8))
    tags = {m, 'Trap', rng.choice(['808', 'Sub', 'Heavy', 'Slide', 'Drill'])}
    if sp['m_drive'] > .4: tags.add('Gritty')
    fx_kit(sp, rng.choice(['none', 'none', 'tape']), tags, m, space=R(.03, .15)) if False else None
    sp['fx_space'] = R(.02, .12); sp['p_tone'] = R(.4, .6)
    if chance(.3): sp.update(d_on=1, d_time=R(.3, .5), d_rep=R(.15, .3), d_wob=R(.3, .6), d_mix=R(.08, .16), d_wave=0, d_tail=1)
    emit('Bass', tags, sp, A)

def fxp():
    m = mood((.55, .3, .15))
    A = pick(pool(None, ['Noise', 'Texture', 'Swell', 'Hit'], att=(0, 2.2)))
    B = pick(pool(None, ['Noise', 'Texture', 'Swell', 'Pad'], att=(0, 2.2)), avoid=[A])
    sp = base(A, B, R(.3, .7), s_loop=0, s_rev=chance(.5) and 1 or 0, s_kbd=0, target=.16)
    sp.update(f_cut=f'{cutoff(m)}Hz', f_res=R(.1, .4), f_env=R(.3, .7), f_a=R(.3, 1.2), f_d=R(1, 3), f_s=R(.5, 1), a_a=R(.02, .8), a_d=1.0, a_s=1, a_r=R(1, 3),
              m_drift=R(.3, .6), w_auto=R(.4, .8), w_amt=R(.25, .5), w_filt=1, l_rate=R(.1, .5))
    tags = {m, 'Trap', rng.choice(['Riser', 'Transition', 'Impact', 'Reverse', 'Texture'])}
    fx_kit(sp, rng.choice(['grain', 'all', 'tape+shift']), tags, m, space=R(.55, .85))
    emit('FX', tags, sp, A, B)

PLAN = [(keys, 44), (pad, 46), (atmos, 18), (pluck, 24), (bell, 16), (lead, 18), (bass, 18), (fxp, 12)]
for fn, n in PLAN:
    for _ in range(n): fn()

# optional level calibration from DspTest (name -> measured rms); aim for ~ -19 dBFS rms
for p in OUT:
    r = CAL.get(p['name'])
    if r:
        k = max(.55, min(1.8, 0.115 / max(r, 1e-4)))
        import re
        m_ = re.search(r's_lvl=([0-9.]+)', p['spec']); lv = float(m_.group(1))
        nl = round(max(.2, min(1.0, lv * k)), 2)
        p['spec'] = p['spec'].replace(f's_lvl={m_.group(1)}', f's_lvl={nl}', 1)

order = {t: i for i, t in enumerate(['Keys', 'Pad', 'Pluck', 'Bell', 'Lead', 'Bass', 'Atmos', 'FX'])}
OUT.sort(key=lambda p: (order[p['type']], p['name']))
def q(s): return s.replace('\\', '\\\\').replace('"', '\\"')
lines = ['#pragma once', '// generated by Tools/make_presets.py - do not edit by hand', 'namespace hps {',
         'struct FactoryPreset { const char* name; const char* type; const char* tags; const char* spec; };',
         f'inline const char* kDefaultPreset = "{q(OUT[0]["name"])}";', 'inline const FactoryPreset kFactory[] = {']
for p in OUT: lines.append(f'    {{ "{q(p["name"])}", "{p["type"]}", "{q(p["tags"])}", "{q(p["spec"])}" }},')
lines += ['};', f'inline const int kFactoryCount = {len(OUT)};', '}']
open(os.path.join(os.path.dirname(__file__), '..', 'Source', 'FactoryPresets.h'), 'w').write('\n'.join(lines) + '\n')
json.dump([dict(name=p['name'], type=p['type'], A=p['A'], B=p['B']) for p in OUT], open('/tmp/presets_used.json', 'w'))
print(len(OUT), 'presets;', len({p['A'] for p in OUT} | {p['B'] for p in OUT}), 'distinct sounds;', dict(collections.Counter(p['type'] for p in OUT)))
