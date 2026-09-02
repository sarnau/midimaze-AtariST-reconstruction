#!/usr/bin/env python3
"""Predict LINK68's bss layout from the module objects -- no link needed.

LINK68 (DRI, Release 0.f) keeps every undefined/common symbol in a 32-bucket
CHAINED hash table (base 0x61e2 in LINK68.PRG, 8 bytes/bucket: [0]=tail,
[4]=head).  The hash, at 0x0fea, is

    h = (sum of the symbol's 8 name bytes) & 62      bucket = h >> 1

Chains are appended at the tail, i.e. they are in INSERTION order.  After every
object is read, allocbss (0x138e) walks bucket 0..31 and, for each chain entry
whose value (= common size) is non-zero, appends it to the root module's bss,
rounded up to an even size.  The bss therefore is

    [APSTART.O .bss] [each module's .bss section, in link order] [commons]

Usage: ./bsspredict.py [--target]      (--target also diffs against the game)
"""
import struct, sys, os

os.chdir(os.path.dirname(os.path.abspath(__file__)))

TEXT_LEN, DATA_LEN = 116570, 10810
BSS_BASE = TEXT_LEN + DATA_LEN                  # 0x1f194
APSTART_BSS = 1028
LIB_BSS = 8 + 16                                # OSBIND/AESBIND 8 + VDIBIND 16
# commons contributed by the stock libraries; they are read AFTER every game
# object, so each lands at the END of its bucket's chain.
LIB_COMMONS = [('_c', 24), ('_global', 30), ('_control', 8), ('_int_in', 32),
               ('_int_out', 14), ('_ad_c', 4), ('_gl_apid', 2),
               ('_addr_in', 8), ('_addr_ou', 4)]


def bucket(name):
    p = (name.encode() + b'\0' * 8)[:8]
    return (sum(p) & 62) >> 1


def objsyms(path):
    d = open(path, 'rb').read()
    t, da, b, syl = struct.unpack('>LLLL', d[2:18])
    o = 28 + t + da
    out = []
    for i in range(syl // 14):
        e = d[o + i * 14:o + i * 14 + 14]
        nm = e[:8].rstrip(b'\0').decode('latin1')
        ty, val = struct.unpack('>HL', e[8:14])
        out.append((nm, ty, val))
    return (t, da, b), out


def link_order():
    mods = []
    for line in open('modules.txt'):
        line = line.strip()
        if not line or line.startswith('#'):
            continue
        n, off = line.split()[:2]
        mods.append((int(off, 16), n))
    mods.sort()
    names = [n for _, n in mods if n != 'ASM2'] + ['ASM2']   # ASM2 links last
    return names


def predict():
    order = link_order()
    sect = APSTART_BSS
    chains = {}                  # bucket -> [names in insertion order]
    size = {}
    for m in order:
        hdr, syms = objsyms(f'build/obj/{m}/M.O')
        sect += hdr[2]
        for nm, ty, val in syms:
            if ty == 0xa800 and val:
                b = bucket(nm)
                if nm not in size:
                    chains.setdefault(b, []).append(nm)
                size[nm] = max(size.get(nm, 0), val)
    for nm, sz in LIB_COMMONS:
        chains.setdefault(bucket(nm), []).append(nm)
        size[nm] = sz
    addr = BSS_BASE + sect + LIB_BSS
    out = []
    for b in range(32):
        for nm in chains.get(b, []):
            out.append((addr, nm, size[nm], b))
            addr += (size[nm] + 1) & ~1
    return out, BSS_BASE + sect + LIB_BSS, addr


def game_map():
    """name -> bss address in MIDIMAZE_ORIG.PRG, from the target table."""
    T = {}
    for line in open('bss_target.txt'):
        line = line.split('#')[0].split()
        if len(line) == 3:
            T[line[1]] = (int(line[0]), int(line[2]))
    return T


if __name__ == '__main__':
    layout, start, end = predict()
    print(f'commons start 0x{start:x} ({start}), bss end 0x{end:x}, '
          f'bss size {end - BSS_BASE} (game 191358)')
    if '--target' in sys.argv and os.path.exists('bss_target.txt'):
        T = game_map()
        bad = 0
        for a, nm, sz, b in layout:
            want = T.get(nm)
            if want is None:
                print(f'  ?? {nm} not in target'); bad += 1
            elif want[0] != a or want[1] != sz:
                print(f'  BAD {nm:10s} at {a} size {sz}, want {want}'); bad += 1
        print(f'{len(layout)} commons, {bad} wrong')
        sys.exit(1 if bad or end - BSS_BASE != 191358 else 0)
    for a, nm, sz, b in layout:
        print(f'  {a:7d} 0x{a:x} {nm:10s} {sz:7d}  bucket {b}')
