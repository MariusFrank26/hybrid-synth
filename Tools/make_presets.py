#!/usr/bin/env python3
"""Builds the factory preset library (Source/FactoryPresets.h) from the sounds manifest.
usage: python3 Tools/make_presets.py <manifest.json> [calib.json]
Presets reference sounds by file name, so adding sounds later never breaks them. calib.json ({name: rms}) from DspTest rescales levels."""
import json, random, math, sys, collections, os, re

MAN = sys.argv[1]; CAL = json.load(open(sys.argv[2])) if len(sys.argv) > 2 and os.path.exists(sys.argv[2]) else {}
ALL = json.load(open(MAN))
_ord = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'preset_order_v7.json')))   # original manifest order: keeps the first presets' names stable
_by = {os.path.basename(e['file']): e for e in ALL}
M = [_by[f] for f in _ord if f in _by and not (_by[f]['cat'] == 'Drone' and _by[f]['dur'] > 20)]   # first 196 presets: only the original (RIO) sounds, so their names / settings never change
rng = random.Random(1207)
use = collections.Counter()

def stem(e): return os.path.splitext(os.path.basename(e['file']))[0]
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
 'Brass': "Brass Horns Stab Section Swell Blast Sax Trumpet Fanfare Muted".split(),
 'Strings': "Strings Ensemble Cello Violins Pizzicato Section Legato Bow Quartet".split(),
 'Choir': "Choir Voices Chorale Hymn Ahh Wash Cloud".split(),
 'Guitar': "Guitar Strum Pick Tines Pluck Chords Licks Fingerstyle Amp Riff".split(),
 'Winds': "Flute Breath Whistle Reed Wind Pipe Piccolo Air".split(),
 'World': "Koto Oud Duduk Strings Silk Road Bazaar Temple Caravan Pluck".split(),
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
    tg = set(tags)
    if A['fam']: tg.add(A['fam'])
    if B and B['fam'] and B['fam'] != A['fam']: tg.add(B['fam'])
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

OLD_NAMES = {p['name'] for p in OUT}
DEFAULT_NAME = min(OUT, key=lambda p: (['Keys','Pad','Pluck','Bell','Lead','Bass','Atmos','FX'].index(p['type']), p['name']))['name']

# =====================================================================================================
# v7.1 - presets for the instrument sounds (brass, guitar, flute, strings, ethnic, bass) + layered synth mixes
# (kept separate from the first 196 presets: own random stream, so those names / settings never change)
# =====================================================================================================
for p in OUT:      # tame the first set: less drive, less hiss / crackle
    def cap(key, hi):
        m_ = re.search(rf'(?<![a-z0-9_]){key}=([0-9.]+)', p['spec'])
        if m_ and float(m_.group(1)) > hi: p['spec'] = p['spec'].replace(f'{key}={m_.group(1)}', f'{key}={hi}', 1)
    cap('m_drive', .22 if p['type'] != 'Bass' else .4)
    for n in (1, 2, 3):
        if f'p{n}_type={P_TAPE};' in p['spec']: cap(f'p{n}_k5', .1)
        if f'p{n}_type={P_VINYL};' in p['spec']: cap(f'p{n}_k1', .3); cap(f'p{n}_k2', .15)

NOSAMPLE = dict(file='none.wav', fam='', rms=.1, att=0, dur=1, cen=1000, root=60, cat='Hit')
ALLENT = ALL
M = [dict(e, rms=e['rms'] * e.get('gain', 1.0)) for e in ALLENT if not (e['cat'] == 'Drone' and e['dur'] > 20) and e.get('grp') != 'Loops']   # loops are phrases, not instruments
rng = random.Random(20261208)

def _G(grp, cats=None, att=None, dur=None, dec=None, rx=None, nrx=None, loop=None, cen=None, stable=True, rmin=0.0, ex=()):
    grp = [grp] if isinstance(grp, str) else grp
    out = []
    for e in M:
        if e['grp'] not in grp or e in ex: continue
        if cats and e['cat'] not in cats: continue
        if att and not (att[0] <= e['att'] <= att[1]): continue
        if dur and not (dur[0] <= e['dur'] <= dur[1]): continue
        if dec and not (dec[0] <= e['dec_s'] <= dec[1]): continue
        if cen and not (cen[0] <= e['cen'] <= cen[1]): continue
        if loop is not None and bool(e['loop']) != loop: continue
        if rx and not re.search(rx, e['file'], re.I): continue
        if nrx and re.search(nrx, e['file'], re.I): continue
        if e['rms'] < rmin: continue
        if stable and e['grp'] not in ('Keys', 'Synth'):
            pd = e.get('pdev', 'x')
            if pd is None or (pd != 'x' and pd > 1.2) or e.get('rootGuess'): continue
        out.append(e)
    return out
RELAX = collections.Counter()
def G(grp, cats=None, **kw):
    """pick-list. If the filters are too tight they are loosened step by step (and counted in RELAX)"""
    out = _G(grp, cats, **kw)
    for step in ('rx', 'dec', 'cen', 'dur', 'loop', 'att', 'rmin', 'stable', 'cats'):
        if len(out) >= 3: break
        RELAX[(str(grp), step)] += 1
        if step == 'cats': cats = None
        else: kw.pop(step, None)
        if step == 'rmin': kw['rmin'] = 0.0
        out = _G(grp, cats, **kw)
    return out

def T(sec): return f'{sec}s'

# ---- pedals for the new set: low noise, little drive -------------------------------------------------
def pedal_settings2(t, lush=False, vintage=False, flange=False):
    k = [.5] * 6; c1 = c2 = 0; tg = 0
    if t == P_DRIFT:   k = [R(.38, .66), R(.2, .4), R(.2, .5), R(.1, .22), 0, 0]; c1 = rng.choice([0, 2, 2]); c2 = 1
    elif t == P_GRAIN: k = [R(.45, .9), R(.45, .85), R(.15, .5), R(.12, .28), 0, 0]; c1 = rng.choice([1, 1, 2, 3]); c2 = rng.choice([0, 0, 1])
    elif t == P_SHIFT: k = [R(.5, 1.0), R(.3, .6), R(.25, .5), R(.15, .3), R(.3, .7), R(.14, .3)]; c1 = rng.choice([1, 2, 2]); c2 = rng.choice([0, 1, 2]); tg = 1 if chance(.25) else 0
    elif t == P_REVERSE: k = [R(.4, .6), R(.25, .4), R(.4, .6), R(.2, .35), 0, 0]
    elif t == P_TAPE:  k = [R(.15, .35), R(.1, .25), R(.2, .4), R(.1, .25), R(.02, .07) if not vintage else R(.06, .12), R(.5, .9)]; c1 = 0; c2 = 0 if not vintage else 1
    elif t == P_VINYL: k = [R(.15, .3), R(.05, .15), R(.1, .3), R(.3, .5), 0, 0]
    elif t == P_CRUSH: k = [R(.5, .65), R(.5, .65), R(.05, .15), R(.35, .55), 0, 0]; c1 = rng.choice([0, 1])
    elif t == P_DRIVE: k = [R(.15, .3), R(.5, .65), R(.5, .55), R(.25, .45), 0, 0]
    elif t == P_CHORUS: k = [R(.15, .35), R(.3, .5), R(.3, .5), R(.1, .3), 0, 0]; c1 = 2 if flange else rng.choice([0, 0, 3, 1])
    elif t == P_PHASER: k = [R(.15, .3), R(.4, .65), R(.2, .4), R(.3, .5), 0, 0]; c1 = 1
    elif t == P_TREM:  k = [R(.25, .45), R(.25, .5), R(.3, .5), R(.2, .4), 0, 0]
    elif t == P_FILTER: k = [R(.4, .6), R(.2, .4), R(.3, .5), R(.2, .4), 0, 0]; c2 = 2
    elif t == P_COMP:  k = [R(.35, .55), R(.3, .5), R(.3, .5), R(.8, 1.0), 0, 0]; c1 = 1
    elif t == P_VERB:  k = [R(.45, .75), R(.5, .75), R(.35, .6), R(.2, .4) if lush else R(0, .18), R(.1, .2), R(.25, .4) if lush else R(.14, .28)]; c1 = rng.choice([1, 2, 2, 3])
    return [round(x, 2) for x in k], c1, c2, tg

def put2(sp, n, t, **kw):
    k, c1, c2, tg = pedal_settings2(t, **kw)
    sp[f'p{n}_type'] = t; sp[f'p{n}_on'] = 1
    for j, v in enumerate(k): sp[f'p{n}_k{j+1}'] = v
    sp[f'p{n}_c1'] = c1; sp[f'p{n}_c2'] = c2; sp[f'p{n}_t'] = tg

def fx2(sp, tags, m, col=(), time=(), verb=.5, lush=False, space=None, vintage=False, flange=False, colp=.75, timep=.7):
    """col / time: lists of pedal ids (one is picked, or none by 1-p). slot1 = colour, slot2 = time, slot3 = reverb"""
    if col and chance(colp):
        t = rng.choice(list(col)); put2(sp, 1, t, vintage=vintage, flange=flange)
        if t in (P_TAPE, P_VINYL): tags.add('Vintage')
    if time and chance(timep):
        t = rng.choice(list(time)); put2(sp, 2, t)
        if t == P_GRAIN: tags.add('Dreamy')
        if t == P_SHIFT: tags.add('Shimmer')
    if chance(verb): put2(sp, 3, P_VERB, lush=lush)
    for n in (1, 2, 3):
        if f'p{n}_type' not in sp: sp[f'p{n}_type'] = n - 1; sp[f'p{n}_on'] = 0
    sp['fx_space'] = space if space is not None else R(.15, .4)
    sp['p_tone'] = {'Dark': R(.45, .65), 'Warm': R(.6, .8), 'Bright': R(.72, .9)}[m]
    if chance(.45): sp.update(p_depth=R(.1, .3), p_rate=R(.05, .25), p_dest=rng.choice([0, 1, 2, 3]))
    if sp['fx_space'] > .45: tags.add('Lush')

def filt(m, res=(.04, .2), env=(.1, .35), d=(.3, 1.0), s=(.3, .7), kbd=(.4, .7)):
    return dict(f_cut=f'{cutoff(m)}Hz', f_res=R(*res), f_env=R(*env), f_a=.002, f_d=R(*d), f_s=R(*s), f_kbd=R(*kbd))
def synth_layer(sp, wave='saw', lvl=.3, oct=0):
    """a plain oscillator under the samples (organic + synthetic)"""
    sp.update(mx_o1=round(lvl, 2), o1_saw=1 if wave == 'saw' else 0, o1_pulse=1 if wave == 'pulse' else 0, o1_freq=f'{12*oct}st' if oct else .5)
def vibrato(sp, amt=(.08, .18), auto=(.15, .35)): sp.update(w_auto=R(*auto), w_amt=R(*amt), w_filt=0, l_rate=R(.4, .6), l_delay=R(.3, .6))
TAGM = lambda: rng.choice(['RnB', 'Trap', 'Melodic'])
def skip(e, lo=.5, hi=.85): return skip_swell(e, lo, hi)

# ------------------------------------------------------------------------------------------------ BRASS
def brass_stab():
    m = mood((.3, .5, .2)); A = pick(G('Brass', ['Hit', 'Pluck'], dur=(0, 3.2), rx=r'Hit|Staccato|Web|drop|suit|hurt'))
    B = pick(G(['Brass', 'Synth'], ['Pad', 'Swell', 'Decay'], att=(.15, 1.5), rx=None if chance(.5) else r'Brass|horn|trumpet|FrenchHorn'), avoid=[A]) if chance(.8) else A
    morph = R(.2, .5) if B is not A else .0
    sp = base(A, B, morph, s_loop=1 if B is not A else 0, target=.2)
    sp.update(filt(m, env=(.2, .45), d=(.2, .5), s=(.1, .4)), a_a='0.004s', a_d=T(R(.35, .8)), a_s=R(.0, .15), a_r=T(R(.15, .35)), m_drift=R(.1, .3), s_start=0)
    tags = {m, TAGM(), rng.choice(['Stab', 'Punchy', 'Bright', 'Hard'])}
    fx2(sp, tags, m, col=[P_COMP, P_CHORUS, P_TREM], time=[P_DRIFT], verb=.7, space=R(.12, .3), colp=.5, timep=.4)
    emit('Brass', tags, sp, A, B if B is not A else None)

def brass_swell():
    m = mood((.4, .45, .15)); A = pick(G('Brass', ['Swell', 'Pad', 'Decay'], att=(.2, 2.5), dur=(3, 14)))
    B = pick(G(['Synth'], ['Pad', 'Swell'], att=(0, 1.2), rx=r'OBERHEIM|SYNTHEX|SYNERGY|GLEEMAN'), avoid=[A])
    morph = R(.3, .6); sp = base(A, B, morph)
    sp.update(filt(m, res=(.03, .15), env=(.05, .2), d=(.8, 2.0), s=(.5, .9)), a_a=T(R(.03, .25)), a_d='4s', a_s=1, a_r=T(R(.6, 1.6)), m_drift=R(.25, .5), s_start=skip(A, .3, .7))
    vibrato(sp)
    tags = {m, TAGM(), rng.choice(['Swell', 'Cinematic', 'Smooth', 'Warm', 'Soulful'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER], time=[P_GRAIN, P_DRIFT], verb=.9, lush=True, space=R(.3, .6), timep=.4)
    emit('Brass', tags, sp, A, B)

def brass_section():
    m = mood((.3, .5, .2)); A = pick(G('Brass', ['Pad', 'Swell', 'Decay'], att=(0, 1.0), dur=(2.5, 14), loop=True))
    B = pick(G('Brass', ['Pad', 'Swell', 'Decay'], att=(0, 1.2), dur=(2.5, 14)), avoid=[A]) if chance(.6) else pick(G('Synth', ['Pad', 'Decay'], att=(0, .6), rx=r'JUNO|OBERHEIM'), avoid=[A])
    morph = R(.25, .6); sp = base(A, B, morph)
    sp.update(filt(m, res=(.05, .2), env=(.15, .35), d=(.4, 1.0), s=(.5, .9)), a_a=T(R(.006, .05)), a_d='4s', a_s=1, a_r=T(R(.25, .7)), m_drift=R(.2, .4), s_start=skip(A, .4, .8))
    vibrato(sp)
    tags = {m, TAGM(), rng.choice(['Smooth', 'Warm', 'Soulful', 'Section', 'Sad'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_COMP, P_PHASER], time=[P_DRIFT], verb=.8, space=R(.2, .4), timep=.3)
    emit('Brass', tags, sp, A, B)

def brass_lofi():
    m = mood((.55, .4, .05)); A = pick(G('Brass', ['Pad', 'Decay', 'Swell'], att=(0, 1.0), dur=(2.5, 14), rx=r'Lofi|Vintage|Vibrato|Sax|Sella|Overage|Muted|Thugger'))
    B = pick(G('Keys', ['Decay', 'Pluck'], cen=(0, 3000)), avoid=[A]) if chance(.5) else A
    morph = R(.15, .4) if B is not A else 0; sp = base(A, B, morph, s_loop=1)
    sp.update(filt(m, d=(.3, .8), s=(.3, .6)), a_a=T(R(.006, .06)), a_d='4s', a_s=R(.6, 1), a_r=T(R(.3, .8)), m_drift=R(.3, .55), s_start=skip(A, .4, .8))
    tags = {m, rng.choice(['RnB', 'Trap']), 'Lofi', rng.choice(['Dusty', 'Smooth', 'Late Night'.replace(' ', '')])}
    fx2(sp, tags, m, col=[P_TAPE, P_VINYL, P_TAPE], time=[P_DRIFT], verb=.5, space=R(.12, .3), vintage=True, colp=.9, timep=.5)
    emit('Brass', tags, sp, A, B if B is not A else None)

# ------------------------------------------------------------------------------------------------ GUITAR
def guitar_pluck():
    m = mood((.3, .45, .25)); A = pick(G('Guitar', ['Pluck', 'Hit', 'Decay'], att=(0, .3), dec=(.8, 4.5), cen=(300, 3500), nrx=r'RC20|Dyno|Lunch|burst', rmin=.004))
    B = pick(G(['Synth', 'Keys'], ['Pad', 'Swell', 'Decay'], att=(.1, 1.2), rx=r'JUNO|GLEEMAN|WURLI|RHODES|SYNERGY|YAMAHA'), avoid=[A]) if chance(.7) else pick(G('Guitar', ['Decay', 'Pluck'], dec=(2, 8), att=(0, .5)), avoid=[A])
    morph = R(.18, .45); sp = base(A, B, morph, s_loop=0, target=.19)
    sp.update(filt(m, env=(.1, .3), d=(.3, .8), s=(.2, .5)), a_a='0.003s', a_d=T(R(.9, 2.8)), a_s=R(0, .25), a_r=T(R(.3, .8)), m_drift=R(.15, .35), s_start=0)
    tags = {m, TAGM(), rng.choice(['Plugg', 'Soulful', 'Melodic', 'Smooth', 'Dreamy', 'Clean'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER, P_TREM, P_COMP], time=[P_DRIFT, P_GRAIN, P_REVERSE], verb=.8, lush=chance(.3), space=R(.15, .4), colp=.55, timep=.5)
    emit('Guitar', tags, sp, A, B)

def guitar_clean():
    m = mood((.35, .45, .2)); A = pick(G('Guitar', ['Hit', 'Pluck'], dur=(.8, 2.4), att=(0, .1), rx=r'^Guitar - [B-E] \(1\)|guitar - A|RGuitar - D|guitar - (command|done|run|fender)'))
    sp = base(A, A, 0, s_loop=0, target=.19)
    sp.update(filt(m, env=(.1, .3), d=(.3, .7), s=(.3, .6)), a_a='0.003s', a_d=T(R(.8, 2.0)), a_s=R(0, .2), a_r=T(R(.25, .6)), m_drift=R(.15, .3))
    if chance(.5): synth_layer(sp, 'saw', R(.05, .1)); sp.update(o1_freq=.5)
    tags = {m, TAGM(), rng.choice(['Clean', 'Soulful', 'Plugg', 'Melodic'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_TREM, P_COMP, P_PHASER], time=[P_DRIFT, P_SHIFT], verb=.8, space=R(.15, .35), colp=.55, timep=.4)
    emit('Guitar', tags, sp, A)

def guitar_ambient():
    m = mood((.5, .4, .1)); A = pick(G('Guitar', ['Decay', 'Pluck', 'Pad', 'Texture'], dec=(3, 12), dur=(3, 12), nrx=r'RC20|Sasuke Guitar no', rmin=.004))
    B = pick(G(['Synth', 'Strings', 'Flute'], ['Pad', 'Swell'], att=(.2, 2.0), dur=(3, 14)), avoid=[A])
    morph = R(.3, .55); sp = base(A, B, morph, s_loop=1, target=.18)
    sp.update(filt(m, res=(.03, .15), env=(.05, .2), d=(.8, 2.0), s=(.5, .9)), a_a=T(R(.01, .12)), a_d='4s', a_s=R(.7, 1), a_r=T(R(.8, 2.2)), m_drift=R(.3, .55), w_auto=R(.2, .5), w_amt=R(.1, .25), w_filt=1, l_rate=R(.08, .2), s_start=skip(B, .3, .6))
    tags = {m, TAGM(), rng.choice(['Ambient', 'Dreamy', 'Wide', 'Evolving'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER], time=[P_GRAIN, P_DRIFT, P_SHIFT], verb=1, lush=True, space=R(.4, .7), timep=.6)
    emit('Guitar', tags, sp, A, B)

def guitar_lead():
    m = mood((.2, .5, .3)); A = pick(G('Guitar', ['Decay', 'Pluck'], dec=(2, 8), att=(0, .7), cen=(500, 3500), rmin=.01, nrx=r'RC20'))
    sp = base(A, A, 0, s_loop=1, target=.19)
    sp.update(filt(m, res=(.05, .2), env=(.1, .3), d=(.3, .8), s=(.4, .8)), a_a=T(R(.004, .02)), a_d='4s', a_s=1, a_r=T(R(.25, .6)), m_glide=R(.1, .35), m_drift=R(.2, .4), s_start=0)
    vibrato(sp)
    if chance(.3): sp['m_drive'] = R(.12, .22)
    tags = {m, TAGM(), 'Glide', rng.choice(['Cry', 'Smooth', 'Mono'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER, P_COMP], time=[P_DRIFT], verb=.8, space=R(.15, .35), timep=.5)
    emit('Lead', tags, sp, A)

# ------------------------------------------------------------------------------------------------ WINDS (flute, piccolo, clarinet, oboe, whistle)
def flute_lead():
    m = mood((.2, .5, .3)); A = pick(G(['Flute', 'Woodwinds'], ['Pad', 'Swell', 'Decay', 'Drone'], att=(0, 2.0), dur=(3, 20), loop=True, nrx=r'Doza|Lotus|Ram|Trill', rmin=.01))
    sp = base(A, A, 0, s_loop=1, target=.19)
    sp.update(filt(m, res=(.05, .2), env=(.1, .25), d=(.4, .9), s=(.5, .9)), a_a=T(R(.02, .12)), a_d='4s', a_s=1, a_r=T(R(.3, .8)), m_glide=R(.08, .3), m_drift=R(.2, .4), s_start=skip(A, .2, .5))
    vibrato(sp)
    tags = {m, TAGM(), rng.choice(['Breathy', 'Smooth', 'Melodic', 'Airy']), 'Glide'}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER], time=[P_DRIFT, P_SHIFT], verb=.9, lush=chance(.4), space=R(.2, .45), timep=.5)
    emit('Winds', tags, sp, A)

def flute_pad():
    m = mood((.4, .45, .15)); A = pick(G(['Flute', 'Woodwinds'], ['Swell', 'Pad', 'Decay'], att=(.2, 2.5), dur=(3, 14), loop=True, rmin=.01))
    B = pick(G('Synth', ['Pad', 'Swell'], att=(0, 1.0), rx=r'JUNO|GLEEMAN|SYNERGY|SYNTHEX'), avoid=[A])
    morph = R(.3, .6); sp = base(A, B, morph, target=.18)
    sp.update(filt(m, res=(.03, .15), env=(.05, .2), d=(.8, 2.0), s=(.5, .9)), a_a=T(R(.05, .35)), a_d='4s', a_s=1, a_r=T(R(.9, 2.4)), m_drift=R(.3, .55), s_start=skip(A, .3, .6))
    vibrato(sp, auto=(.1, .3))
    tags = {m, TAGM(), rng.choice(['Dreamy', 'Airy', 'Wide', 'Smooth'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER], time=[P_GRAIN, P_DRIFT, P_SHIFT], verb=1, lush=True, space=R(.35, .65), timep=.6)
    emit('Winds', tags, sp, A, B)

def flute_pluck():
    m = mood((.25, .4, .35)); A = pick(G(['Flute', 'Woodwinds'], ['Hit', 'Pluck'], dur=(.3, 2.2), rx=r'Staccato|^Flute - [A-P] \(1\)|piccolo|whistle', rmin=.01))
    B = pick(G(['Keys'], ['Pluck', 'Decay'], cen=(900, 5000)), avoid=[A]) if chance(.55) else A
    morph = R(.2, .45) if B is not A else 0; sp = base(A, B, morph, s_loop=0, target=.19)
    sp.update(filt(m, env=(.1, .3), d=(.2, .6), s=(.2, .5)), a_a='0.003s', a_d=T(R(.5, 1.6)), a_s=R(0, .2), a_r=T(R(.2, .5)), m_drift=R(.15, .3), s_start=0)
    tags = {m, rng.choice(['Plugg', 'Trap', 'RnB']), rng.choice(['Bouncy', 'Crisp', 'Melodic', 'Short'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_TREM], time=[P_DRIFT, P_GRAIN], verb=.8, space=R(.15, .4), colp=.4, timep=.6)
    emit('Winds', tags, sp, A, B if B is not A else None)

def whistle_bell():
    m = mood((.15, .35, .5)); A = pick(G(['Flute', 'Woodwinds'], ['Hit', 'Decay', 'Pad'], dur=(.5, 5), cen=(1200, 7000), rx=r'piccolo|whistle|Piccolo|Staccato|Bean|Panning|Trill|Windy', rmin=.01))
    B = pick(G('Keys', ['Decay', 'Pluck'], cen=(1500, 8000)), avoid=[A]) if chance(.5) else A
    sp = base(A, B, R(.2, .45) if B is not A else 0, s_loop=0, target=.18)
    sp.update(filt(m, env=(.1, .25), d=(.3, .8), s=(.2, .5)), a_a='0.003s', a_d=T(R(1.2, 3)), a_s=0, a_r=T(R(.5, 1.3)), m_drift=R(.15, .3))
    tags = {m, rng.choice(['Plugg', 'Trap']), rng.choice(['Icy', 'Sparkly', 'Eerie', 'Airy'])}
    fx2(sp, tags, m, col=[P_CHORUS], time=[P_SHIFT, P_GRAIN, P_DRIFT], verb=.9, lush=True, space=R(.3, .6), colp=.3, timep=.7)
    emit('Bell', tags, sp, A, B if B is not A else None)

# ------------------------------------------------------------------------------------------------ STRINGS
def string_pad():
    m = mood((.4, .45, .15)); A = pick(G('Strings', ['Swell', 'Pad', 'Decay', 'Texture'], att=(0, 4.0), dur=(3, 14), nrx=r'Pizz|Spicc|short|die', rmin=.004))
    B = pick(G('Synth', ['Pad', 'Swell'], att=(0, 1.2), rx=r'JUNO|GLEEMAN|SYNERGY|OBERHEIM|SYNTHEX'), avoid=[A])
    morph = R(.3, .6); sp = base(A, B, morph, target=.18)
    sp.update(filt(m, res=(.03, .15), env=(.05, .2), d=(.8, 2.0), s=(.5, .9)), a_a=T(R(.06, .4)), a_d='4s', a_s=1, a_r=T(R(.9, 2.2)), m_drift=R(.3, .55), s_start=skip(A, .3, .6))
    vibrato(sp, auto=(.1, .3))
    tags = {m, TAGM(), rng.choice(['Cinematic', 'Smooth', 'Sad', 'Wide', 'Soulful'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER, P_TAPE], time=[P_GRAIN, P_DRIFT], verb=1, lush=True, space=R(.35, .65), timep=.4, vintage=chance(.4))
    emit('Strings', tags, sp, A, B)

def string_pluck():
    m = mood((.3, .45, .25)); A = pick(G('Strings', ['Pluck', 'Hit'], dur=(.8, 6), rx=r'Pizz|Spicc|Harp|hold on|short', nrx=r'pizzo$', rmin=.004))
    B = pick(G(['Keys', 'Synth'], ['Pad', 'Swell', 'Decay'], att=(.05, 1.0), rx=r'RHODES|WURLI|JUNO|YAMAHA'), avoid=[A]) if chance(.6) else A
    sp = base(A, B, R(.2, .45) if B is not A else 0, s_loop=1 if B is not A else 0, target=.19)
    sp.update(filt(m, env=(.1, .3), d=(.3, .7), s=(.2, .5)), a_a='0.003s', a_d=T(R(.8, 2.4)), a_s=R(0, .3), a_r=T(R(.3, .8)), m_drift=R(.15, .3), s_start=0)
    tags = {m, TAGM(), rng.choice(['Plugg', 'Pizzicato', 'Bouncy', 'Soulful'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_COMP, P_TREM], time=[P_DRIFT, P_REVERSE], verb=.8, space=R(.15, .35), colp=.45, timep=.5)
    emit('Strings', tags, sp, A, B if B is not A else None)

def string_lead():
    m = mood((.3, .45, .25)); A = pick(G('Strings', ['Swell', 'Decay', 'Pad'], att=(0, 2.5), dur=(2.5, 14), loop=True, nrx=r'Pizz|Spicc', rmin=.004))
    sp = base(A, A, 0, s_loop=1, target=.18)
    sp.update(filt(m, res=(.05, .2), env=(.1, .3), d=(.4, .9), s=(.5, .9)), a_a=T(R(.02, .12)), a_d='4s', a_s=1, a_r=T(R(.3, .8)), m_glide=R(.1, .3), m_drift=R(.2, .4), s_start=skip(A, .2, .5))
    vibrato(sp)
    tags = {m, TAGM(), 'Glide', rng.choice(['Sad', 'Cry', 'Smooth'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER], time=[P_DRIFT], verb=.9, lush=True, space=R(.2, .45), timep=.4)
    emit('Strings', tags, sp, A)

# ------------------------------------------------------------------------------------------------ WORLD
def world_pluck():
    m = mood((.25, .4, .35)); A = pick(G('Ethnic', ['Pluck', 'Hit', 'Decay'], dur=(1, 12), rx=r'Koto|Oud|Kayageum|Kara|Tenuto|Lakka|South|Uela|Kabba', rmin=.005))
    B = pick(G(['Synth', 'Keys'], ['Pad', 'Swell', 'Decay'], att=(.1, 1.2), rx=r'JUNO|GLEEMAN|SYNERGY|RHODES|WURLI'), avoid=[A]) if chance(.6) else A
    sp = base(A, B, R(.15, .4) if B is not A else 0, s_loop=0, target=.19)
    sp.update(filt(m, env=(.1, .3), d=(.3, .8), s=(.2, .5)), a_a='0.003s', a_d=T(R(1.0, 3.0)), a_s=R(0, .25), a_r=T(R(.4, 1.0)), m_drift=R(.15, .35), s_start=0)
    tags = {m, TAGM(), rng.choice(['Eastern', 'Melodic', 'Dreamy', 'Cinematic', 'Plugg'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_COMP, P_TREM], time=[P_DRIFT, P_GRAIN, P_REVERSE], verb=.9, space=R(.2, .45), colp=.35, timep=.55)
    emit('World', tags, sp, A, B if B is not A else None)

def world_lead():
    m = mood((.3, .5, .2)); A = pick(G(['Ethnic', 'Woodwinds'], ['Decay', 'Pad', 'Swell'], att=(0, 2.0), dur=(3, 14), rx=r'Duduk|Bassoon_Sus|Boomer|Rusa|Oboe|Clarinet', rmin=.01))
    sp = base(A, A, 0, s_loop=1, target=.19)
    sp.update(filt(m, res=(.05, .2), env=(.1, .3), d=(.4, .9), s=(.5, .9)), a_a=T(R(.01, .1)), a_d='4s', a_s=1, a_r=T(R(.3, .7)), m_glide=R(.08, .28), m_drift=R(.2, .4), s_start=skip(A, .2, .5))
    vibrato(sp)
    tags = {m, TAGM(), 'Glide', rng.choice(['Eastern', 'Cry', 'Haunted', 'Smooth'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER], time=[P_DRIFT, P_GRAIN], verb=.9, lush=True, space=R(.25, .5), timep=.4)
    emit('World', tags, sp, A)

# ------------------------------------------------------------------------------------------------ BASS
def bass_guitar():
    m = mood((.6, .35, .05)); A = pick(G('Bass', ['Hit', 'Pluck'], rx=r'BGuitar|bass string', rmin=.01, stable=False))
    sp = base(A, A, 0, s_loop=0, target=.22)
    synth_layer(sp, 'saw', 0, 0)
    if chance(.55):   # a little sine/tri sub underneath for weight
        sp.update(mx_o2=R(.15, .3), o2_saw=0, o2_tri=1, o2_pulse=0, o2_freq='-12st', o2_kbd=1)
    sp.update(f_cut=f'{int(math.exp(rng.uniform(math.log(500), math.log(1400))))}Hz', f_res=R(.05, .18), f_env=R(.1, .3), f_a=.002, f_d=R(.2, .5), f_s=R(.3, .6), f_kbd=R(.4, .8),
              a_a='0.003s', a_d=T(R(.8, 1.8)), a_s=R(.1, .4), a_r=T(R(.12, .3)), m_glide=R(0, .15), m_drift=R(.1, .25), m_drive=R(0, .18), s_start=0)
    tags = {m, rng.choice(['RnB', 'Trap']), rng.choice(['Picked', 'Round', 'Warm', 'Live'])}
    sp['fx_space'] = R(.02, .1); sp['p_tone'] = R(.45, .65)
    fx2(sp, tags, m, col=[P_COMP, P_CHORUS, P_TAPE], time=[], verb=0, space=R(.02, .1), colp=.6, timep=0, vintage=False)
    emit('Bass', tags, sp, A)

def bass_contra():
    m = mood((.6, .35, .05)); A = pick(G('Strings', ['Pluck', 'Hit', 'Swell'], rx=r'Contrabass|bass', nrx=r'Spicc|Tremolo', rmin=.003))
    sp = base(A, A, 0, s_loop=0 if A['cat'] != 'Swell' else 1, target=.2)
    sp.update(mx_o2=R(.2, .35), o2_saw=0, o2_tri=1, o2_pulse=0, o2_freq='-12st', o2_kbd=1,
              f_cut=f'{int(math.exp(rng.uniform(math.log(450), math.log(1300))))}Hz', f_res=R(.05, .2), f_env=R(.1, .3), f_a=.002, f_d=R(.2, .5), f_s=R(.3, .6), f_kbd=R(.4, .8),
              a_a='0.004s', a_d=T(R(.8, 2.0)), a_s=R(.2, .6), a_r=T(R(.15, .35)), m_drift=R(.1, .25), s_start=skip(A, .3, .6))
    tags = {m, rng.choice(['RnB', 'Trap']), rng.choice(['Upright', 'Warm', 'Round'])}
    fx2(sp, tags, m, col=[P_COMP, P_CHORUS], time=[], verb=.3, space=R(.02, .1), colp=.5, timep=0)
    emit('Bass', tags, sp, A)

def bass_sub():
    m = mood((.7, .3, 0)); sp = dict(mx_o1=R(.55, .75), mx_o2=R(.4, .65), mx_noise=0, o1_saw=0, o1_pulse=0, o1_freq='-12st', o2_saw=0, o2_tri=1, o2_pulse=0, o2_freq='-12st', o2_kbd=1, s_a='@' + stem(M[0]) if False else None)
    sp.pop('s_a')
    sp.update(s_lvl=0, s_tune=.5, f_cut=f'{int(math.exp(rng.uniform(math.log(180), math.log(450))))}Hz', f_res=R(.03, .12), f_env=R(.15, .35), f_a=.002, f_d=R(.12, .3), f_s=R(.3, .7), f_kbd=R(.5, .9),
              a_a='0.004s', a_d='4s', a_s=1, a_r=T(R(.1, .25)), m_glide=R(.1, .35), m_drive=R(.1, .28), m_drift=R(.05, .2))
    tags = {m, 'Trap', rng.choice(['808', 'Sub', 'Slide', 'Heavy'])}
    sp['fx_space'] = R(.02, .08); sp['p_tone'] = R(.4, .6)
    fx2(sp, tags, m, col=[P_COMP], time=[], verb=0, space=R(.02, .08), colp=.4, timep=0)
    emit('Bass', tags, sp, ALLSOUND(sp))

# ------------------------------------------------------------------------------------------------ KEYS / PADS (layered: transient + sustain, organic + synthetic)
def keys_guitar():
    m = mood((.35, .45, .2)); A = pick(G('Guitar', ['Pluck', 'Hit'], att=(0, .1), dec=(.6, 3.5), cen=(300, 3000), nrx=r'RC20|Dyno|burst|Lunch', rmin=.004))
    B = pick(G('Keys', ['Pad', 'Decay', 'Swell'], att=(0, 1.0), cen=(0, 3500)), avoid=[A])
    morph = R(.25, .5); sp = base(A, B, morph, s_loop=1, target=.19)
    sp.update(filt(m, env=(.1, .3), d=(.4, 1.0), s=(.3, .6)), a_a='0.004s', a_d='4s', a_s=R(.4, .8), a_r=T(R(.4, .9)), m_drift=R(.2, .4), s_start=0)
    tags = {m, TAGM(), rng.choice(['Soulful', 'Smooth', 'Sad', 'Late Night'.replace(' ', ''), 'Clean'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_TREM, P_PHASER, P_TAPE], time=[P_DRIFT], verb=.8, space=R(.15, .35), timep=.4, colp=.6)
    emit('Keys', tags, sp, A, B)

def keys_wind():
    m = mood((.35, .45, .2)); A = pick(G('Keys', ['Decay', 'Pluck', 'Pad'], att=(0, .2), cen=(0, 4000)))
    B = pick(G(['Flute', 'Strings', 'Brass', 'Woodwinds'], ['Pad', 'Swell', 'Decay'], att=(.2, 1.6), dur=(3, 14), loop=True, rmin=.01), avoid=[A])
    morph = R(.25, .5); sp = base(A, B, morph, s_loop=1, target=.19)
    sp.update(filt(m, env=(.1, .3), d=(.4, 1.0), s=(.4, .8)), a_a='0.004s', a_d='4s', a_s=R(.5, 1), a_r=T(R(.5, 1.2)), m_drift=R(.2, .4), s_start=0)
    tags = {m, TAGM(), rng.choice(['Soulful', 'Smooth', 'Dreamy', 'Warm', 'Layered'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_TREM, P_PHASER], time=[P_DRIFT, P_GRAIN], verb=.9, space=R(.2, .4), timep=.4)
    emit('Keys', tags, sp, A, B)

def pad_mix():
    m = mood((.45, .4, .15)); fam = rng.choice(['JUNO', 'GLEEMAN', 'OBERHEIM', 'SYNERGY', 'SYNTHEX'])
    A = pick(G('Synth', ['Pad', 'Swell'], att=(0, 2.0), rx=fam))
    B = pick(G(['Strings', 'Flute', 'Brass', 'Woodwinds', 'Guitar'], ['Pad', 'Swell', 'Decay', 'Drone'], att=(.1, 2.5), dur=(3, 14), loop=True, rmin=.01), avoid=[A])
    morph = R(.3, .6); sp = base(A, B, morph, target=.18)
    sp.update(filt(m, res=(.03, .15), env=(.05, .2), d=(.8, 2.0), s=(.5, .9)), a_a=T(R(.05, .4)), a_d='4s', a_s=1, a_r=T(R(.9, 2.4)), m_drift=R(.3, .55), w_auto=R(.2, .6), w_amt=R(.12, .3), w_filt=1, l_rate=R(.08, .25), s_start=skip(B, .2, .5))
    tags = {m, TAGM(), rng.choice(['Wide', 'Smooth', 'Evolving', 'Dreamy', 'Sad'])}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER, P_TAPE], time=[P_GRAIN, P_DRIFT, P_SHIFT], verb=1, lush=True, space=R(.35, .7), timep=.5, vintage=chance(.3))
    emit('Pad', tags, sp, A, B)

def lead_mini():
    m = mood((.25, .5, .25)); sp = dict(mx_o1=R(.6, .8), mx_o2=R(.3, .5), mx_noise=0, o1_saw=0, o1_pulse=1, o1_pw=R(.35, .5), o2_saw=0, o2_tri=0, o2_pulse=1, o2_pw=R(.4, .6), o2_freq='0st', o2_fine=f'{rng.choice([-6, -4, 4, 6])}c', o2_kbd=1)
    B = pick(G(['Flute', 'Brass', 'Strings'], ['Pad', 'Swell', 'Decay'], att=(0, 1.5), dur=(3, 14), loop=True, rmin=.01)) if chance(.4) else None
    if B is not None: sp.update(base(B, B, 0, s_loop=1, target=.1))
    else: sp.update(s_lvl=0, s_tune=.5)
    sp.update(filt(m, res=(.1, .3), env=(.15, .4), d=(.3, .8), s=(.4, .8), kbd=(.5, .9)), a_a=T(R(.004, .02)), a_d='4s', a_s=1, a_r=T(R(.25, .6)), m_glide=R(.2, .45), m_drift=R(.2, .4))
    vibrato(sp)
    tags = {m, TAGM(), 'Glide', 'Portamento', rng.choice(['Square', 'Mono', 'Floating'])}
    fx2(sp, tags, m, col=[P_CHORUS], time=[P_DRIFT], verb=.9, space=R(.2, .4), colp=.4, timep=.5)
    emit('Lead', tags, sp, B if B is not None else ALLSOUND(sp), None)

def atmos_new():
    m = mood((.6, .3, .1)); A = pick(G(['Flute', 'Strings', 'Brass', 'Woodwinds', 'Guitar', 'Ethnic'], ['Swell', 'Drone', 'Texture', 'Pad'], att=(.5, 12), dur=(4, 20), nrx=r'Pizz|Spicc', rmin=.004, stable=False))
    B = pick(G(['Synth', 'Flute', 'Strings'], ['Pad', 'Swell', 'Texture', 'Drone'], att=(.3, 4), dur=(4, 20), rmin=.01, stable=False), avoid=[A])
    morph = R(.3, .7); sp = base(A, B, morph, s_loop=1, target=.17)
    if chance(.3): sp['s_rev'] = 1; sp['s_loop'] = 0
    sp.update(filt(m, res=(.05, .25), env=(.1, .35), d=(1, 3), s=(.5, 1)), a_a=T(R(.3, 1.0)), a_d='4s', a_s=1, a_r=T(R(1.5, 3.2)), m_drift=R(.4, .7), w_auto=R(.4, .8), w_amt=R(.2, .4), w_filt=1, l_rate=R(.05, .2), s_start=skip(A, .2, .5), s_kbd=rng.choice([1, 1, 0]))
    tags = {m, 'Trap', rng.choice(['Eerie', 'Cinematic', 'Haunted', 'Cold', 'Ambient']), 'Evolving'}
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER], time=[P_GRAIN, P_SHIFT, P_REVERSE], verb=1, lush=True, space=R(.5, .8), timep=.8)
    emit('Atmos', tags, sp, A, B)

def ALLSOUND(sp):   # oscillator-only preset: no sample
    return NOSAMPLE

# ------------------------------------------------------------------------------------------------ DON TOLIVER set (psychedelic / saturated R&B-trap, 20 recipes, a few variants each)
DT = 'Don_Toliver'
def dt_reese():
    m = 'Dark'; sp = dict(mx_o1=.8, mx_o2=.8, mx_noise=0, o1_saw=1, o1_pulse=0, o2_saw=1, o2_tri=0, o2_pulse=0, o2_freq='0st', o2_fine=f'{rng.choice([7, 9, 12])}c', o2_kbd=1, s_lvl=0, s_tune=.5)
    sp.update(f_cut=f'{rng.randint(180, 260)}Hz', f_res=R(.1, .22), f_env=R(.1, .25), f_a=.002, f_d=R(.3, .7), f_s=R(.5, .8), f_kbd=R(.5, .8), a_a='0.004s', a_d='4s', a_s=1, a_r=T(R(.12, .3)), m_glide=R(.1, .3), m_drive=R(.2, .32), m_drift=R(.15, .3))
    tags = {m, 'Trap', DT, 'Reese', 'Heavy'}; sp['fx_space'] = R(.02, .08); sp['p_tone'] = R(.4, .55)
    fx2(sp, tags, m, col=[P_CHORUS, P_COMP], time=[], verb=0, space=R(.02, .08), colp=.5, timep=0)
    emit('Bass', tags, sp, ALLSOUND(sp))
def dt_blownsub():
    m = 'Dark'; A = pick(G('Bass', ['Hit', 'Pluck'], rmin=.01, stable=False)) if chance(.5) else None
    sp = dict(mx_o1=0, mx_o2=R(.8, .95), mx_noise=0, o2_saw=0, o2_tri=1, o2_pulse=0, o2_freq='-12st', o2_kbd=1)
    if A is not None: sp.update(base(A, A, 0, s_loop=0, target=.1))
    else: sp.update(s_lvl=0, s_tune=.5)
    sp.update(f_cut=f'{rng.randint(150, 320)}Hz', f_res=R(.03, .1), f_env=R(.4, .6), f_a=.002, f_d=R(.04, .1), f_s=R(.5, .8), f_kbd=R(.4, .7), a_a='0.003s', a_d='4s', a_s=1, a_r=T(R(.1, .22)), m_glide=R(.05, .2), m_drive=R(.2, .35), m_drift=R(.05, .15))
    tags = {m, 'Trap', DT, '808', 'Sub', 'Heavy'}; sp['fx_space'] = R(.02, .06); sp['p_tone'] = R(.4, .55)
    fx2(sp, tags, m, col=[P_COMP], time=[], verb=0, space=R(.02, .06), colp=.5, timep=0)
    emit('Bass', tags, sp, A or ALLSOUND(sp))
def dt_pbass():
    m = 'Warm'; A = pick(G('Bass', ['Hit', 'Pluck'], rx=r'BGuitar', rmin=.01, stable=False))
    sp = base(A, A, 0, s_loop=0, target=.22)
    sp.update(f_cut=f'{rng.randint(650, 900)}Hz', f_res=R(.05, .15), f_env=R(.1, .25), f_a=.002, f_d=R(.2, .4), f_s=R(.3, .6), f_kbd=R(.5, .8), a_a='0.003s', a_d=T(R(.9, 1.8)), a_s=R(.15, .4), a_r=T(R(.15, .3)), m_drift=R(.1, .25), m_drive=R(.05, .15))
    tags = {m, TAGM(), DT, 'Picked', 'Psychedelic'}
    fx2(sp, tags, m, col=[P_COMP], time=[], verb=.3, space=R(.04, .12), colp=1, timep=0)
    put2(sp, 2, P_CHORUS); sp['p2_on'] = 1; sp['p2_k3'] = R(.25, .4)
    if chance(.5): put2(sp, 1, P_TAPE, vintage=True)
    emit('Bass', tags, sp, A)
def dt_acid():
    m = 'Warm'; sp = dict(mx_o1=R(.7, .85), mx_o2=0, mx_noise=0, o1_saw=rng.choice([0, 1]), o1_pulse=1, o1_pw=R(.4, .6), s_lvl=0, s_tune=.5)
    sp.update(f_cut=f'{rng.randint(350, 700)}Hz', f_res=R(.4, .55), f_env=R(.4, .6), f_a=.002, f_d=R(.12, .3), f_s=R(.05, .25), f_kbd=R(.4, .7), a_a='0.003s', a_d='4s', a_s=R(.6, 1), a_r=T(R(.1, .22)), m_glide=R(.1, .3), m_drive=R(.1, .22), m_drift=R(.1, .25))
    tags = {m, 'Trap', DT, 'Acid', 'Bass'}; sp['fx_space'] = R(.03, .1); sp['p_tone'] = R(.5, .65)
    fx2(sp, tags, m, col=[P_FILTER], time=[], verb=.2, space=R(.03, .1), colp=1, timep=0)
    if 'p1_c1' in sp: sp['p1_c1'] = 0; sp['p1_k1'] = .62; sp['p1_k3'] = .5      # low-pass, opened: the osc filter does the acid squelch
    emit('Bass', tags, sp, ALLSOUND(sp))
def dt_mello():
    m = 'Dark'; A = pick(G('Strings', ['Swell', 'Pad', 'Decay', 'Texture'], att=(0, 4.0), dur=(3, 14), nrx=r'Pizz|Spicc', rmin=.004))
    B = pick(G('Flute', ['Pad', 'Swell'], att=(.1, 2.5), dur=(3, 14), loop=True, rmin=.01), avoid=[A]) if chance(.5) else A
    sp = base(A, B, R(.25, .5) if B is not A else 0, target=.18)
    sp.update(f_cut=f'{rng.randint(3800, 5200)}Hz', f_res=R(.03, .12), f_env=R(.05, .15), f_a=.002, f_d=R(.8, 1.6), f_s=R(.6, .9), f_kbd=R(.3, .5), a_a=T(R(.3, .5)), a_d='4s', a_s=1, a_r=T(R(.9, 1.8)), m_drift=R(.4, .6), s_start=skip(A, .3, .6))
    tags = {m, TAGM(), DT, 'Mellotron', 'Vintage', 'Psychedelic'}
    fx2(sp, tags, m, col=[], time=[], verb=.9, lush=True, space=R(.3, .55), timep=0, colp=0)
    put2(sp, 1, P_TAPE, vintage=True); sp['p1_k1'] = R(.45, .6); sp['p1_k2'] = R(.3, .45)   # wow + flutter
    emit('Strings', tags, sp, A, B if B is not A else None)
def dt_juno():
    m = 'Warm'; A = pick(G('Synth', ['Pad', 'Swell'], att=(0, 1.5), rx='JUNO')); B = pick(G('Synth', ['Pad', 'Swell'], att=(0, 1.5), rx='JUNO'), avoid=[A])
    sp = base(A, B, R(.4, .6), target=.18)
    sp.update(filt(m, res=(.03, .12), env=(.05, .2), d=(.8, 2.0), s=(.5, .9)), a_a=T(R(.08, .3)), a_d='4s', a_s=1, a_r=T(R(.9, 2.0)), m_drift=R(.35, .6), w_auto=R(.3, .6), w_amt=R(.15, .3), w_filt=1, l_rate=R(.05, .15), s_start=skip(A, .3, .6))
    tags = {m, TAGM(), DT, 'Wide', 'Juno', 'Dreamy'}
    fx2(sp, tags, m, col=[], time=[], verb=.9, lush=True, space=R(.35, .6), timep=0, colp=0)
    put2(sp, 1, P_CHORUS); sp['p1_k3'] = R(.4, .55)
    emit('Pad', tags, sp, A, B)
def dt_choir():
    m = 'Dark'; A = pick(G(['Synth', 'Strings', 'Flute'], ['Pad', 'Swell'], att=(.3, 3), dur=(3, 14), rx=r'SYNERGY|Violin|Cello_Vib|Flute_Sus|Flute_Nose|Clarinet|Oboe', rmin=.004, stable=False))
    B = pick(G(['Synth'], ['Pad', 'Swell'], att=(.2, 2.5), rx=r'SYNERGY|GLEEMAN'), avoid=[A])
    sp = base(A, B, R(.35, .6), target=.17)
    sp.update(filt(m, res=(.03, .12), env=(.05, .15), d=(1, 2), s=(.6, 1)), a_a=T(R(.3, .7)), a_d='4s', a_s=1, a_r=T(R(2.0, 3.5)), m_drift=R(.35, .6), s_start=skip(A, .2, .5))
    tags = {m, TAGM(), DT, 'Choir', 'Granular', 'Wide'}
    fx2(sp, tags, m, col=[], time=[], verb=1, lush=True, space=R(.5, .75), timep=0, colp=0)
    put2(sp, 2, P_GRAIN); sp['p2_k1'] = R(.4, .6); sp['p2_k2'] = R(.75, .95); sp['p2_k3'] = R(.5, .8); sp['p2_k4'] = R(.3, .45); sp['p3_k2'] = .85; sp['p3_c1'] = 2
    emit('Choir', tags, sp, A, B)
def dt_bitrhodes():
    m = 'Warm'; A = pick(G('Keys', ['Decay', 'Pluck', 'Hit'], rx=r'RHODES', cen=(0, 3500)))
    sp = base(A, A, 0, s_loop=0, target=.19)
    sp.update(filt(m, d=(.3, .8), s=(.3, .6)), a_a='0.003s', a_d=T(R(1.5, 3.0)), a_s=R(0, .2), a_r=T(R(.4, .9)), m_drift=R(.2, .4), m_drive=R(.05, .15))
    tags = {m, 'RnB', DT, 'Lofi', 'Bitcrushed', 'Rhodes'}
    fx2(sp, tags, m, col=[], time=[], verb=.6, space=R(.1, .25), timep=0, colp=0)
    put2(sp, 1, P_CRUSH); sp['p1_k1'] = R(.5, .6); sp['p1_k2'] = R(.52, .62); sp['p1_k4'] = R(.4, .55)
    put2(sp, 2, P_TREM); sp['p2_k1'] = R(.3, .45); sp['p2_k2'] = R(.3, .45)
    emit('Keys', tags, sp, A)
def dt_reverse_pad():
    m = 'Dark'; A = pick(G(['Brass', 'Strings'], ['Pad', 'Swell', 'Decay'], att=(0, 2), dur=(3, 14), rmin=.004, nrx=r'Pizz|Spicc|Hit'))
    sp = base(A, A, 0, s_loop=0, target=.18); sp['s_rev'] = 1
    sp.update(filt(m, res=(.03, .15), env=(.05, .2), d=(1, 2), s=(.6, 1)), a_a=T(R(.01, .06)), a_d='4s', a_s=1, a_r=T(R(.8, 1.8)), m_drift=R(.3, .5), s_start=0)
    tags = {m, TAGM(), DT, 'Reverse', 'Swell'}
    fx2(sp, tags, m, col=[], time=[], verb=.9, lush=True, space=R(.3, .55), timep=0, colp=0)
    put2(sp, 2, P_DRIFT); sp['p2_k1'] = R(.5, .6); sp['p2_k2'] = R(.35, .5); sp['p2_k4'] = R(.18, .3)
    emit('Pad', tags, sp, A)
def dt_squarelead():
    m = 'Warm'; sp = dict(mx_o1=.75, mx_o2=R(.2, .35), mx_noise=0, o1_saw=0, o1_pulse=1, o1_pw=.5, o2_saw=0, o2_tri=0, o2_pulse=1, o2_pw=R(.45, .55), o2_freq='-12st', o2_kbd=1, s_lvl=0, s_tune=.5)
    sp.update(filt(m, res=(.1, .25), env=(.2, .4), d=(.3, .7), s=(.5, .9), kbd=(.6, .9)), a_a='0.01s', a_d='4s', a_s=1, a_r=T(R(.3, .6)), m_glide=R(.28, .4), m_drift=R(.2, .35))
    vibrato(sp)
    tags = {m, TAGM(), DT, 'Glide', 'Portamento', 'Square', 'Floating'}
    fx2(sp, tags, m, col=[], time=[P_DRIFT], verb=1, lush=True, space=R(.25, .4), colp=0, timep=.5)
    if 'p2_k2' in sp: sp['p2_k2'] = min(sp['p2_k2'], .18)     # fewer repeats / less shimmer: a sustained square plus long tails gets loud
    sp['p3_k4'] = min(sp.get('p3_k4', 0), .15); sp['p3_k2'] = min(sp.get('p3_k2', 0), .5)
    emit('Lead', tags, sp, ALLSOUND(sp))
def dt_cs80():
    m = 'Warm'; A = pick(G('Brass', ['Pad', 'Swell', 'Decay'], att=(0, 1.2), dur=(3, 14), loop=True, rmin=.01)); B = pick(G('Synth', ['Pad', 'Swell'], att=(0, 1), rx='OBERHEIM|SYNTHEX'), avoid=[A])
    sp = base(A, B, R(.3, .5), target=.19)
    sp.update(filt(m, res=(.2, .32), env=(.25, .45), d=(.5, 1.2), s=(.4, .7), kbd=(.5, .8)), a_a=T(R(.04, .12)), a_d='4s', a_s=1, a_r=T(R(.3, .6)), m_drift=R(.25, .4), s_start=skip(A, .3, .6))
    vibrato(sp, amt=(.1, .2), auto=(.2, .4))
    tags = {m, TAGM(), DT, 'Brass', 'Vibrato', 'Warm'}
    fx2(sp, tags, m, col=[P_CHORUS], time=[], verb=.8, space=R(.2, .35), timep=0)
    emit('Brass', tags, sp, A, B)
def dt_flangedguitar():
    m = 'Warm'; A = pick(G('Guitar', ['Pluck', 'Hit'], att=(0, .1), dec=(.8, 4), cen=(300, 3000), nrx=r'RC20|Dyno|burst|Lunch', rmin=.004))
    sp = base(A, A, 0, s_loop=0, target=.19)
    sp.update(filt(m, d=(.3, .7), s=(.2, .5)), a_a='0.003s', a_d=T(R(1, 2.2)), a_s=R(0, .2), a_r=T(R(.4, .9)), m_drift=R(.15, .3))
    tags = {m, TAGM(), DT, 'Psychedelic', 'Flanger', 'Guitar'}
    fx2(sp, tags, m, col=[], time=[], verb=1, space=R(.15, .3), timep=0, colp=0)
    put2(sp, 1, P_CHORUS, flange=True); sp['p1_k3'] = R(.4, .55)
    emit('Guitar', tags, sp, A)
def dt_harpsi():
    m = 'Bright'; A = pick(G(['Ethnic', 'Strings', 'Guitar'], ['Pluck', 'Hit', 'Noise'], att=(0, .1), dur=(.8, 8), rx=r'Harp|Kayageum|Koto|Kara|Guitar - Harp|Oud', rmin=.004, stable=False))
    B = pick(G('Keys', ['Pluck', 'Decay'], rx=r'WURLI|YAMAHA', cen=(1500, 8000)), avoid=[A])
    sp = base(A, B, R(.25, .5), s_loop=0, target=.18)
    sp.update(filt(m, res=(.05, .15), env=(.1, .25), d=(.2, .5), s=(.2, .4), kbd=(.6, .9)), a_a='0.002s', a_d=T(R(.9, 1.8)), a_s=0, a_r=T(R(.2, .5)), m_drift=R(.2, .4))
    tags = {m, 'Plugg', DT, 'Pluck', 'Bright'}
    fx2(sp, tags, m, col=[], time=[], verb=.7, space=R(.1, .25), timep=0, colp=0)
    put2(sp, 1, P_COMP); put2(sp, 2, P_CHORUS); sp['p2_c1'] = 1; sp['p2_k3'] = R(.3, .45)
    emit('Pluck', tags, sp, A, B)
def dt_bell_arp():
    m = 'Bright'; A = pick(G('Keys', ['Decay', 'Pluck', 'Hit'], cen=(1500, 9000), rx=r'RHODES|WURLI|YAMAHA', att=(0, .1)))
    sp = base(A, A, 0, s_loop=0, target=.18)
    sp.update(filt(m, d=(.2, .5), s=(.2, .4)), a_a='0.002s', a_d=T(R(1.0, 2.2)), a_s=0, a_r=T(R(.4, .9)), m_drift=R(.2, .35))
    tags = {m, 'Plugg', DT, 'Bell', 'Arp'}
    fx2(sp, tags, m, col=[], time=[], verb=.9, lush=True, space=R(.25, .45), timep=0, colp=0)
    put2(sp, 1, P_FILTER); sp['p1_c1'] = 1; sp['p1_c2'] = 1; sp['p1_k4'] = R(.45, .6); sp['p1_k3'] = R(.15, .3)      # band-pass moved by the LFO
    put2(sp, 2, P_DRIFT); sp['p2_c1'] = 2; sp['p2_k1'] = R(.55, .65); sp['p2_k2'] = R(.3, .4); sp['p2_k4'] = R(.2, .3)
    emit('Bell', tags, sp, A)
def dt_brassstab_pump():
    m = 'Warm'; A = pick(G('Brass', ['Hit', 'Pluck'], dur=(0, 3.2), rx=r'Hit|Staccato|Web|drop|suit|hurt')); B = pick(G('Synth', ['Pad', 'Decay'], att=(0, .5), rx='OBERHEIM'), avoid=[A])
    sp = base(A, B, R(.25, .5), s_loop=1, target=.2)
    sp.update(filt(m, env=(.2, .4), d=(.25, .5), s=(.2, .5)), a_a='0.004s', a_d='4s', a_s=1, a_r=T(R(.15, .3)), m_drift=R(.1, .25), s_start=0)
    tags = {m, 'Trap', DT, 'Stab', 'Pumping'}
    fx2(sp, tags, m, col=[], time=[], verb=.5, space=R(.1, .2), timep=0, colp=0)
    put2(sp, 1, P_TREM); sp['p1_k1'] = R(.5, .6); sp['p1_k2'] = R(.55, .75); sp['p1_c1'] = 2; sp['p1_c2'] = 0
    put2(sp, 2, P_COMP)
    emit('Brass', tags, sp, A, B)
def dt_vinylbed():
    m = 'Dark'; A = pick(G(['Strings', 'Flute', 'Synth', 'Guitar'], ['Pad', 'Texture', 'Swell'], att=(0, 3), dur=(4, 20), rmin=.004, stable=False, nrx=r'Pizz|Spicc'))
    sp = base(A, A, 0, s_loop=1, target=.12)
    sp.update(filt(m, d=(1, 2), s=(.6, 1)), a_a=T(R(.1, .4)), a_d='4s', a_s=1, a_r=T(R(1.2, 2.4)), m_drift=R(.3, .5), s_start=skip(A, .2, .5), m_drive=R(0, .08))
    tags = {m, 'RnB', DT, 'Vintage', 'Lofi', 'Dusty'}
    fx2(sp, tags, m, col=[], time=[], verb=.6, space=R(.15, .3), timep=0, colp=0)
    put2(sp, 1, P_VINYL, vintage=True); sp['p1_k1'] = R(.22, .32); sp['p1_k2'] = R(.08, .14)
    emit('Atmos', tags, sp, A)
def dt_glassbow():
    m = 'Dark'; A = pick(G(['Flute', 'Strings', 'Woodwinds', 'Ethnic'], ['Swell', 'Drone', 'Pad', 'Texture'], att=(.5, 8), dur=(4, 20), rmin=.004, stable=False, nrx=r'Pizz|Spicc|Doza'))
    sp = base(A, A, 0, s_loop=1, target=.16)
    sp.update(filt(m, res=(.1, .3), env=(.1, .3), d=(1, 2.5), s=(.6, 1)), a_a=T(R(.5, 1.5)), a_d='4s', a_s=1, a_r=T(R(3.0, 4.2)), m_drift=R(.4, .65), s_start=skip(A, .2, .5))
    tags = {m, 'Trap', DT, 'Eerie', 'Shimmer', 'Intro'}
    fx2(sp, tags, m, col=[], time=[], verb=1, lush=True, space=R(.5, .75), timep=0, colp=0)
    put2(sp, 3, P_VERB, lush=True); sp['p3_k4'] = R(.45, .6); sp['p3_k2'] = R(.65, .75); sp['p3_c1'] = 3
    emit('Atmos', tags, sp, A)
def dt_tapestop():
    m = 'Dark'; A = pick(G(['Synth', 'Strings', 'Brass'], ['Pad', 'Swell'], att=(0, 2), dur=(3, 14), rmin=.004, stable=False, nrx=r'Pizz|Spicc|Hit'))
    sp = base(A, A, 0, s_loop=1, target=.17)
    sp.update(filt(m, d=(1, 2), s=(.6, 1)), a_a=T(R(.1, .5)), a_d='4s', a_s=1, a_r=T(R(.5, 1.2)), m_drift=R(.2, .35), s_start=skip(A, .2, .5))
    tags = {m, 'Trap', DT, 'Riser', 'Transition', 'Tape Stop'.replace(' ', '')}
    fx2(sp, tags, m, col=[], time=[], verb=.5, space=R(.15, .3), timep=0, colp=0)
    put2(sp, 2, P_SHIFT); sp['p2_c1'] = 0; sp['p2_c2'] = 2; sp['p2_t'] = 1; sp['p2_k1'] = R(.1, .3); sp['p2_k4'] = R(.6, .8); sp['p2_k5'] = R(.7, .9); sp['p2_k6'] = R(.7, .9)   # ramp down
    emit('FX', tags, sp, A)

PLAN2 = [(brass_stab, 11), (brass_swell, 8), (brass_section, 10), (brass_lofi, 5),
         (guitar_pluck, 18), (guitar_clean, 8), (guitar_ambient, 8), (guitar_lead, 6),
         (flute_lead, 10), (flute_pad, 8), (flute_pluck, 6), (whistle_bell, 5),
         (string_pad, 12), (string_pluck, 8), (string_lead, 6),
         (world_pluck, 12), (world_lead, 6),
         (bass_guitar, 10), (bass_contra, 3), (bass_sub, 8),
         (keys_guitar, 14), (keys_wind, 12), (pad_mix, 28), (lead_mini, 8), (atmos_new, 12)]
for fn, n in PLAN2:
    for _ in range(n): fn()
DTPLAN = [(dt_reese, 3), (dt_blownsub, 3), (dt_pbass, 3), (dt_acid, 2), (dt_mello, 3), (dt_juno, 3), (dt_choir, 2), (dt_bitrhodes, 3), (dt_reverse_pad, 2), (dt_squarelead, 3),
          (dt_cs80, 3), (dt_flangedguitar, 3), (dt_harpsi, 3), (dt_bell_arp, 3), (dt_brassstab_pump, 3), (dt_vinylbed, 2), (dt_glassbow, 2), (dt_tapestop, 2)]
for fn, n in DTPLAN:
    for _ in range(n): fn()


# ---------------------------------------------------------------- v10: presets for LOOPER / STRETCH / SCAN, input routing and DIP banks
# (own rng stream appended after everything else, so every earlier preset keeps its name and its sound)
rng = random.Random(20261209)
P_LOOPER, P_STRETCH, P_SCAN = 14, 15, 16
def put3(sp, n, t, k, c1=0, c2=0, inp=0, dips=()):
    sp[f'p{n}_type'] = t; sp[f'p{n}_on'] = 1
    for j, v in enumerate(k): sp[f'p{n}_k{j+1}'] = round(v, 2)
    sp[f'p{n}_c1'] = c1; sp[f'p{n}_c2'] = c2; sp[f'p{n}_t'] = 0
    if inp: sp[f'p{n}_in'] = inp
    for d in dips: sp[f'p{n}_d{d}'] = 1
def stretch_k(rate=None, size=None, spread=None, smear=None, fb=None, mix=None):
    return [rate if rate is not None else R(.47, .53), size if size is not None else R(.4, .7), spread if spread is not None else R(.4, .8),
            smear if smear is not None else R(.4, .8), fb if fb is not None else R(.15, .35), mix if mix is not None else R(.35, .55)]
def scan_k(): return [R(.3, .5), R(.35, .7), R(.5, .9), R(.35, .55), R(.3, .6), R(.3, .45)]

def v10_pad(kind):
    m = mood((.5, .38, .12)); fam = rng.choice(['JUNO', 'GLEEMAN', 'OBERHEIM', 'SYNERGY', 'SYNTHEX'])
    A = pick(G('Synth', ['Pad', 'Swell'], att=(0, 2.0), rx=fam))
    B = pick(G(['Strings', 'Flute', 'Brass', 'Woodwinds', 'Guitar', 'Keys'], ['Pad', 'Swell', 'Decay', 'Drone'], att=(.1, 2.5), dur=(3, 14), loop=True, rmin=.01), avoid=[A])
    morph = R(.3, .6); sp = base(A, B, morph, target=.18)
    sp.update(filt(m, res=(.03, .15), env=(.05, .2), d=(.8, 2.0), s=(.5, .9)), a_a=T(R(.05, .4)), a_d='4s', a_s=1, a_r=T(R(.9, 2.4)), m_drift=R(.3, .55), w_auto=R(.2, .6), w_amt=R(.12, .3), w_filt=1, l_rate=R(.08, .25), s_start=skip(B, .2, .5))
    tags = {m, TAGM(), 'Dreamy'}
    if kind == 'stretch': put3(sp, 2, P_STRETCH, stretch_k(), c1=rng.choice([0, 0, 2]), c2=0); tags.add('Evolving')
    elif kind == 'split':
        put3(sp, 2, P_STRETCH, stretch_k(mix=R(.5, .7)), c1=0, c2=0, inp=1); tags.update(['Layered', 'Evolving']); sp['s_morph'] = R(.4, .6)
    elif kind == 'wobble':
        put2(sp, 2, P_TAPE, vintage=True); sp['p2_k1'] = R(.4, .6); sp['p2_k2'] = R(.3, .5)
        for d in (1, 2): sp[f'p2_d{d}'] = 1
        sp.update(p_rate=R(.1, .22), p_depth=0, p_dest=0); tags.add('Vintage')
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER], time=[], verb=1, lush=True, space=R(.3, .6), colp=.45, timep=0)
    emit('Pad', tags, sp, A, B)

def v10_atmos():
    m = mood((.6, .3, .1)); A = pick(G(['Flute', 'Strings', 'Brass', 'Woodwinds', 'Guitar', 'Ethnic'], ['Swell', 'Drone', 'Texture', 'Pad'], att=(.5, 12), dur=(4, 20), nrx=r'Pizz|Spicc', rmin=.004, stable=False))
    sp = base(A, A, 0, s_loop=1, target=.17)
    sp.update(filt(m, res=(.03, .15), env=(.05, .2), d=(.8, 2.0), s=(.5, .9)), a_a=T(R(.3, 1.2)), a_d='4s', a_s=1, a_r=T(R(1.2, 3.0)), m_drift=R(.3, .55), s_start=0)
    tags = {m, TAGM(), 'Evolving', rng.choice(['Shimmer', 'Floating', 'Cinematic'])}
    rate = rng.choice([.75, .25, .6458, .3542])     # +12, -12, +7, -7 semitones
    put3(sp, 2, P_STRETCH, stretch_k(rate=rate, size=R(.55, .85), smear=R(.6, .9), fb=R(.3, .5), mix=R(.5, .7)), c1=rng.choice([0, 1, 2]), c2=0)
    fx2(sp, tags, m, col=[P_TAPE, P_CHORUS], time=[], verb=1, lush=True, space=R(.4, .7), colp=.4, timep=0)
    emit('Atmos', tags, sp, A, None)

def v10_pluck(kind):
    m = mood((.3, .45, .25)); A = pick(G('Guitar', ['Pluck', 'Hit', 'Decay'], att=(0, .3), dec=(.8, 4.5), cen=(300, 3500), nrx=r'RC20|Dyno|Lunch|burst', rmin=.004))
    B = pick(G(['Synth', 'Keys'], ['Pad', 'Swell', 'Decay'], att=(.1, 1.2), rx=r'JUNO|GLEEMAN|WURLI|RHODES|SYNERGY|YAMAHA'), avoid=[A])
    morph = R(.2, .45); sp = base(A, B, morph, s_loop=0, target=.19)
    sp.update(filt(m, env=(.1, .3), d=(.3, .8), s=(.2, .5)), a_a='0.003s', a_d=T(R(.9, 2.8)), a_s=R(0, .25), a_r=T(R(.3, .8)), m_drift=R(.15, .35), s_start=0)
    tags = {m, TAGM(), rng.choice(['Plugg', 'Melodic', 'Dreamy'])}
    if kind == 'scan': put3(sp, 2, P_SCAN, scan_k(), c1=rng.choice([0, 1, 2]), c2=rng.choice([0, 0, 2]))
    elif kind == 'cross': put3(sp, 2, P_SCAN, scan_k(), c1=rng.choice([0, 1]), c2=0, inp=3); tags.add('Layered'); sp['s_morph'] = R(.4, .6)
    else: put3(sp, 2, P_SCAN, scan_k(), c1=rng.choice([0, 1, 2]), c2=0, inp=2); tags.add('Layered'); sp['s_morph'] = R(.35, .55)
    fx2(sp, tags, m, col=[P_CHORUS, P_PHASER, P_COMP], time=[], verb=.8, space=R(.15, .35), colp=.5, timep=0)
    emit('Pluck', tags, sp, A, B)

def v10_keys(kind):
    m = mood((.35, .45, .2)); A = pick(G('Keys', ['Decay', 'Pluck', 'Pad', 'Hit'], att=(0, .2), cen=(0, 4000)))
    B = pick(G(['Flute', 'Strings', 'Brass', 'Woodwinds', 'Guitar'], ['Pad', 'Swell', 'Decay'], att=(.1, 1.6), dur=(3, 14), loop=True, rmin=.01), avoid=[A])
    morph = R(.3, .5); sp = base(A, B, morph, s_loop=1, target=.19)
    sp.update(filt(m, env=(.1, .3), d=(.4, 1.0), s=(.4, .8)), a_a='0.004s', a_d='4s', a_s=R(.5, 1), a_r=T(R(.5, 1.2)), m_drift=R(.2, .4), s_start=0)
    tags = {m, TAGM(), rng.choice(['Soulful', 'Smooth', 'Warm', 'Layered'])}
    if kind == 'split': put3(sp, 2, P_STRETCH, stretch_k(mix=R(.4, .6)), c1=0, c2=0, inp=2); tags.add('Evolving')      # the wind layer drifts, the keys stay dry
    elif kind == 'scan': put3(sp, 2, P_SCAN, scan_k(), c1=rng.choice([0, 1]), c2=0, inp=1); tags.add('Melodic')
    elif kind == 'wah':
        put2(sp, 1, P_FILTER); sp['p1_k1'] = R(.25, .4); sp['p1_k2'] = R(.35, .55); sp['p1_c1'] = 0; sp['p1_c2'] = 0
        sp['p1_d1'] = 1; sp['p1_d8'] = 1; tags.add('Funky')                                                            # envelope follower opens the filter
    elif kind == 'loop':
        put3(sp, 2, P_LOOPER, [R(.3, .5), R(.6, .8), R(.4, .6), R(.15, .3), R(.2, .5), R(.5, .7)], c1=1, c2=0); tags.add('Performance')
    fx2(sp, tags, m, col=[P_CHORUS, P_TAPE] if kind != 'wah' else [], time=[], verb=.8, space=R(.15, .35), colp=.5, timep=0)
    emit('Keys', tags, sp, A, B)

PLAN3 = [(lambda: v10_pad('stretch'), 6), (lambda: v10_pad('split'), 4), (lambda: v10_pad('wobble'), 3), (v10_atmos, 5),
         (lambda: v10_pluck('scan'), 6), (lambda: v10_pluck('cross'), 4), (lambda: v10_pluck('b'), 4),
         (lambda: v10_keys('split'), 4), (lambda: v10_keys('scan'), 4), (lambda: v10_keys('wah'), 4), (lambda: v10_keys('loop'), 3)]
for fn, n in PLAN3:
    for _ in range(n): fn()

# oscillator-only presets (no sample layer) are levelled from a DspTest run (HPS_ONLYOSC=1): Tools/osc_levels_v8.json {name: level factor}
_okf = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'osc_levels_v8.json')
_oc = json.load(open(_okf)) if os.path.exists(_okf) else {}
for p in OUT:
    r = _oc.get(p['name'])
    if r and p['name'] not in OLD_NAMES and 's_a=' not in p['spec']:
        k = r      # r = level factor found by Tools/osc_level.py
        for key in ('mx_o1', 'mx_o2'):
            m_ = re.search(rf'(?<![a-z0-9_]){key}=([0-9.]+)', p['spec'])
            if m_ and float(m_.group(1)) > 0:
                p['spec'] = p['spec'].replace(f'{key}={m_.group(1)}', f'{key}={round(min(1.0, float(m_.group(1)) * k), 2)}', 1)

# optional level calibration from DspTest (name -> measured rms); aim for ~ -19 dBFS rms
for p in OUT:
    r = CAL.get(p['name'])
    if r:
        k = max(.55, min(1.8, 0.115 / max(r, 1e-4)))
        import re
        m_ = re.search(r's_lvl=([0-9.]+)', p['spec']); lv = float(m_.group(1))
        nl = round(max(.2, min(1.0, lv * k)), 2)
        p['spec'] = p['spec'].replace(f's_lvl={m_.group(1)}', f's_lvl={nl}', 1)

# =====================================================================================================
# v12 - FX section: every preset is rebuilt as a CLEAN chain. The three fixed pedals (LOOPER / TREM+LFO / GRAIN) stay
# moderate (grain only on ambient presets, trem only when the old preset had it); the effects move to the FX slots:
# a bit of reverb, mostly a bit of chorus, delay now and then, and one "signature" effect that carries the character.
# Names, samples and all non-effect settings are untouched; the choices are seeded per preset name (stable).
# =====================================================================================================
import hashlib
LEGACY_KEY = re.compile(r'^(p[1-3]_.*|fx_space|p_tone|p_depth|p_rate|p_dest)$')
MIXI = {0: 3, 1: 3, 2: 5, 3: 3, 4: 5, 6: 3, 7: 3, 8: 2, 9: 3, 12: 3, 13: 5, 15: 5, 16: 5}
AMB_TAGS = {'Ambient'}
SIG_OK = {2, 3, 4, 5, 6, 7, 9, 11, 12, 15}
def v12_convert(p):
    r = random.Random(int(hashlib.md5(p['name'].encode()).hexdigest()[:8], 16))
    rv = lambda a, b, n=2: round(r.uniform(a, b), n)
    items = [kv.split('=', 1) for kv in p['spec'].split(';') if kv]
    old = {k: v for k, v in items}
    keep = [(k, v) for k, v in items if not LEGACY_KEY.match(k)]
    def f(key, d=0.0):
        try: return float(old.get(key, d))
        except ValueError: return d
    legacy = {}
    for n in (1, 2, 3):
        if old.get(f'p{n}_type') is not None and f(f'p{n}_on') > .5:
            t = int(f(f'p{n}_type'))
            legacy[t] = dict(k=[f(f'p{n}_k{j}') for j in range(1, 7)], c1=int(f(f'p{n}_c1')), c2=int(f(f'p{n}_c2')), t=int(f(f'p{n}_t')))
    tags = p['tags'].split()
    typ = p['type']
    amb = typ in ('Atmos', 'FX') or bool(set(tags) & AMB_TAGS) or ({'Dreamy', 'Evolving'} <= set(tags) and typ in ('Pad', 'Strings', 'Choir'))
    bass = typ == 'Bass'
    out = {}
    def scaled(t, sc):
        d = legacy[t]; k = list(d['k'])
        if t in MIXI: k[MIXI[t]] = round(min(1.0, k[MIXI[t]] * sc), 2)
        return k, d['c1'], d['c2'], d['t']
    def put(slot, t, k, c1=0, c2=0, tg=0):
        pre = f'x{slot}_'
        out[pre + 'type'] = t; out[pre + 'on'] = 1
        for j in range(6): out[f'{pre}k{j+1}'] = round(k[j], 2) if j < len(k) else 0
        out[pre + 'c1'] = c1; out[pre + 'c2'] = c2; out[pre + 't'] = tg
    special = (not amb) and r.random() < .12
    sc = 1.0 if (special or amb) else .65
    sig_pool = [t for t in legacy if t in SIG_OK]
    used = []
    # signature effect(s)
    nsig = (2 if amb else 1) if sig_pool else 0
    if nsig and not special and not amb and r.random() > .55: nsig = 0
    r.shuffle(sig_pool)
    sigs = sig_pool[:nsig]
    slot_for_sig = [1, 4]
    for i, t in enumerate(sigs):
        k, c1, c2, tg = scaled(t, sc)
        if t == 7: k[3] = min(k[3], 1.0); k[0] = min(k[0], .55 if not special else .8)   # drive: keep the gain tame
        if t == 4: k[4] = min(k[4], .12)                                                   # tape hiss
        put(slot_for_sig[i], t, k, c1, c2, tg); used.append(t)
    # chorus
    cprob = .5 if amb else (.85 if 8 in legacy else .65)
    if bass: cprob = .12
    if r.random() < cprob:
        if 8 in legacy: k, c1, c2, tg = scaled(8, .75)
        else: k, c1, c2, tg = [rv(.15, .35), rv(.25, .5), rv(.2, .38), rv(.1, .3)], r.choice([0, 0, 1, 3]), 0, 0
        k[2] = min(k[2], .45); put(2, 8, k, c1, c2, tg); used.append(8)
    # delay (tape delay / scan echo)
    dl = [t for t in (0, 16) if t in legacy]
    dprob = .55 if amb else (.5 if dl else .2)
    if bass: dprob = 0
    if r.random() < dprob:
        if dl:
            t = dl[0]; k, c1, c2, tg = scaled(t, .8 if amb else .6)
        else:
            t = 0; k, c1, c2, tg = [rv(.35, .6), rv(.35, .5) if amb else rv(.2, .38), rv(.2, .4), rv(.24, .36) if amb else rv(.14, .26)], r.choice([0, 2]), 1, 0
        put(3, t, k, c1, c2, tg); used.append(t)
    # reverb
    fs = f('fx_space', .3); fsn = min(1.0, fs / .8)
    vl = legacy.get(13)
    if bass: vprob = .35
    else: vprob = .96
    if r.random() < vprob:
        if amb:
            mix = round(.26 + .2 * fsn, 2); sz = rv(.55, .8); dc = rv(.6, .8); cc = r.choice([2, 3, 3])
            sh = round(min(.3, vl['k'][3] if vl else rv(0, .2)), 2)
        else:
            mix = round(.08 + .14 * fsn, 2); sz = rv(.35, .6); dc = rv(.35, .55); cc = r.choice([1, 2, 2, 0])
            sh = round(min(.12, (vl['k'][3] * .5) if vl else 0), 2)
        if bass: mix = .06; sz = .3; dc = .3; cc = 0; sh = 0
        put(5, 13, [sz, dc, rv(.4, .65), sh, rv(.1, .2), mix], cc, 0, 0); used.append(13)
    # fixed pedals: grain only for ambient (or occasionally, light), trem only when the old preset had it / a motion LFO
    gl = legacy.get(1)
    if gl and (amb or r.random() < .25):
        k, c1, c2, tg = scaled(1, 1.0)
        k[3] = min(k[3], .55 if amb else .3)
        out.update({'p3_on': 1, **{f'p3_k{j+1}': round(k[j], 2) for j in range(4)}, 'p3_k5': 0, 'p3_k6': 0, 'p3_c1': c1, 'p3_c2': c2, 'p3_t': 0})
    tl = legacy.get(10)
    md = f('p_depth')
    if tl or (md > 0 and r.random() < .2):
        depth = min(tl['k'][1] * .45, .22) if tl else 0.0
        motion = round(min(.5, md * .7), 2) if md > 0 else 0.0
        rate = tl['k'][0] if tl else f('p_rate', .2)
        out.update({'p2_on': 1, 'p2_k1': round(rate, 2), 'p2_k2': round(depth, 2), 'p2_k3': .5, 'p2_k4': .3, 'p2_k5': motion, 'p2_k6': 0,
                    'p2_c1': 0, 'p2_c2': 0 if int(f('p_dest')) in (0, 1) else 1, 'p2_t': 0})
    if 14 in legacy:       # looper stays: it only plays what the player grabs
        d = legacy[14]
        out.update({'p1_on': 1, **{f'p1_k{j+1}': round(d['k'][j], 2) for j in range(6)}, 'p1_c1': d['c1'], 'p1_c2': d['c2'], 'p1_t': 0})
    # tags
    if amb and 'Ambient' not in tags: tags.append('Ambient')
    if not ({4, 5} & set(used)) and 'Lofi' in tags: tags.remove('Lofi')
    if 'Shimmer' in tags and not (2 in used or out.get('x5_k4', 0) > .12): tags.remove('Shimmer')
    if special and sigs: tags.append('Special')
    p['tags'] = ' '.join(tags)[:200]
    p['spec'] = ';'.join([f'{k}={v}' for k, v in keep] + [f'{k}={v}' for k, v in out.items()])
for p in OUT: v12_convert(p)

# =====================================================================================================
# v21 - 100 piano / keys presets with an "Accents" sample as layer B (own random stream, appended after everything else so
# no existing preset changes). B is mixed in quietly (about -16..-8 dB under the piano) so it only colours the body / tail;
# the FX chain is built here directly (reverb always, shimmer / reverse / stretch / echo as the tail accent).
# =====================================================================================================
_acc = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'accents_v21.json')))
ACC = {a['stem']: dict(file=a['stem'] + '.wav', fam='', grp='Accents', cat='Accent', rms=a['rms'], att=a['att'], dur=a['dur'], cen=a['cen'], root=60, loop=None) for a in _acc}
ACC.pop('accent - self ', None)
r2 = random.Random(20261210)
def u2(a, b, n=2): return round(r2.uniform(a, b), n)
def ch2(p): return r2.random() < p
use2 = collections.Counter()
def pick2(lst):
    m_ = min(use2[stem(e)] for e in lst); c = [e for e in lst if use2[stem(e)] <= m_]
    e = r2.choice(c); use2[stem(e)] += 1; return e
def A_pool(fams, cen=(0, 4200), dec=None):
    return [e for e in M if e['grp'] == 'Keys' and e['fam'] in fams and e['cat'] in ('Decay', 'Pluck', 'Hit') and e['att'] <= .6 and e['dur'] >= 1.6
            and cen[0] <= e['cen'] <= cen[1] and 'Noise' not in e['file'] and 'Texture' not in e['file']]
def acc(*names): return [ACC[n] for n in names if n in ACC]
G_GLASS = acc('Accent_Glass', 'Accent_Chimes', 'Accent_TubularBell', 'Accent_Xylo_Dry', 'Accent_Bing', 'Accent_Star', 'Accent_Stab', 'Accent_Ele', 'Accent_Bait')
G_SWELL = acc('Accent - Neverland', 'Accent - Oola', 'Accent_Open', 'Accent_Stolen', 'Accent - Xnu', 'Accent - Weegabu', 'Accent - Wimma', 'Accent - Untu', 'Accent_Ghost', 'Accent_Trill', 'Accent_Mercury', 'Accent - Liva', 'Accent - Vibra', 'Accent _Yurr')
G_VOICE = acc('Accent_Ahhh', 'Accent_Choir', 'Accent_Choral', 'Accent_Vocals', 'Accent_Woah', 'Accent - Catch Me', 'Accent - Dim', 'Accent_Hi', 'Accent_Doh')
G_WORDS = [ACC[k] for k in ACC if k.startswith('accent - ') and k.lower() == k]
G_AIR = acc('Accent_Water', 'Accent_Blow', 'Accent_Smoke', 'Accent_Wet', 'Accent_Echo', 'Accent_Delay', 'Accent_Sonar', 'Accent_Backdoor', 'Accent_Bermuda', 'Accent_Useful', 'Accent_Off', 'Accent_Ok')
G_TONE = acc('Accent_Organ', 'Accent_Recorder', 'Accent - Kayak'.replace('Accent - ', 'Accent_'), 'Accent_Wood', 'Accent_GtrSlide', 'Accent - Fizzle', 'Accent_Bounce', 'Accent_Clicked', 'Accent_Decay', 'Accent_Shak', 'Accent_LeftRight', 'Accent_w0w', 'Accent - Drive', 'Accent - Laugher')
G_DUST = acc('Accent_Robots', 'Accent_Unwind', 'Accent_Dice', 'Accent_Scorpion', 'Accent_Flex', 'Accent_Useful', 'Accent_Bermuda', 'Accent_Hi', 'Accent_Choral')

def put_x(sp, slot, t, k, c1=0, c2=0, tg=0):
    pre = f'x{slot}_'
    sp[pre + 'type'] = t; sp[pre + 'on'] = 1
    for j in range(6): sp[f'{pre}k{j+1}'] = round(k[j], 2) if j < len(k) else 0
    sp[pre + 'c1'] = c1; sp[pre + 'c2'] = c2; sp[pre + 't'] = tg

def v21_verb(sp, mix, shim=0.0, size=None, decay=None, hall=None):
    put_x(sp, 5, 13, [size or u2(.45, .72), decay or u2(.45, .68), u2(.42, .66), shim, u2(.08, .22), mix], hall if hall is not None else r2.choice([1, 2, 2, 2]))
def v21_chorus(sp, mix=None):
    put_x(sp, 2, 8, [u2(.12, .3), u2(.22, .45), mix or u2(.18, .32), u2(.08, .24)], r2.choice([0, 0, 1, 3]))
def v21_delay(sp, mix=None):
    put_x(sp, 3, 0, [u2(.38, .62), u2(.22, .36), u2(.15, .32), mix or u2(.12, .22)], r2.choice([0, 2]), 1)
def v21_tape(sp):
    put_x(sp, 1, 4, [u2(.18, .34), u2(.14, .28), u2(.22, .42), u2(.2, .34), u2(.05, .09), u2(.5, .7)], r2.choice([0, 1]), r2.choice([0, 1]))
def v21_comp(sp):
    put_x(sp, 1, 12, [u2(.3, .45), u2(.3, .5), u2(.4, .6), u2(.7, 1.0)], r2.choice([0, 1]))
def v21_reverse(sp, mix=None):
    put_x(sp, 4, 3, [u2(.4, .6), u2(.25, .4), u2(.45, .65), mix or u2(.14, .26)], r2.choice([0, 0, 1]))
def v21_shift(sp):
    put_x(sp, 4, 2, [u2(.48, .52), u2(.3, .45), u2(.2, .35), u2(.15, .3), u2(.3, .5), u2(.11, .2)], 2, 2)
def v21_stretch(sp):
    put_x(sp, 4, 15, [u2(.35, .55), u2(.35, .55), u2(.3, .5), u2(.45, .65), u2(.15, .3), u2(.14, .26)], r2.choice([0, 0, 2]), 0)
def v21_scan(sp):
    put_x(sp, 4, 16, [u2(.4, .55), u2(.3, .5), u2(.45, .7), u2(.25, .4), u2(.4, .6), u2(.14, .24)], r2.choice([0, 1]), r2.choice([0, 2]))
def v21_phaser(sp):
    put_x(sp, 1, 9, [u2(.12, .25), u2(.35, .55), u2(.2, .38), u2(.22, .36)], 0)
def v21_trem(sp):
    sp.update({'p2_on': 1, 'p2_k1': u2(.28, .4), 'p2_k2': u2(.1, .2), 'p2_k3': .5, 'p2_k4': .3, 'p2_k5': 0, 'p2_k6': 0, 'p2_c1': 0, 'p2_c2': 0, 'p2_t': 0})

# flavour: (A families, B pool, subtle ratio range, tags, name suffixes, fx function)
def fx_glass(sp, tg): v21_comp(sp) if ch2(.3) else None; v21_chorus(sp) if ch2(.4) else None; v21_verb(sp, u2(.16, .26), shim=u2(.14, .26), hall=2); (v21_shift(sp) if ch2(.5) else v21_scan(sp)) if ch2(.7) else None; tg.update(['Shimmer', 'Sparkle'])
def fx_swell(sp, tg): v21_chorus(sp) if ch2(.4) else None; v21_delay(sp, u2(.1, .18)) if ch2(.4) else None; v21_reverse(sp) if ch2(.8) else None; v21_verb(sp, u2(.2, .3), shim=u2(.06, .16), size=u2(.6, .8), hall=2); tg.update(['Cinematic', 'Swell'])
def fx_voice(sp, tg): v21_chorus(sp, u2(.2, .3)) if ch2(.5) else None; v21_delay(sp) if ch2(.45) else None; v21_stretch(sp) if ch2(.5) else None; v21_verb(sp, u2(.2, .3), shim=u2(.08, .18), size=u2(.55, .75), hall=2); tg.update(['Choir', 'Ethereal'])
def fx_words(sp, tg): v21_tape(sp) if ch2(.5) else None; v21_delay(sp, u2(.12, .2)); v21_scan(sp) if ch2(.35) else None; v21_verb(sp, u2(.14, .24), shim=u2(0, .1), hall=r2.choice([1, 2])); tg.update(['Vocal', 'Intimate'])
def fx_air(sp, tg): v21_chorus(sp) if ch2(.4) else None; v21_delay(sp) if ch2(.5) else None; v21_stretch(sp) if ch2(.4) else None; v21_verb(sp, u2(.2, .3), shim=u2(.04, .14), size=u2(.6, .8), hall=3 if ch2(.4) else 2); tg.update(['Atmospheric', 'Airy'])
def fx_tone(sp, tg): v21_tape(sp) if ch2(.5) else v21_comp(sp); v21_chorus(sp) if ch2(.5) else None; v21_trem(sp) if ch2(.2) else None; v21_verb(sp, u2(.12, .2), shim=u2(0, .08), size=u2(.4, .6), hall=r2.choice([0, 1, 1])); tg.update(['Warm', 'Organic'])
def fx_dust(sp, tg): v21_tape(sp); v21_phaser(sp) if False else None; v21_chorus(sp) if ch2(.5) else None; v21_scan(sp) if ch2(.4) else None; v21_verb(sp, u2(.14, .24), shim=u2(.04, .12), hall=r2.choice([1, 2])); tg.update(['Lofi', 'Vintage'])
def fx_tape(sp, tg): v21_tape(sp); v21_chorus(sp, u2(.22, .34)); v21_trem(sp) if ch2(.25) else None; v21_delay(sp, u2(.1, .16)) if ch2(.35) else None; v21_verb(sp, u2(.12, .2), hall=r2.choice([0, 1])); tg.update(['Lofi', 'Vintage', 'Warm'])
def fx_cine(sp, tg): v21_stretch(sp) if ch2(.5) else v21_reverse(sp); v21_shift(sp) if False else None; v21_chorus(sp) if ch2(.3) else None; v21_delay(sp, u2(.12, .2)) if ch2(.4) else None; v21_verb(sp, u2(.24, .34), shim=u2(.1, .22), size=u2(.65, .85), hall=2); tg.update(['Cinematic', 'Lush'])

FL = [
 ('glass', ['Yamaha', 'Rhodes'], G_GLASS, (.14, .3), fx_glass, "Glass Prism Frost Crystal Chime Starlight Dew Mirror".split(), 'Bright'),
 ('swell', ['Yamaha', 'Rhodes'], G_SWELL, (.16, .32), fx_swell, "Bloom Tides Horizon Drift Aurora Afterglow Dusk Haze".split(), 'Warm'),
 ('voice', ['Yamaha', 'Rhodes'], G_VOICE, (.12, .26), fx_voice, "Choir Hymn Chorale Vespers Voices Halo Psalm Whisper".split(), 'Warm'),
 ('words', ['Yamaha', 'Rhodes', 'Wurli'], G_WORDS, (.1, .22), fx_words, "Letter Diary Murmur Confession Secret Memory Phone Postcard".split(), 'Warm'),
 ('air', ['Yamaha', 'Rhodes'], G_AIR, (.14, .3), fx_air, "Rain Mist Harbor Tide Breeze Window Lagoon Fog".split(), 'Dark'),
 ('tone', ['Yamaha', 'Rhodes', 'Wurli'], G_TONE, (.1, .24), fx_tone, "Parlor Salon Hall Cabin Porch Chapel Study Room".split(), 'Warm'),
 ('dust', ['Rhodes', 'Wurli'], G_DUST, (.08, .18), fx_dust, "Static Neon Cassette Attic Radio Arcade Satellite Wire".split(), 'Warm'),
 ('tape', ['Wurli', 'Rhodes'], ACC and list(ACC.values()), (.08, .2), fx_tape, "Reel Sunday Velvet Lantern Evening Cedar Amber Lullaby".split(), 'Warm'),
 ('cine', ['Yamaha', 'Rhodes'], G_SWELL + G_VOICE + G_GLASS, (.1, .24), fx_cine, "Credits Skyline Overture Finale Opening Distance Voyage Prelude".split(), 'Warm'),
 ('soft', ['Yamaha'], G_TONE + G_AIR + G_VOICE, (.08, .2), fx_tape, "Felt Ivory Nocturne Etude Waltz Ballad Recital Interlude".split(), 'Dark'),
]
PRE = "Velvet Candle Hushed Gilded Moth Cedar Silver Marble Linen Ember Opal Wren Saffron Willow Copper Slate Harbor Lantern Sunday Hollow Dawn Pale Quiet Soft Slow Golden Evening Winter Amber Ivory".split()
used_n = {p['name'] for p in OUT}
NAMES21 = ['Glass Rain Piano', 'Bright Upright + Chime', 'Sparkle Tail', 'Silver Spurs', 'Diamond Saloon', 'Frost on the Window', 'Ice in the Whiskey', 'Piano With Bells On', 'Starlight Ranch', 'Chandelier Keys', 'Ambient Piano', 'Slow Burn Piano', 'Sundown Swell', 'Tumbleweed Bloom', 'Long Way Home', 'Dust Settling', 'Reverb Tail Sauce', 'Piano Into Clouds', 'Last Light Over Mesa', 'Wide Open Plains', 'Ghost Choir Piano', 'Church on the Prairie', 'Sunday Hymn Piano', 'Whiskey Choir', 'Choir in the Rafters', 'Voices in the Tail', 'Revival Tent Keys', 'Vocal Halo Piano', 'Campfire Ahhs', 'Chapel Dust', 'Use This for Accents', 'B Part Sauce', 'Whispers Under Keys', 'Talking Piano', 'Secret Sauce Keys', 'Voicemail Piano', 'Words in the Tail', 'Spoken Dust', 'Overheard in Saloon', 'Ad-lib Ballad', 'Rainy Saloon', 'Creek Bed Keys', 'Foggy Gulch Piano', 'Wet Felt Piano', 'Dusty Wind Keys', 'Desert Rain', 'Canyon Echo Piano', 'Smoke Signal Keys', 'Water Tower Ballad', 'Canyon Sonar', 'Saloon Upright', 'Honky Tonk Lullaby', 'Parlor Piano', 'Back Room Piano', 'Dusty Upright', 'Slightly Tipsy Piano', 'Church Basement Keys', 'Warm Felt Piano', 'Porch Piano', 'Last Call at the Bar', 'Lofi Saloon', 'Radio in the Attic', 'Dusty Cassette Piano', 'Cheap Motel Keys', 'Satellite Ranch', 'Neon Cactus', 'Arcade at Midnight', 'Static Piano', 'Gas Station Ballad', 'Truck Stop Nocturne', 'Drawing Guns at Noon', 'Showdown Piano', 'High Noon Rhodes', 'Sunday Reel Piano', 'Warm Tape Ballad', 'Bar Closing Time', 'Wurli by Candlelight', 'Two Drinks In', 'Old Reel Lullaby', "Dead Man's Waltz", 'Opening Credits', 'Western Overture', 'Rolling Into Town', 'Dust Cloud Finale', 'Skyline at Dusk', 'Long Ride Out', 'Final Scene Piano', 'Stranger Arrives', 'Horizon Theme', 'Cinematic Accent Piano', 'Felt Piano', 'Soft Nocturne', 'Late Night Upright', 'Quiet Etude', 'Lullaby for Dusty', 'Gentle Accent Piano', 'Midnight Waltz', 'Slow Dance Ballad', 'Hushed Recital', 'Piano for Rainy Days']
def name21(suf):
    if NAMES21:
        n = NAMES21.pop(0)
        if n not in used_n: used_n.add(n); return n
    for _ in range(500):
        n = f'{r2.choice(PRE)} {r2.choice(suf)}'
        if n not in used_n and len(n) <= 22: used_n.add(n); return n
    n = f'Piano Accent {len(used_n)}'; used_n.add(n); return n

NEW21 = []
for fi, (fname, fam, bpool, (rlo, rhi), fxf, suf, mood0) in enumerate(FL):
    for i in range(10):
        pa = A_pool(fam, cen=(0, 4200 if fname not in ('glass',) else 5200))
        A = pick2(pa); Bc = [b for b in bpool if b is not A] or list(ACC.values()); B = pick2(Bc)
        ratio = u2(rlo, rhi)                              # B level relative to A (amplitude)
        morph = round(max(.05, min(.4, (2 / math.pi) * math.atan(ratio * A['rms'] / max(B['rms'], 1e-3)))), 2)
        m = mood0 if ch2(.6) else r2.choice(['Warm', 'Warm', 'Bright', 'Dark'])
        cut = {'Dark': (3800, 6500), 'Warm': (6000, 10500), 'Bright': (9500, 15000)}[m]
        sp = dict(mx_o1=0, mx_o2=0, mx_noise=0, s_a='@' + stem(A), s_b='@' + stem(B), s_morph=morph, s_y=u2(.45, .7), s_kbd=1, s_loop=0, s_start=0)
        sp['s_lvl'] = level(A, B, morph, .2); sp['s_tune'] = .5
        sp.update(f_cut=f'{int(math.exp(r2.uniform(math.log(cut[0]), math.log(cut[1]))))}Hz', f_res=u2(.04, .12), f_env=u2(.05, .2), f_a=.002, f_d=u2(.4, 1.0), f_s=u2(.4, .8), f_kbd=u2(.5, .8),
                  a_a='0.003s', a_d='5s', a_s=1, a_r=f'{u2(.5, 1.1)}s', m_drift=u2(.12, .32))
        tags = {m, 'Piano', 'Accent', 'Subtle', r2.choice(['Soulful', 'Melodic', 'Smooth', 'Sad', 'Cinematic', 'Ballad', 'Clean']), A['fam']}
        fxf(sp, tags)
        for n_ in (1, 2, 3):
            pass
        NEW21.append(dict(name=name21(suf), type='Keys', tags=' '.join(sorted(tags))[:200], spec=';'.join(f'{k}={v}' for k, v in sp.items()), A=stem(A), B=stem(B)))
_ar = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'accents_rms_v21.json')
if os.path.exists(_ar):       # level trim from a DspTest run (HPS_PRESET_RMS=1): aim for rms ~0.055, only gentle moves
    for p in NEW21:
        r_ = json.load(open(_ar)).get(p['name'])
        if r_:
            m_ = re.search(r's_lvl=([0-9.]+)', p['spec']); k_ = max(.7, min(1.6, .055 / max(r_, 1e-4)))
            p['spec'] = p['spec'].replace(f's_lvl={m_.group(1)}', f's_lvl={round(min(1.0, float(m_.group(1)) * k_), 2)}', 1)
OUT.extend(NEW21)
print('v21 accent presets:', len(NEW21), 'unique A', len({p['A'] for p in NEW21}), 'unique B', len({p['B'] for p in NEW21}))


# ---- v23 audit pass: tame drive, wild A/B morphs and extreme levels. Names stay stable. ----
_WILD = re.compile(r'weird|buzzer|spicy|robots|synth$|static|laugher|fizzle|w0w|drive|feedback|cancer|echo|delay|backdoor|wheez|windows|sonar|scorpion|dice|bait|mercury|yoda|boomer|alloc|corona|stroke|kakashi|madara|sakura|tribe|forseer|oola|wimma|weegabu', re.I)
_WILDOK = {'Gritty', 'Lofi', 'Experimental', 'FX', 'Special', 'Plugg'}
_AUD = {'drive': 0, 'morph': 0, 'level': 0, 'res': 0}
def _g(sp, k, d=None):
    m = re.search(r'(?:^|;)' + re.escape(k) + r'=([^;]*)', sp); return m.group(1) if m else d
def _s(sp, k, v):
    if re.search(r'(?:^|;)' + re.escape(k) + r'=', sp): return re.sub(r'((?:^|;)' + re.escape(k) + r'=)[^;]*', lambda m: m.group(1) + str(v), sp, count=1)
    return sp + f';{k}={v}'
def _num(s, d=0.):
    try: return float(re.sub(r'[a-zA-Z]+$', '', s))
    except Exception: return d
_rp = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'preset_rms_v23.json')
_RM = json.load(open(_rp)) if os.path.exists(_rp) else {}
for p in OUT:
    sp = p['spec']; tg = set(p['tags'].split()); gritty = bool(tg & _WILDOK)
    # drive family
    if not gritty and _num(_g(sp, 'm_drive', '0')) > .25: sp = _s(sp, 'm_drive', .25); _AUD['drive'] += 1
    for i in range(1, 6):
        ty = _g(sp, f'x{i}_type')
        if ty is None or _g(sp, f'x{i}_on') != '1': continue
        caps = {'4': {'k4': .5, 'k3': .6}, '7': {'k1': .5, 'k4': .6}, '6': {'k4': .5}}.get(ty, {})
        if gritty: caps = {}
        for k, cap in caps.items():
            v = _g(sp, f'x{i}_{k}')
            if v is not None and _num(v) > cap: sp = _s(sp, f'x{i}_{k}', cap); _AUD['drive'] += 1
    # wild B only with fitting tags
    b = p.get('B', '') or ''
    if not gritty and _WILD.search(b):
        mo = _num(_g(sp, 's_morph', '0'))
        if mo > .3: sp = _s(sp, 's_morph', .3); _AUD['morph'] += 1
    # resonance
    if not gritty and p['type'] not in ('Lead', 'FX') and _num(_g(sp, 'f_res', '0')) > .4: sp = _s(sp, 'f_res', .4); _AUD['res'] += 1
    # level
    r_ = _RM.get(p['name']); sl = _g(sp, 's_lvl')
    if r_ and sl is not None and _num(sl) > 0:
        k_ = 1.0
        if r_ < .02: k_ = min(2.5, .03 / max(r_, 1e-4))
        elif r_ > .13: k_ = max(.5, .09 / r_)
        if abs(k_ - 1) > .01:
            nv = round(min(1.0, _num(sl) * k_), 2)
            if nv != _num(sl): sp = _s(sp, 's_lvl', nv); _AUD['level'] += 1
    p['spec'] = sp
print('v23 audit changes:', _AUD)

# ---- v26: oscillators removed. Strip their params, drop presets that had no sample, fold -12st into master tune. ----
_DEAD = re.compile(r'^(o1_|o2_|mx_|pm_|w_f2$|w_p1$|w_p2$)')
_keep = []; _drop = []
for p in OUT:
    parts = [kv for kv in p['spec'].split(';') if kv]
    kv = {}
    for part in parts:
        k, _, v = part.partition('=')
        kv[k] = v
    if 's_a' not in kv or _num(kv.get('s_lvl', '0')) < .001:
        _drop.append(p['name']); continue
    if kv.get('o1_freq') == '-12st' and 'm_tune' not in kv: kv['m_tune'] = '0'
    p['spec'] = ';'.join(f'{k}={v}' for k, v in kv.items() if not _DEAD.match(k))
    _keep.append(p)
OUT[:] = _keep
print('v26 oscillators removed; dropped sample-less presets:', len(_drop))

# ---- v34: usable presets: no detuned / wobbling pitch ----
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import preset_usable
print('v34 usable pass:', preset_usable.apply(OUT, ALL))

# ---- v35: artist set + selection to about 600 presets ----
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'artist_presets.py')).read())

# ---- v33: names describe the sound (source, character, role, layer B). Old names are kept as an old -> new table so favourites and saved projects still find their preset. ----
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import preset_names
_RENAMED = preset_names.rename(OUT, ALL, DEFAULT_NAME)
DEFAULT_NAME = _RENAMED.get(DEFAULT_NAME, DEFAULT_NAME)
if any(p['name'] == 'Smooth Warm Rhodes Keys' for p in OUT): DEFAULT_NAME = 'Smooth Warm Rhodes Keys'   # clean start sound
_RENAMED = {k: v for k, v in _RENAMED.items() if not k.startswith('v35_')}
print('v33 renamed:', len(_RENAMED))

order = {t: i for i, t in enumerate(['Keys', 'Pad', 'Strings', 'Choir', 'Brass', 'Guitar', 'Winds', 'World', 'Pluck', 'Bell', 'Lead', 'Bass', 'Atmos', 'FX'])}
OUT.sort(key=lambda p: (order[p['type']], p['name']))
def q(s): return s.replace('\\', '\\\\').replace('"', '\\"')
lines = ['#pragma once', '// generated by Tools/make_presets.py - do not edit by hand', 'namespace hps {',
         'struct FactoryPreset { const char* name; const char* type; const char* tags; const char* spec; };',
         f'inline const char* kDefaultPreset = "{q(DEFAULT_NAME)}";', 'inline const FactoryPreset kFactory[] = {']
for p in OUT: lines.append(f'    {{ "{q(p["name"])}", "{p["type"]}", "{q(p["tags"])}", "{q(p["spec"])}" }},')
lines += ['};', f'inline const int kFactoryCount = {len(OUT)};',
          'struct RenamedPreset { const char* from; const char* to; };', 'inline const RenamedPreset kRenamed[] = {']
for o, n in sorted(_RENAMED.items()): lines.append(f'    {{ "{q(o)}", "{q(n)}" }},')
lines += ['};', f'inline const int kRenamedCount = {len(_RENAMED)};', '}']
open(os.path.join(os.path.dirname(__file__), '..', 'Source', 'FactoryPresets.h'), 'w').write('\n'.join(lines) + '\n')
json.dump(OUT, open('/tmp/presets_full.json', 'w')); json.dump([dict(name=p['name'], type=p['type'], A=p['A'], B=p['B']) for p in OUT], open('/tmp/presets_used.json', 'w'))
print(len(OUT), 'presets;', len({p['A'] for p in OUT} | {p['B'] for p in OUT}), 'distinct sounds;', dict(collections.Counter(p['type'] for p in OUT)))
print("RELAX", dict(RELAX))
