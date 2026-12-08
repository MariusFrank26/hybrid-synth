#!/usr/bin/env python3
"""Sorts a flat folder of WAVs into category sub-folders (Brass, Guitar, Flute, ...).
usage: python3 sort_sounds.py <sounds-folder> [--go]      (without --go it only prints what it would do)"""
import os, re, sys, shutil, collections

def folder_for(stem):
    s = stem.lower()
    if s.startswith('rio - '):
        return 'Keys' if re.search(r'rhodes|wurlitzer|yamaha', s) else 'Synth'
    if re.search(r'\s\d+\s[a-g][b#]?m?$', s): return 'Loops'            # "Los Santos 129 C", "Alderney 85 Dm"
    if s.startswith('ethnic'): return 'Ethnic'
    if s.startswith('doza'):
        return 'Flute' if re.search(r'flute|recorder', s) else ('Woodwinds' if 'clarinet' in s else 'Guitar')
    if s.startswith('bguitar'): return 'Bass'                         # bass guitar (roots C2/C3)
    if 'guitar' in s: return 'Guitar'
    if re.search(r'flute|piccolo|ocarina|whistle', s): return 'Flute'
    if re.search(r'brass|trumpet|trombone|horn|tuba', s): return 'Brass'
    if re.search(r'clarinet|oboe', s): return 'Woodwinds'
    if s.startswith('bass string'): return 'Bass'
    if re.search(r'cello|violin|viola|contrabass|^string|harp', s): return 'Strings'
    return None

if __name__ == '__main__':
    root = sys.argv[1]; go = '--go' in sys.argv
    cnt = collections.Counter(); unk = []
    for f in sorted(os.listdir(root)):
        if not f.lower().endswith('.wav') or not os.path.isfile(os.path.join(root, f)): continue
        d = folder_for(f[:-4])
        if d is None: unk.append(f); continue
        cnt[d] += 1
        if go:
            os.makedirs(os.path.join(root, d), exist_ok=True)
            shutil.move(os.path.join(root, f), os.path.join(root, d, f))
    print(dict(cnt), 'unsorted:', unk)
