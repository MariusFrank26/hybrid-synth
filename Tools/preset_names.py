"""v33 naming pass: names say what a preset is and does, built from its own data.

    [character] [character] [source] [role]  (+ layer B)
    e.g.  Lush Dark Piano Keys + Choir,   Slow Swell Synthex Pad,   Gliding Gleeman Lead

character : tags first (Swell, Gritty, Lofi, Shimmer ...), then what the chain really does (Tremolo, Grainy, Tape, Dusty, Echoing ...), tone last (Warm, Dark, Bright)
source    : the instrument family of sample A
role      : from the type and its tags (Keys, Pad, Pluck, Stab, Lead, Sub Bass, Riser ...)
layer B   : only when it is a different instrument or a named accent
Collisions escalate to other character words, then to a number.
"""
import re, os

FAM = {'Rhodes': 'Rhodes', 'Wurli': 'Wurli', 'Yamaha': 'Piano', 'Synergy': 'Synergy', 'Gleeman': 'Gleeman', 'OB8': 'OB8', 'Juno': 'Juno',
       'Synthex': 'Synthex', 'Flute': 'Flute', 'Brass': 'Brass', 'Guitar': 'Guitar', 'Strings': 'Strings', 'Bass': 'Bass',
       'Ethnic': 'World', 'Woodwinds': 'Wood Winds'}
ACCENT = {'choir': 'Choir', 'choral': 'Choir', 'ahhh': 'Voice', 'woah': 'Voice', 'xylo': 'Xylo', 'echo': 'Echo', 'delay': 'Delay', 'water': 'Water',
          'chimes': 'Chimes', 'organ': 'Organ', 'wood': 'Wood', 'ghost': 'Ghost', 'stab': 'Stab', 'vibra': 'Vibes', 'shak': 'Shaker', 'smoke': 'Smoke',
          'star': 'Stars', 'wet': 'Wash', 'bounce': 'Bounce', 'robots': 'Robots', 'unwind': 'Unwind', 'bing': 'Ping', 'scorpion': 'Sting', 'bermuda': 'Sonar'}
# tag -> character word, strongest first
CHAR = [('Swell', 'Slow Swell'), ('Stab', None), ('Plugg', 'Plugg'), ('Glide', 'Gliding'), ('Portamento', None), ('Evolving', 'Evolving'), ('Shimmer', 'Shimmering'),
        ('Haunted', 'Haunted'), ('Eerie', 'Eerie'), ('Psychedelic', 'Psychedelic'), ('Gritty', 'Gritty'), ('Lofi', 'Lofi'), ('Vintage', 'Vintage'),
        ('Cinematic', 'Cinematic'), ('Airy', 'Airy'), ('Icy', 'Icy'), ('Crisp', 'Crisp'), ('Sparkle', 'Sparkling'), ('Wide', 'Wide'), ('Ethereal', 'Ethereal'),
        ('Atmospheric', 'Atmospheric'), ('Dreamy', 'Dreamy'), ('Lush', 'Lush'), ('Smooth', 'Smooth'), ('Soulful', 'Soulful'), ('Sad', 'Sad'),
        ('Intimate', 'Intimate'), ('Organic', 'Organic'), ('Funky', 'Funky'), ('Punchy', 'Punchy'), ('Heavy', 'Heavy'), ('Hard', 'Hard'), ('Clean', 'Clean'),
        ('Cold', 'Cold'), ('Warm', 'Warm'), ('Dark', 'Dark'), ('Bright', 'Bright')]
TYPE_ROLE = {'Keys': 'Keys', 'Pad': 'Pad', 'Pluck': 'Pluck', 'Bell': 'Bells', 'Lead': 'Lead', 'Bass': 'Bass', 'Brass': 'Brass', 'Strings': 'Strings',
             'Winds': 'Winds', 'Guitar': 'Guitar', 'World': 'World', 'Choir': 'Choir', 'Atmos': 'Atmosphere', 'FX': 'FX'}


def _kv(spec):
    d = {}
    for part in spec.split(';'):
        k, _, v = part.partition('=')
        if k: d[k] = v
    return d


def _f(d, k, default=0.0):
    try: return float(re.sub(r'[a-zA-Zµ]+$', '', d.get(k, str(default))))
    except ValueError: return default


def _role(p, tg, a):
    t = p['type']
    if t == 'Keys': return 'Keys'
    if t == 'Pad': return 'Swell Pad' if 'Swell' in tg else 'Pad'
    if t == 'Atmos': return {'Drone': 'Drone', 'Texture': 'Texture', 'Swell': 'Swell'}.get(a.get('cat', ''), 'Atmosphere')
    if t == 'FX':
        return 'Riser' if 'Riser' in tg else 'Reverse Sweep' if 'Reverse' in tg else 'Transition' if 'Transition' in tg else 'FX Texture'
    if t == 'Lead': return 'Glide Lead' if ('Glide' in tg or 'Portamento' in tg) else 'Mono Lead' if 'Monoish' in tg else 'Lead'
    if t == 'Bass': return 'Sub Bass' if 'Sub' in tg else 'Slide Bass' if 'Slide' in tg else 'Bass'
    if t == 'Brass': return 'Brass Stab' if 'Stab' in tg else 'Brass Swell' if 'Swell' in tg else 'Brass'
    if t == 'Pluck': return 'Stab' if 'Stab' in tg else 'Pluck'
    return TYPE_ROLE.get(t, t)


def _chain_words(d):
    w = []
    if any(d.get(f'x{n}_type') == '10' and d.get(f'x{n}_on', '1') == '1' for n in range(1, 6)): w.append('Tremolo')
    if any(d.get(f'x{n}_type') == '1' and d.get(f'x{n}_on', '1') == '1' for n in range(1, 6)): w.append('Grainy')
    for n in range(1, 6):
        if d.get(f'x{n}_on') != '1': continue
        ty = int(_f(d, f'x{n}_type', -1)); k = [_f(d, f'x{n}_k{i}', .5) for i in range(1, 7)]
        if ty == 4 and k[3] > .25: w.append('Tape')
        elif ty == 5: w.append('Dusty')
        elif ty == 6 and k[0] < .8: w.append('Crushed')
        elif ty == 7 and k[0] > .55: w.append('Driven')
        elif ty == 0 and k[1] > .45: w.append('Echoing')
        elif ty == 16 and k[3] > .5: w.append('Echoing')
        elif ty == 13 and k[5] > .5: w.append('Spacious')
        elif ty == 2 and k[1] > .4: w.append('Pitch Echo')
        elif ty == 15: w.append('Stretched')
    return w


def rename(OUT, ALL, default_name):
    by_stem = {os.path.splitext(os.path.basename(e['file']))[0]: e for e in ALL}
    used, mapping = set(), {}
    # stable order: by type, then by the old name, so the same input always gives the same result
    for p in sorted(OUT, key=lambda p: (p['type'], p['name'])):
        d = _kv(p['spec']); tg = set(p['tags'].split())
        a = by_stem.get(p['A'], {}); b = by_stem.get(p['B'], {})
        role = _role(p, tg, a)
        src = FAM.get(a.get('fam', ''), '')
        if src and (src.lower() in role.lower() or (p['type'] == 'Guitar' and src == 'Guitar') or (p['type'] == 'Brass' and src == 'Brass')): src = ''
        if p['type'] in ('Winds',) and src in ('Flute', 'Wood Winds'): role, src = src, ''
        if p['type'] == 'World': src = ''
        # character words, strongest first (a word already carried by the role is dropped)
        chars = []
        for tag, word in CHAR:
            if tag in tg and word and word.lower() not in role.lower() and not (tag in ('Glide', 'Swell') and ('Glide' in role or 'Swell' in role)): chars.append(word)
        for w in _chain_words(d):
            if w not in chars and w.lower() not in role.lower(): chars.append(w)
        # last resort character: how sample A behaves (struck / plucked / swelling) and where it sits
        extra = {'Pluck': 'Plucked', 'Hit': 'Struck', 'Swell': 'Swelling', 'Texture': 'Textured', 'Noise': 'Noisy'}.get(a.get('cat', ''))
        if extra and extra.lower() not in role.lower() and extra not in chars: chars.append(extra)
        rt = a.get('root', 60) or 60
        reg = 'Low' if rt <= 45 else 'High' if rt >= 76 else ''
        if reg and reg not in chars: chars.append(reg)
        # layer B
        layer = ''
        bfam = FAM.get(b.get('fam', ''), '')
        morph = _f(d, 's_morph', 0)
        if 'Accent' in tg:
            key = re.sub(r'^accent[ _-]*', '', p['B'], flags=re.I).lower().split('_')[0].split(' ')[0]
            layer = ACCENT.get(key, '')
        elif bfam and bfam != FAM.get(a.get('fam', ''), '') and morph >= .2:
            layer = bfam
        def build(cs, with_layer=True, num=0):
            parts = cs + ([src] if src else []) + [role]
            s = ' '.join(parts)
            if with_layer and layer: s += ' + ' + layer
            if num: s += f' {num}'
            return s
        cands = []
        n = len(chars)
        combos = [chars[:2], chars[:1], chars[:3] if n >= 3 else chars[:2]]
        for i in range(n):
            for j in range(i + 1, n): combos.append([chars[i], chars[j]])
        for i in range(n): combos.append([chars[i]])
        combos.append([])
        for cs in combos:
            for wl in (True, False):
                nm = build(cs, wl)
                if len(nm) <= 28 and nm not in cands: cands.append(nm)
        if not cands: cands = [build([], False)]
        new = next((c for c in cands if c not in used), None)
        if new is None:
            i = 2
            while f'{cands[0]} {i}' in used: i += 1
            new = f'{cands[0]} {i}'
        used.add(new); mapping[p['name']] = new
    for p in OUT: p['name'] = mapping[p['name']]
    return mapping
