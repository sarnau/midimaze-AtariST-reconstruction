#!/usr/bin/env python3
"""How close is our bss layout to the original's?

Compares build/MM.PRG against MIDIMAZE_ORIG.PRG and reports, for every relocation,
whether the stored address matches. Since text and data are already byte-exact
outside relocations, this number IS the remaining distance to a byte-identical
file.

Usage: ./bsscheck.py          (after ./link68.sh)
"""
import struct, sys, os

os.chdir(os.path.dirname(os.path.abspath(__file__)))


def load(p):
    d = open(p, 'rb').read()
    t, da, b, s = struct.unpack('>LLLL', d[2:18])
    img = d[28:28 + t + da]
    rel = d[28 + t + da + s:]
    off = struct.unpack('>L', rel[:4])[0]
    R = []
    if off or rel[:4] != b'\0\0\0\0':
        R.append(off)
        i = 4
        while i < len(rel):
            bb = rel[i]; i += 1
            if bb == 0:
                break
            if bb == 1:
                off += 254
            else:
                off += bb; R.append(off)
    return d, img, R, (t, da, b)


# Guard against reporting a STALE result: bsscheck compares the last LINKED
# binary, so if any source is newer than build/MM.PRG the numbers are meaningless.
import glob, time
if not os.path.exists('build/MM.PRG'):
    sys.exit('build/MM.PRG does not exist - run ./link68.sh first')
lt = os.path.getmtime('build/MM.PRG')
newer = [f for f in glob.glob('src/*.C') + glob.glob('src/*.S')
         if os.path.getmtime(f) > lt]
if newer:
    print(f'!! STALE: {len(newer)} source file(s) are newer than build/MM.PRG '
          f'(e.g. {", ".join(os.path.basename(f) for f in newer[:3])}).')
    print('!! Re-run ./link68.sh - the numbers below describe the OLD link.\n')

ad, ai, ar, ah = load('build/MM.PRG')
gd, gi, gr, gh = load('MIDIMAZE_ORIG.PRG')

print(f'ours: text={ah[0]} data={ah[1]} bss={ah[2]}')
print(f'game: text={gh[0]} data={gh[1]} bss={gh[2]}  '
      f'(bss delta {gh[2]-ah[2]:+d})')

common = sorted(set(ar) & set(gr))
same = bad = 0
badvals = {}
for r in common:
    a = struct.unpack('>L', ai[r:r + 4])[0]
    g = struct.unpack('>L', gi[r:r + 4])[0]
    if a == g:
        same += 1
    else:
        bad += 1
        badvals.setdefault((a, g), 0)
        badvals[(a, g)] += 1

print(f'relocations: ours={len(ar)} game={len(gr)} common={len(common)}')
print(f'  MATCHING address values : {same}')
print(f'  wrong address values    : {bad}')
print(f'  distinct wrong (our->game) pairs: {len(badvals)}')
whole = sum(1 for i in range(min(len(ad), len(gd))) if ad[i] != gd[i])
print(f'WHOLE-FILE differing bytes: {whole} '
      f'(file sizes {len(ad)} vs {len(gd)})')
if whole == 0:
    print('*** BYTE-IDENTICAL ***')
sys.exit(0 if whole == 0 else 1)
