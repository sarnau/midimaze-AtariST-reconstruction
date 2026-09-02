#!/usr/bin/env python3
"""Dump the symbol table of the built DRI/CP-M-68K objects.

Authoritative answer to "who defines what": far more reliable than parsing
K&R C.  Classifies each module's symbols into text (functions), data and bss
(variables), and lists the externals it references.

Usage: ./symdump.py            -> per-module summary
       ./symdump.py --owners   -> variable -> owning module, + who references it
       ./symdump.py --sizes    -> M1.H declared bounds vs bss actually reserved
"""
import os, struct, sys, collections

os.chdir(os.path.dirname(os.path.abspath(__file__)))

DEFINED, EQUATED, GLOBAL, EQREG, EXTREF, DATA, TEXT, BSS = (
    0x8000, 0x4000, 0x2000, 0x1000, 0x0800, 0x0400, 0x0200, 0x0100)


def syms(path):
    d = open(path, 'rb').read()
    magic, tlen, dlen, blen, slen = struct.unpack('>HLLLL', d[:18])
    off = 28 + tlen + dlen
    out = []
    for i in range(slen // 14):
        e = d[off + i * 14: off + i * 14 + 14]
        name = e[:8].rstrip(b'\0 ').decode('latin1')
        flags, value = struct.unpack('>HL', e[8:14])
        out.append((name, flags, value))
    return out


mods = sorted(n for n in os.listdir('build/obj')
              if os.path.exists(f'build/obj/{n}/M.O'))

defines = {}                                  # name -> (module, seg)
refs = collections.defaultdict(set)           # name -> modules referencing it
permod = collections.defaultdict(lambda: collections.defaultdict(list))

for m in mods:
    for name, flags, value in syms(f'build/obj/{m}/M.O'):
        if not (flags & GLOBAL):
            continue
        if flags & EXTREF:
            refs[name].add(m)
            continue
        if not (flags & DEFINED):
            continue
        seg = ('text' if flags & TEXT else 'data' if flags & DATA else
               'bss' if flags & BSS else 'abs')
        defines[name] = (m, seg)
        permod[m][seg].append((name, value))

if not ({'--owners', '--sizes'} & set(sys.argv)):
    print(f'{"module":10s} {"text":>5s} {"data":>5s} {"bss":>5s}   externals')
    for m in mods:
        ext = sorted(n for n in refs if m in refs[n])
        print(f'{m:10s} {len(permod[m]["text"]):5d} {len(permod[m]["data"]):5d}'
              f' {len(permod[m]["bss"]):5d}   {len(ext)}')
    sys.exit()

if '--owners' in sys.argv:
    print('== variables (data/bss) by owning module ==')
for m in (mods if '--owners' in sys.argv else []):
    vs = sorted(permod[m]['data'] + permod[m]['bss'])
    shared = [(n, v) for n, v in vs if refs.get(n)]
    if not vs:
        continue
    print(f'\n-- {m}: {len(vs)} variables, {len(shared)} referenced elsewhere')
    for n, v in sorted(shared, key=lambda x: x[1]):
        who = ' '.join(sorted(refs[n]))
        seg = 'data' if (n, v) in permod[m]['data'] else 'bss'
        print(f'   {n:9s} {seg} 0x{v:06x}  <- {who}')

if '--owners' in sys.argv:
    print('\n== referenced but not defined by any of our modules (library/asm) ==')
    print('  ' + ' '.join(sorted(n for n in refs if n not in defines)))


# --- `--sizes`: does each M1.H declaration fit the storage M1.C reserves? ----
if '--sizes' in sys.argv:
    import re
    SZ = {'char': 1, 'int': 2, 'short': 2, 'long': 4}
    TYPES = {'OBJECT': 24, 'TEDINFO': 28, 'FDB': 20, 'MFORM': 74,
             'OBJECT_TABLE': 6, 'PLAYER_DATA': 132}
    CONST = {'PLAYER_MAX_COUNT': 16}

    def declared(decl):
        m = re.match(r'extern\s+(?:struct\s+(\w+)|(\w+))\s+(.*);', decl.strip())
        if not m:
            return None
        tag, base, rest = m.groups()
        elem = (4 if rest.lstrip().startswith('*')
                else TYPES.get(tag or base, SZ.get(base)))
        if elem is None:
            return None
        n = 1
        for d in re.findall(r'\[([^\]]*)\]', rest):
            d = d.strip()
            if not d:
                return None
            n *= CONST.get(d, int(d) if d.isdigit() else 0)
        return elem * n

    real = {}
    d = open('build/obj/M1/M.O', 'rb').read()
    _, t, dl, b, sl = struct.unpack('>HLLLL', d[:18])
    off = 28 + t + dl
    for i in range(sl // 14):
        e = d[off + i * 14: off + i * 14 + 14]
        f, v = struct.unpack('>HL', e[8:14])
        if f & EXTREF and v:
            real[e[:8].rstrip(b'\0 ').decode('latin1').lstrip('_')] = v

    bad = tot = 0
    for line in open('src/M1.H'):
        if not line.startswith('extern'):
            continue
        code = line.split(';')[0] + ';'
        nm = re.findall(r'(\w+)\s*(?:\[[^\]]*\])*\s*;', code)[-1]
        want = declared(code)
        if nm not in real or want is None:
            continue
        tot += 1
        if want != real[nm]:
            bad += 1
            flag = 'OVERRUNS' if want > real[nm] else 'padded  '
            print(f'  {flag} {nm:9s} header {want:6d} B, M1.C reserves '
                  f'{real[nm]:6d} B')
    print(f'{tot} declarations checked, {bad} differ '
          f'(see src/BSS.NOTES -- these are original-binary quirks)')
