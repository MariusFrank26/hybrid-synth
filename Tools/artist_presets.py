"""v35: artist-driven factory set.

Runs inside make_presets.py (exec'd with its globals) after the usable pass and before the naming pass.
  1. builds new presets from the new sound groups (mallets, choir, user synths / bells / basses, new keys, new strings ...) for 20 artist styles
  2. gives every artist ~20 presets: the new ones plus the best matching old ones
  3. fills up with the best remaining old presets (no duplicates, little experimental) to about 600 in total
Style notes are about sound character (instrument families, mood, space, texture), not about copying any recording.
"""
import random, re, math, os, collections

RA = random.Random(20261218)
def ur(a, b, n=2): return round(RA.uniform(a, b), n)
def pr(p): return RA.random() < p
def S(e): return os.path.splitext(os.path.basename(e['file']))[0]

# hand fixes for roots the analyser could not hear (chords): playing the chord's root note plays the sample unshifted
FIX_ROOTS = {'Choir_Synthy_Am': 57, 'Choir_Synthy_D': 50, 'Choir_Synthy_Fm': 53, 'Choir_Synthy_Gm': 55, 'Choir_High_Am': 57}
def fix_manifest(entries):
    for e in entries:
        s = S(e)
        if s in FIX_ROOTS: e['root'] = float(FIX_ROOTS[s]); e['rootGuess'] = False
fix_manifest(ALL)

BADN = re.compile(r'wobble|snake|radio|stop|weird|bend|slide|warp|dive|drop|sour|detun|alien|batman|lawnmower|feedback|fall|wick|yoda|droid|circus', re.I)
def sel(grp=None, fam=None, cats=None, rx=None, nrx=BADN, dur=(0, 99), att=(0, 99), cen=(0, 30000), pitched=True, rmin=0.003):
    g = [grp] if isinstance(grp, str) else grp; f = [fam] if isinstance(fam, str) else fam; out = []
    for e in ALL:
        if g and e['grp'] not in g: continue
        if f and e['fam'] not in f: continue
        if cats and e['cat'] not in cats: continue
        s = S(e)
        if rx and not re.search(rx, s, re.I): continue
        if nrx and nrx.search(s): continue
        if not (dur[0] <= e['dur'] <= dur[1]) or not (att[0] <= e['att'] <= att[1]) or not (cen[0] <= e['cen'] <= cen[1]): continue
        if pitched and e.get('rootGuess'): continue
        if e['rms'] < rmin: continue
        out.append(e)
    return out

USE = collections.Counter()
def pk(pool, avoid=()):
    pool = [e for e in pool if S(e) not in avoid] or pool
    m = min(USE[S(e)] for e in pool); c = [e for e in pool if USE[S(e)] <= m]
    e = RA.choice(c); USE[S(e)] += 1; return e

# ---------------------------------------------------------------- pools
MAL = sel('Mallets', cats=('Pluck', 'Hit'), nrx=re.compile('xan', re.I))
KEYN = sel('Keys', fam='Keys', cats=('Decay', 'Pluck', 'Hit'), dur=(1.6, 14))
PIAN = [e for e in KEYN if re.search(r'piano|grand|keys (soft|basic|melodic|tone|life|heaven|frost|december|ensom|ferma|lucius)|key (clear|invest|queen|society|work)', S(e), re.I)]
RHOD = [e for e in KEYN if re.search(r'rhodes|epiano|wurli|organ', S(e), re.I)]
OLDKEYS = sel('Keys', fam=('Rhodes', 'Yamaha', 'Wurli'), cats=('Decay', 'Pluck'), dur=(1.6, 14), cen=(0, 4200), nrx=re.compile('noise|texture', re.I))
RAGE = [e for e in KEYN if re.search(r'rage|uzi|takeoff|jumpman|future|dababy|rocky|laser|stellar|peak|sharp|velo|jynx|snap|undercover', S(e), re.I)] or KEYN
SYNN = sel('Synth', fam='Synth', cats=('Pluck', 'Decay', 'Hit'), dur=(1.5, 8))
UBELL = sel('User', rx=r'^\+ bell', cats=('Pluck', 'Decay', 'Pad', 'Hit', 'Swell'), dur=(1.0, 20))
UBASS = sel('User', rx=r'^\+ bass', dur=(1.0, 20))
USYN = sel('User', rx=r'^\+ synth', cats=('Pluck', 'Decay', 'Pad', 'Swell', 'Hit'), dur=(1.0, 20))
CHO = sel('Choir', cats=('Swell', 'Drone', 'Texture'), dur=(4, 30), nrx=re.compile('chant|hah', re.I))
STR_P = sel('Strings', cats=('Pluck', 'Hit', 'Decay'), dur=(0.9, 12), nrx=re.compile('weird|yoda|wick', re.I))
STR_S = sel('Strings', cats=('Swell', 'Pad', 'Decay', 'Drone'), dur=(3, 30), nrx=re.compile('weird|yoda|wick', re.I))
ETH = sel('Ethnic', cats=('Pluck', 'Decay', 'Hit', 'Swell', 'Pad'), dur=(1.0, 14))
FLU = sel('Flute', cats=('Pluck', 'Decay', 'Swell', 'Pad'), dur=(1.2, 14), cen=(0, 5000))
GTR = sel('Guitar', cats=('Pluck', 'Decay'), dur=(1.2, 12), cen=(0, 4500))
BRS = sel('Brass', cats=('Hit', 'Pluck', 'Decay'), dur=(0.8, 6))
PADB = sel('Synth', fam=('Gleeman', 'Juno', 'OB8', 'Synthex', 'Synergy'), cats=('Pad', 'Swell'), dur=(3, 25), cen=(0, 3800))
TEX_AIR = sel('Texture', rx=r'rain|city|crickets|windy|woods|meadow|grass|barcelona|spanish|deck|static|warmth', dur=(5, 30), pitched=False, nrx=BADN, rmin=0.0005)
ACCS = list(ACC.values()) if 'ACC' in globals() else []
G_SOFT = [a for a in ACCS if re.search(r'glass|chimes|tubular|xylo|bing|star|ahhh|choir|choral|vocals|water|smoke|echo|wet|organ', a['file'], re.I)]

# ---------------------------------------------------------------- build helpers
def put_fx(sp, slot, t, k, c1=0, c2=0, tg=0):
    pre = f'x{slot}_'
    sp[pre + 'type'] = t; sp[pre + 'on'] = 1
    for j in range(6): sp[f'{pre}k{j+1}'] = round(k[j], 2) if j < len(k) else 0
    sp[pre + 'c1'] = c1; sp[pre + 'c2'] = c2; sp[pre + 't'] = tg

def fx_verb(sp, mix, shim=0.0, hall=2, big=False):
    put_fx(sp, 5, 13, [ur(.6, .8) if big else ur(.42, .66), ur(.55, .72) if big else ur(.42, .62), ur(.42, .62), shim, ur(.06, .18), mix], hall)
def fx_chorus(sp, mix=None): put_fx(sp, 2, 8, [ur(.12, .28), ur(.22, .42), mix or ur(.18, .3), ur(.08, .22)], RA.choice([0, 0, 1, 3]))
def fx_delay(sp, mix=None): put_fx(sp, 3, 0, [ur(.4, .6), ur(.22, .34), ur(.1, .2), mix or ur(.12, .22)], RA.choice([0, 2]), 1)
def fx_tape(sp): put_fx(sp, 1, 4, [ur(.12, .26), ur(.1, .22), ur(.22, .4), ur(.18, .3), ur(.04, .08), ur(.5, .7)], RA.choice([0, 1]), RA.choice([0, 1]))
def fx_vinyl(sp): put_fx(sp, 1, 5, [ur(.22, .32), ur(.1, .16), ur(.04, .1), ur(.4, .6)], 0, 0)       # crackle, noise, warp (kept tiny: pitch), age
def fx_comp(sp): put_fx(sp, 1, 12, [ur(.3, .45), ur(.3, .5), ur(.4, .6), 1.0], RA.choice([0, 1]))
def fx_reverse(sp): put_fx(sp, 4, 3, [ur(.4, .6), ur(.25, .4), ur(.45, .65), ur(.12, .22)], 0)
def fx_stretch(sp): put_fx(sp, 4, 15, [ur(.35, .55), ur(.35, .55), ur(.3, .5), ur(.45, .65), ur(.15, .3), ur(.14, .24)], 0, 0)
def fx_scan(sp): put_fx(sp, 4, 16, [ur(.4, .55), ur(.3, .5), ur(.45, .7), ur(.25, .4), ur(.4, .6), ur(.14, .24)], RA.choice([0, 1]), 0)
def fx_trem(sp): put_fx(sp, 4, 10, [ur(.28, .4), ur(.12, .22), .5, .3, 0, 0], 0, 0)
def fx_grain(sp): put_fx(sp, 4, 1, [ur(.5, .8), ur(.45, .7), ur(.1, .3), ur(.16, .3)], 1, 0)
def fx_drive(sp, g=(.25, .4)): put_fx(sp, 2, 7, [ur(*g), ur(.4, .6), .5, ur(.35, .6)], 0)

CUT = {'Dark': (2400, 5000), 'Warm': (5000, 9500), 'Bright': (9500, 15000)}
def build(t, A, B, morph, mood, tags, fxf, cutov=None, loop=0, a_a=.003, a_d=5, a_s=1, a_r=(.5, 1.1), res=(.04, .12), start=0.0, target=.2, drift=(.08, .18), glide=0.0):
    B = B or A
    sp = dict(s_a='@' + S(A), s_b='@' + S(B), s_morph=morph, s_y=ur(.45, .7), s_kbd=1, s_loop=loop, s_start=start)
    sp['s_lvl'] = level(A, B, morph, target); sp['s_tune'] = .5
    lo, hi = CUT[mood]
    sp.update(f_cut=f'{cutov or int(math.exp(RA.uniform(math.log(lo), math.log(hi))))}Hz', f_res=ur(*res), f_env=ur(.05, .2), f_a=.002, f_d=ur(.4, 1.0), f_s=ur(.4, .8), f_kbd=ur(.5, .8),
              a_a=f'{a_a}s', a_d=f'{a_d}s', a_s=a_s, a_r=f'{ur(*a_r)}s', m_drift=ur(*drift))
    if glide: sp['m_glide'] = glide
    tg = set(tags) | {mood}
    fxf(sp, tg)
    for n in range(1, 6):
        if f'x{n}_type' not in sp: pass
    return dict(name='tmp', type=t, tags=' '.join(sorted(tg))[:190], spec=';'.join(f'{k}={v}' for k, v in sp.items()), A=S(A), B=S(B))

def skipn(e, lo=.2, hi=.5):
    return 0.0 if e['att'] < .6 else round(min(.95, e['att'] * ur(lo, hi) / (0.6 * e['dur'])), 2)

# fx flavours: sp, tags
def F_tape(sp, tg): fx_tape(sp); fx_chorus(sp) if pr(.5) else None; fx_verb(sp, ur(.12, .2), hall=RA.choice([0, 1])); tg.update(['Lofi', 'Vintage'])
def F_vinyl(sp, tg): fx_vinyl(sp); fx_tape(sp) if False else None; fx_chorus(sp, ur(.16, .26)) if pr(.5) else None; fx_verb(sp, ur(.14, .24), hall=RA.choice([1, 2])); tg.update(['Lofi', 'Dusty'])
def F_dark(sp, tg): fx_comp(sp) if pr(.5) else None; fx_delay(sp, ur(.08, .14)) if pr(.5) else None; fx_verb(sp, ur(.22, .32), shim=ur(0, .1), hall=2, big=True); tg.update(['Cinematic', 'Eerie'])
def F_clean(sp, tg): fx_comp(sp) if pr(.4) else None; fx_chorus(sp) if pr(.3) else None; fx_verb(sp, ur(.1, .18), hall=RA.choice([0, 1])); tg.update(['Clean'])
def F_space(sp, tg): fx_chorus(sp) if pr(.5) else None; fx_delay(sp) if pr(.6) else None; fx_stretch(sp) if pr(.4) else fx_reverse(sp) if pr(.5) else None; fx_verb(sp, ur(.26, .38), shim=ur(0, .14), hall=2, big=True); tg.update(['Atmospheric', 'Lush'])
def F_echo(sp, tg): fx_delay(sp, ur(.16, .26)); fx_verb(sp, ur(.16, .26), hall=RA.choice([1, 2])); fx_chorus(sp) if pr(.3) else None; tg.update(['Melodic'])
def F_glass(sp, tg): fx_comp(sp) if pr(.3) else None; fx_chorus(sp) if pr(.4) else None; fx_verb(sp, ur(.16, .26), shim=ur(.12, .24), hall=2); fx_scan(sp) if pr(.5) else None; tg.update(['Shimmer', 'Sparkle'])
def F_choir(sp, tg): fx_chorus(sp, ur(.2, .3)) if pr(.5) else None; fx_delay(sp) if pr(.4) else None; fx_stretch(sp) if pr(.5) else None; fx_verb(sp, ur(.24, .34), shim=ur(.08, .2), hall=2, big=True); tg.update(['Choir', 'Ethereal'])
def F_gtr(sp, tg): fx_tape(sp) if pr(.5) else None; fx_chorus(sp) if pr(.5) else None; fx_delay(sp, ur(.12, .2)) if pr(.5) else None; fx_verb(sp, ur(.14, .24), hall=RA.choice([1, 2])); tg.update(['Organic'])
def F_bass(sp, tg): fx_comp(sp); fx_drive(sp) if pr(.5) else None; tg.update(['Heavy'])
def F_grain(sp, tg): fx_grain(sp); fx_delay(sp, ur(.1, .16)) if pr(.4) else None; fx_verb(sp, ur(.2, .3), shim=ur(.04, .14), hall=2, big=True); tg.update(['Psychedelic', 'Dreamy'])
def F_pump(sp, tg): fx_trem(sp); fx_chorus(sp) if pr(.4) else None; fx_verb(sp, ur(.16, .24), hall=1); tg.update(['Wide'])

# ---------------------------------------------------------------- kinds: each returns a preset dict
def k_mallet(c):
    A = pk(MAL); B = pk(PADB) if pr(c.get('padb', .35)) else None
    mood = c['mood']()
    morph = ur(.12, .28) if B else 0.0
    t = 'Bell' if A['cen'] > 2300 else 'Pluck'
    return build(t, A, B, morph, mood, {'Mallet', 'Melodic'}, RA.choice(c.get('fxm', [F_echo, F_glass, F_space])), a_d=4, a_r=(.5, 1.0))
def k_keys(c):
    pool = {'piano': PIAN, 'rhodes': RHOD, 'rage': RAGE, 'any': KEYN, 'old': OLDKEYS}[c.get('kpool', 'any')]
    A = pk(pool); B = pk(G_SOFT) if (G_SOFT and pr(c.get('accb', .35))) else None
    mood = c['mood']()
    morph = ur(.06, .2) if B else 0.0
    return build('Keys', A, B, morph, mood, {'Piano' if pool is PIAN else 'Keys'}, RA.choice(c.get('fxk', [F_tape, F_clean, F_dark])), a_r=(.5, 1.1), target=.2)
def k_vinylkeys(c):
    A = pk(OLDKEYS + RHOD + PIAN); mood = RA.choice(['Dark', 'Dark', 'Warm'])
    return build('Keys', A, None, 0.0, mood, {'Soulful', 'Keys'}, F_vinyl, a_r=(.6, 1.3), target=.2)
def k_syn(c):
    A = pk(SYNN); mood = c['mood']()
    return build('Lead' if A['cat'] == 'Decay' else 'Pluck', A, None, 0.0, mood, {'Synth', 'Plugg'}, RA.choice(c.get('fxs', [F_echo, F_glass, F_pump])), a_r=(.3, .8))
def k_usyn(c):
    A = pk(USYN); mood = c['mood'](); t = 'Pad' if A['cat'] in ('Pad', 'Swell') else 'Pluck'
    return build(t, A, None, 0.0, mood, {'Synth'}, RA.choice([F_echo, F_space, F_glass]), loop=1, a_a=(.4 if t == 'Pad' else .003), a_r=(.8, 1.8), start=skipn(A))
def k_ubell(c):
    A = pk(UBELL); mood = c['mood']()
    return build('Bell', A, None, 0.0, mood, {'Bell'}, RA.choice(c.get('fxb', [F_glass, F_echo, F_dark])), loop=1 if A['dur'] > 4 else 0, a_r=(.5, 1.2))
def k_ubass(c):
    A = pk(UBASS); mood = RA.choice(['Dark', 'Dark', 'Warm'])
    return build('Bass', A, None, 0.0, mood, {'Bass', 'Sub'}, F_bass, cutov=RA.randint(900, 2200), loop=1 if A['dur'] > 4 else 0, a_a=.003, a_r=(.15, .35), res=(.04, .14))
def k_choir(c):
    A = pk(CHO); B = pk(STR_S + PADB) if pr(.55) else None; mood = RA.choice(['Dark', 'Warm'])
    return build('Choir', A, B, ur(.18, .34) if B else 0.0, mood, {'Choir', 'Cinematic'}, F_choir, loop=1, a_a=ur(.2, .6), a_r=(1.2, 2.6), start=skipn(A), target=.17)
def k_rain(c):
    base = pk(STR_S + PADB); T = pk(TEX_AIR); mood = RA.choice(['Dark', 'Warm'])
    p = build('Atmos', base, T, ur(.16, .3), mood, {'Ambient', 'Atmospheric'}, F_space, loop=1, a_a=ur(.3, .9), a_r=(1.6, 3.2), start=skipn(base), target=.13)
    return p
def k_strings(c):
    if pr(c.get('sust', .35)):
        A = pk(STR_S); mood = RA.choice(['Dark', 'Warm']); t = 'Strings'
        return build(t, A, None, 0.0, mood, {'Strings', 'Cinematic'}, RA.choice([F_dark, F_space, F_tape]), loop=1, a_a=ur(.05, .3), a_r=(.8, 1.6), start=skipn(A), target=.17)
    A = pk(STR_P); mood = c['mood']()
    return build('Strings' if A['cat'] != 'Hit' else 'Pluck', A, None, 0.0, mood, {'Strings', 'Pizzicato'}, RA.choice([F_echo, F_clean, F_dark]), a_r=(.3, .8))
def k_ethnic(c):
    A = pk(ETH); mood = c['mood']()
    return build('World', A, pk(PADB) if pr(.3) else None, ur(.1, .22), mood, {'Ethnic', 'World'}, RA.choice([F_space, F_echo, F_dark]), loop=1 if A['cat'] in ('Swell', 'Pad') else 0, a_r=(.6, 1.4), start=skipn(A))
def k_flute(c):
    A = pk(FLU); mood = c['mood'](); B = pk(PADB) if pr(.3) else None
    return build('Winds', A, B, ur(.1, .22) if B else 0.0, mood, {'Flute', 'Melodic'}, RA.choice(c.get('fxf', [F_echo, F_dark, F_space])), loop=1 if A['cat'] in ('Swell', 'Pad') else 0, a_a=(.02 if A['att'] > .2 else .004), a_r=(.4, .9), start=skipn(A))
def k_guitar(c):
    A = pk(GTR); mood = c['mood'](); B = pk(PADB) if pr(.25) else None
    return build('Guitar', A, B, ur(.1, .2) if B else 0.0, mood, {'Guitar', 'Melodic'}, RA.choice(c.get('fxg', [F_gtr, F_echo, F_tape])), a_r=(.4, .9), start=skipn(A))
def k_brass(c):
    A = pk(BRS); mood = c['mood']()
    return build('Brass', A, None, 0.0, mood, {'Brass', 'Stab'}, RA.choice([F_clean, F_pump, F_tape]), a_r=(.2, .5), target=.2)
KINDS = dict(mallet=k_mallet, keys=k_keys, vinylkeys=k_vinylkeys, syn=k_syn, usyn=k_usyn, ubell=k_ubell, ubass=k_ubass, choir=k_choir, rain=k_rain, strings=k_strings,
             ethnic=k_ethnic, flute=k_flute, guitar=k_guitar, brass=k_brass)

def MD(w): return lambda: RA.choices(['Dark', 'Warm', 'Bright'], w)[0]
DK, WM, BR, MIX = MD((.6, .35, .05)), MD((.2, .6, .2)), MD((.05, .3, .65)), MD((.35, .4, .25))

# ---------------------------------------------------------------- the 20 artists
# new: how many presets of which kind are built | want / bad: how old presets are scored (type, family, tag weights)
ARTISTS = [
 dict(name='Drake', tag='Drake', new=[('vinylkeys', 3), ('keys', 2, dict(kpool='old', mood=DK)), ('rain', 1), ('ubell', 1, dict(mood=WM)), ('mallet', 1, dict(mood=WM, fxm=[F_echo])), ('strings', 1, dict(mood=DK, sust=.6))],
      types={'Keys': 2, 'Pad': 1, 'Atmos': .5, 'Bell': .6, 'Strings': .5}, fams={'Rhodes': 1.5, 'Yamaha': 1.2, 'Wurli': 1.2, 'Gleeman': .5}, tags={'Lofi': 1.5, 'Dark': 1, 'Warm': 1, 'Soulful': 1.5, 'Smooth': 1, 'Vintage': 1, 'RnB': 1, 'Sad': .7, 'LateNight': 1.5}, bad={'Plugg': 2, 'Gritty': 1.5, 'Bright': 1, 'Special': 2, 'Psychedelic': 1}),
 dict(name='Travis Scott', tag='Travis_Scott', new=[('choir', 2), ('rain', 2), ('guitar', 2, dict(mood=DK, fxg=[F_space, F_dark])), ('ubell', 1, dict(mood=DK, fxb=[F_dark])), ('usyn', 1, dict(mood=DK)), ('mallet', 1, dict(mood=DK, fxm=[F_dark, F_space]))],
      types={'Pad': 2, 'Atmos': 1.5, 'Choir': 2, 'Guitar': 1, 'Bell': 1, 'FX': .5}, fams={'Gleeman': 1.2, 'Juno': 1, 'Synthex': 1, 'OB8': 1, 'Guitar': .8}, tags={'Dark': 1.5, 'Psychedelic': 2, 'Lush': 1.5, 'Cinematic': 1.5, 'Eerie': 1.5, 'Haunted': 1.5, 'Ambient': 1, 'Dreamy': 1, 'Trap': 1, 'Evolving': 1}, bad={'Clean': 1, 'Bright': 1, 'Subtle': 1}),
 dict(name='Don Toliver', tag='Don_Toliver', new=[('mallet', 2, dict(mood=DK, fxm=[F_dark, F_glass])), ('choir', 1), ('keys', 2, dict(kpool='rage', mood=DK, fxk=[F_dark, F_glass])), ('usyn', 1, dict(mood=DK))],
      types={'Pad': 1, 'Keys': 1, 'Bass': .5, 'Lead': 1, 'Bell': 1}, fams={'Gleeman': 1, 'OB8': 1, 'Juno': 1}, tags={'Don_Toliver': 6, 'Psychedelic': 2, 'Dark': 1, 'Trap': 1, 'Glide': 1, 'Lush': 1}, bad={'Clean': 1}),
 dict(name='Kendrick Lamar', tag='Kendrick_Lamar', new=[('vinylkeys', 2), ('keys', 2, dict(kpool='rhodes', mood=WM, fxk=[F_tape, F_clean])), ('brass', 2, dict(mood=WM)), ('strings', 2, dict(mood=WM, sust=.5)), ('flute', 2, dict(mood=WM))],
      types={'Keys': 2, 'Brass': 1.5, 'Strings': 1, 'Winds': 1, 'Guitar': .7, 'Pad': .5}, fams={'Rhodes': 1.5, 'Wurli': 1.5, 'Yamaha': 1, 'Brass': 1.2, 'Flute': 1, 'Strings': 1}, tags={'Soulful': 2, 'Warm': 1.2, 'Vintage': 1.5, 'Organic': 1, 'Smooth': 1, 'Lofi': 1, 'Melodic': .5}, bad={'Psychedelic': 1, 'Plugg': 1.5, 'Gritty': 1}),
 dict(name='Kanye West', tag='Kanye_West', new=[('choir', 2), ('strings', 2, dict(mood=WM, sust=.6)), ('brass', 2, dict(mood=WM)), ('keys', 2, dict(kpool='piano', mood=WM, fxk=[F_tape, F_clean]))],
      types={'Choir': 2, 'Strings': 2, 'Brass': 1.5, 'Keys': 1, 'Pad': 1}, fams={'Strings': 1.5, 'Brass': 1.5, 'Yamaha': 1, 'Rhodes': .8}, tags={'Soulful': 2, 'Warm': 1, 'Cinematic': 1.2, 'Choir': 2, 'Vintage': 1, 'Vocal': 1.5, 'Sad': .5}, bad={'Plugg': 1.5, 'Gritty': 1.5}),
 dict(name='Future', tag='Future', new=[('flute', 3, dict(mood=DK, fxf=[F_dark, F_echo])), ('ubell', 2, dict(mood=DK)), ('mallet', 2, dict(mood=DK, fxm=[F_dark, F_echo])), ('strings', 1, dict(mood=DK, sust=0)), ('ubass', 1)],
      types={'Winds': 2, 'Bell': 1.5, 'Pluck': 1, 'Keys': .8, 'Pad': .5}, fams={'Flute': 2, 'Yamaha': 1, 'Rhodes': .8}, tags={'Dark': 2, 'Trap': 1.5, 'Eerie': 1.5, 'Melodic': 1, 'Haunted': 1, 'Sad': 1}, bad={'Bright': 1.5, 'Lofi': 1, 'Soulful': 1}),
 dict(name='Metro Boomin', tag='Metro_Boomin', new=[('choir', 3), ('strings', 2, dict(mood=DK, sust=.6)), ('ubell', 1, dict(mood=DK, fxb=[F_dark])), ('keys', 2, dict(kpool='piano', mood=DK, fxk=[F_dark])), ('rain', 1), ('ubass', 1)],
      types={'Pad': 2, 'Choir': 2, 'Strings': 1.5, 'Atmos': 1, 'Keys': 1, 'Brass': 1}, fams={'Strings': 1.2, 'Gleeman': 1, 'Yamaha': 1, 'Brass': 1}, tags={'Dark': 2, 'Cinematic': 2, 'Eerie': 2, 'Haunted': 1.5, 'Trap': 1.5, 'Evolving': 1, 'Lush': 1}, bad={'Bright': 2, 'Clean': 1, 'Soulful': .5}),
 dict(name='Playboi Carti', tag='Playboi_Carti', new=[('syn', 4, dict(mood=BR, fxs=[F_echo, F_glass])), ('ubell', 2, dict(mood=BR, fxb=[F_glass, F_echo])), ('keys', 2, dict(kpool='rage', mood=BR, fxk=[F_glass, F_clean])), ('usyn', 2, dict(mood=BR))],
      types={'Lead': 2, 'Pluck': 1.5, 'Bell': 1.5, 'Keys': .5}, fams={'OB8': 1, 'Gleeman': .8, 'Synthex': 1}, tags={'Plugg': 2, 'Bright': 1.5, 'Sparkle': 1.2, 'Glide': 1, 'Trap': 1, 'Psychedelic': 1, 'Gritty': .5}, bad={'Soulful': 1.5, 'Lofi': 1.5, 'Warm': .5}),
 dict(name='Lil Uzi Vert', tag='Lil_Uzi_Vert', new=[('syn', 3, dict(mood=BR)), ('mallet', 2, dict(mood=BR, fxm=[F_glass, F_echo])), ('ubell', 2, dict(mood=BR)), ('keys', 2, dict(kpool='rage', mood=BR, fxk=[F_glass, F_echo])), ('usyn', 1, dict(mood=BR))],
      types={'Lead': 2, 'Bell': 1.5, 'Pluck': 1.5, 'Keys': 1}, fams={'OB8': 1, 'Synthex': 1, 'Juno': 1}, tags={'Bright': 2, 'Melodic': 1.5, 'Sparkle': 1.5, 'Plugg': 1.5, 'Shimmer': 1, 'Dreamy': 1}, bad={'Dark': 1.5, 'Lofi': 1, 'Eerie': 1}),
 dict(name='21 Savage', tag='21_Savage', new=[('keys', 3, dict(kpool='piano', mood=DK, fxk=[F_dark, F_clean])), ('flute', 2, dict(mood=DK, fxf=[F_dark])), ('ubell', 2, dict(mood=DK, fxb=[F_dark])), ('strings', 2, dict(mood=DK, sust=.4)), ('ubass', 1)],
      types={'Keys': 2, 'Winds': 1.2, 'Bell': 1, 'Strings': 1, 'Pad': .8, 'Bass': .5}, fams={'Yamaha': 1.5, 'Flute': 1.2, 'Strings': 1}, tags={'Dark': 2, 'Eerie': 1.5, 'Cinematic': 1, 'Trap': 1.5, 'Sad': 1, 'Haunted': 1}, bad={'Bright': 2, 'Plugg': 1, 'Lush': .5}),
 dict(name='J. Cole', tag='J_Cole', new=[('vinylkeys', 3), ('guitar', 3, dict(mood=WM)), ('strings', 1, dict(mood=WM, sust=.6)), ('flute', 1, dict(mood=WM)), ('brass', 1, dict(mood=WM))],
      types={'Keys': 2, 'Guitar': 2, 'Strings': 1, 'Winds': .8, 'Brass': .8}, fams={'Yamaha': 1.5, 'Rhodes': 1.2, 'Guitar': 1.5, 'Wurli': 1}, tags={'Soulful': 2, 'Warm': 1.5, 'Organic': 1.5, 'Smooth': 1, 'Vintage': 1, 'Sad': .8, 'Ballad': 1.2}, bad={'Plugg': 1.5, 'Gritty': 1.5, 'Psychedelic': 1}),
 dict(name='Tyler, The Creator', tag='Tyler_The_Creator', new=[('keys', 3, dict(kpool='rhodes', mood=WM, fxk=[F_tape, F_pump, F_clean])), ('brass', 2, dict(mood=BR)), ('mallet', 2, dict(mood=WM, fxm=[F_echo, F_pump])), ('syn', 1, dict(mood=WM, fxs=[F_pump])), ('usyn', 1, dict(mood=WM))],
      types={'Keys': 2, 'Brass': 1.2, 'Pad': 1, 'Pluck': .8, 'Lead': .6}, fams={'Rhodes': 1.5, 'Wurli': 1.5, 'Juno': 1.2, 'Gleeman': 1, 'Brass': 1}, tags={'Warm': 1.5, 'Lush': 1.5, 'Soulful': 1.2, 'Funky': 1.5, 'Wide': 1, 'Smooth': 1, 'Bright': .5}, bad={'Eerie': 1.5, 'Haunted': 1.5, 'Gritty': 1}),
 dict(name='Lil Baby', tag='Lil_Baby', new=[('guitar', 3, dict(mood=DK)), ('keys', 2, dict(kpool='piano', mood=DK, fxk=[F_dark, F_echo])), ('flute', 1, dict(mood=DK)), ('ubell', 1, dict(mood=DK)), ('mallet', 1, dict(mood=DK)), ('strings', 1, dict(mood=DK))],
      types={'Guitar': 2, 'Keys': 1.5, 'Winds': 1, 'Bell': 1, 'Strings': .8, 'Pluck': .8}, fams={'Guitar': 2, 'Yamaha': 1, 'Flute': 1}, tags={'Melodic': 2, 'Sad': 1.5, 'Dark': 1.2, 'Trap': 1.2, 'Organic': 1, 'Picked': 1.5, 'Ballad': 1}, bad={'Plugg': 1, 'Psychedelic': 1.5}),
 dict(name='Gunna', tag='Gunna', new=[('flute', 3, dict(mood=WM, fxf=[F_echo, F_space])), ('mallet', 2, dict(mood=WM, fxm=[F_echo, F_space])), ('strings', 2, dict(mood=WM, sust=0)), ('ubell', 1, dict(mood=WM)), ('keys', 1, dict(kpool='piano', mood=WM)), ('ethnic', 1, dict(mood=WM))],
      types={'Winds': 2, 'Pluck': 1.2, 'Bell': 1, 'Strings': 1, 'Pad': .8, 'Keys': .6}, fams={'Flute': 2, 'Strings': 1, 'Gleeman': 1}, tags={'Dreamy': 1.5, 'Airy': 1.5, 'Melodic': 1.5, 'Smooth': 1.2, 'Lush': 1, 'Plugg': 1}, bad={'Gritty': 1.5, 'Eerie': 1, 'Heavy': 1.5}),
 dict(name='Young Thug', tag='Young_Thug', new=[('mallet', 3, dict(mood=MIX)), ('syn', 2, dict(mood=MIX, fxs=[F_echo, F_pump])), ('flute', 2, dict(mood=MIX)), ('ethnic', 1, dict(mood=MIX)), ('usyn', 1, dict(mood=MIX)), ('ubell', 1, dict(mood=MIX))],
      types={'Pluck': 1.5, 'Winds': 1.2, 'Lead': 1, 'Bell': 1, 'World': 1, 'Keys': .5}, fams={'Flute': 1.2, 'Ethnic': 1, 'Gleeman': 1}, tags={'Bouncy': 2, 'Plugg': 1.5, 'Glide': 1.2, 'Melodic': 1, 'Bright': .8, 'Wide': 1, 'Psychedelic': .8}, bad={'Eerie': 1, 'Haunted': 1, 'Heavy': 1}),
 dict(name='Juice WRLD', tag='Juice_WRLD', new=[('guitar', 3, dict(mood=DK, fxg=[F_gtr, F_space])), ('keys', 3, dict(kpool='piano', mood=DK, fxk=[F_echo, F_dark])), ('ubell', 1, dict(mood=DK)), ('strings', 2, dict(mood=DK, sust=.5))],
      types={'Guitar': 2, 'Keys': 1.5, 'Bell': 1, 'Strings': 1, 'Pad': .8}, fams={'Guitar': 2, 'Yamaha': 1.2, 'Strings': 1}, tags={'Sad': 2, 'Melodic': 2, 'Dark': 1, 'Dreamy': 1, 'Ballad': 1.5, 'Organic': 1, 'Cry': 1}, bad={'Plugg': 1.5, 'Funky': 1}),
 dict(name='Lil Durk', tag='Lil_Durk', new=[('keys', 3, dict(kpool='piano', mood=DK, fxk=[F_dark, F_clean])), ('guitar', 2, dict(mood=DK)), ('strings', 3, dict(mood=DK, sust=.4)), ('ubell', 1, dict(mood=DK)), ('choir', 1)],
      types={'Keys': 2, 'Strings': 1.5, 'Guitar': 1.5, 'Pad': .8, 'Bell': .8}, fams={'Yamaha': 1.5, 'Strings': 1.2, 'Guitar': 1.2}, tags={'Dark': 1.5, 'Sad': 1.5, 'Cinematic': 1.2, 'Melodic': 1.2, 'Haunted': .8, 'Trap': 1}, bad={'Bright': 1.5, 'Plugg': 1}),
 dict(name='NBA YoungBoy', tag='NBA_YoungBoy', new=[('guitar', 4, dict(mood=DK, fxg=[F_gtr, F_echo])), ('keys', 2, dict(kpool='piano', mood=DK)), ('strings', 1, dict(mood=DK, sust=.5)), ('flute', 1, dict(mood=DK)), ('rain', 1)],
      types={'Guitar': 2.5, 'Keys': 1.2, 'Strings': .8, 'Winds': .8}, fams={'Guitar': 2.5, 'Yamaha': 1}, tags={'Melodic': 1.5, 'Sad': 1.5, 'Organic': 1.5, 'Picked': 1.5, 'Dark': 1, 'Cry': 1}, bad={'Plugg': 1.5, 'Shimmer': 1}),
 dict(name='A$AP Rocky', tag='ASAP_Rocky', new=[('vinylkeys', 2), ('ethnic', 1, dict(mood=WM)), ('flute', 2, dict(mood=WM, fxf=[F_space])), ('rain', 2), ('choir', 1), ('guitar', 1, dict(mood=WM, fxg=[F_space])), ('mallet', 1, dict(mood=WM, fxm=[F_space]))],
      types={'Pad': 1.5, 'Keys': 1.2, 'Atmos': 1.2, 'Winds': 1, 'Guitar': .8, 'World': .8}, fams={'Rhodes': 1.2, 'Gleeman': 1.2, 'Flute': 1, 'Juno': 1}, tags={'Dreamy': 2, 'Psychedelic': 1.5, 'Lush': 1.5, 'Vintage': 1, 'Ambient': 1, 'Warm': 1, 'Shimmer': 1}, bad={'Gritty': 1, 'Hard': 1.5}),
 dict(name='Central Cee', tag='Central_Cee', new=[('guitar', 3, dict(mood=DK, fxg=[F_gtr, F_echo])), ('strings', 3, dict(mood=DK, sust=0)), ('mallet', 1, dict(mood=DK)), ('ubell', 1, dict(mood=DK)), ('keys', 1, dict(kpool='piano', mood=DK)), ('ethnic', 1, dict(mood=DK))],
      types={'Guitar': 2, 'Strings': 1.5, 'Pluck': 1.2, 'Bell': 1, 'Keys': .8, 'World': .6}, fams={'Guitar': 2, 'Strings': 1.5, 'Ethnic': .8}, tags={'Picked': 1.5, 'Sad': 1.2, 'Melodic': 1.5, 'Dark': 1.2, 'Organic': 1.2, 'Cinematic': .8}, bad={'Plugg': 1, 'Psychedelic': 1, 'Lush': .5}),
]

# ---------------------------------------------------------------- 1. new presets
OLD = list(OUT)
GEN = []
for art in ARTISTS:
    for item in art['new']:
        kind, n = item[0], item[1]; opts = dict(mood=item[2].get('mood', MIX) if len(item) > 2 else MIX); opts.update(item[2] if len(item) > 2 else {})
        for _ in range(n):
            p = KINDS[kind](opts)
            p['tags'] = (p['tags'] + ' ' + art['tag']).strip(); p['artists'] = [art['tag']]; p['name'] = f'v35_{len(GEN):03d}'
            GEN.append(p)
print('v35 new presets:', len(GEN), 'from', len({q['A'] for q in GEN}), 'distinct A sounds')

# ---------------------------------------------------------------- 2. old presets scored per artist
BYS = {S(e): e for e in ALL}
def feats(p):
    a = BYS.get(p['A'], {}); b = BYS.get(p['B'], {})
    return set(p['tags'].split()), p['type'], a.get('fam', ''), a
def aff(art, p):
    tg, ty, fam, a = feats(p)
    s = art['types'].get(ty, 0) + art['fams'].get(fam, 0) + sum(art['tags'].get(t, 0) for t in tg) - sum(art['bad'].get(t, 0) for t in tg)
    return s + RA.uniform(0, .35)

for p in OLD: p['artists'] = []
PICK = {}
need = {a['tag']: 21 - sum(it[1] for it in a['new']) for a in ARTISTS}      # old presets per artist so that every artist lands near 21
need = {k: max(8, min(14, v)) for k, v in need.items()}
taken = collections.Counter()
used_A = collections.Counter(q['A'] for q in GEN)
for rnd in range(14):
    for art in ARTISTS:
        tag = art['tag']
        if len(PICK.setdefault(tag, [])) >= need[tag]: continue
        best, bs = None, -9
        for p in OLD:
            if taken[p['name']] >= 2 or tag in p['artists']: continue
            if any(q['A'] == p['A'] for q in PICK[tag]): continue                   # one preset per source sound inside an artist
            if used_A[p['A']] >= 2: continue
            s = aff(art, p) - .6 * taken[p['name']]
            if s > bs: best, bs = p, s
        if best is None: continue
        best['artists'].append(tag); taken[best['name']] += 1; used_A[best['A']] += 1; PICK[tag].append(best)

# ---------------------------------------------------------------- 3. final selection (~600): artist presets + best of the rest, no near duplicates, little experimental
TARGET = 600
final = []
seen = set()
def add(p):
    k = p['name'] + '|' + p['A'] + '|' + p['B']
    if k in seen: return
    seen.add(k); final.append(p)
for p in GEN: add(p)
for p in OLD:
    if p['artists']: add(p)
rest = [p for p in OLD if not p['artists']]
EXP = {'Gritty', 'Special', 'Experimental', 'FX', 'Transition'}
cntA = collections.Counter(p['A'] for p in final); cntT = collections.Counter(p['type'] for p in final)
TYPE_CAP = {'Keys': 120, 'Pad': 70, 'Strings': 36, 'Choir': 20, 'Brass': 30, 'Guitar': 48, 'Winds': 36, 'World': 24, 'Pluck': 48, 'Bell': 42, 'Lead': 30, 'Bass': 30, 'Atmos': 34, 'FX': 12}
def rest_score(p):
    tg = set(p['tags'].split()); s = RA.uniform(0, .6)
    s -= .9 * len(tg & EXP)
    s -= 1.2 * cntA[p['A']] + .8 * cntA[p['B']] * (p['B'] != p['A'])
    s -= max(0, cntT[p['type']] - TYPE_CAP.get(p['type'], 40)) * .35
    return s
while len(final) < TARGET and rest:
    rest.sort(key=rest_score, reverse=True)
    p = rest.pop(0)
    add(p); cntA[p['A']] += 1; cntT[p['type']] += 1
OUT[:] = final
print('v35 selection:', len(OUT), 'presets;', dict(collections.Counter(p['type'] for p in OUT)), '| per artist:', {a['tag']: sum(1 for p in OUT if a['tag'] in p.get('artists', [])) for a in ARTISTS})
for p in OUT:
    for tg in p.get('artists', []):
        if tg not in p['tags'].split(): p['tags'] = (p['tags'] + ' ' + tg).strip()[:200]
    p.pop('artists', None)
