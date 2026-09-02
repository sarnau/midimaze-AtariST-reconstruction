#!/usr/bin/env python3
"""Cross-module consistency check.

Per-function verification masks relocations, so a call to a MISSPELLED external
still verifies byte-exact — but the link would fail with an unresolved symbol.
This catches that class of error, plus 7-char external collisions.

Usage: ./linkcheck.py
"""
import os, re, sys, collections

os.chdir(os.path.dirname(os.path.abspath(__file__)))

# Library / OS entry points we deliberately do not define ourselves.
KNOWN_EXTERNAL = set('''
bios xbios gemdos appl_init appl_exit form_alert form_do form_dial form_center
graf_handle graf_mouse v_opnvwk v_clrwk v_clsvwk objc_draw evnt_multi
fsel_input menu_bar menu_tnormal rsrc_obfix wind_create wind_open wind_close
wind_delete wind_get wind_update vro_cpyfm lmul
'''.split())

defs = {}          # name -> file that defines it
asm_undef = {}     # .globl'd in a .S but never defined there
calls = collections.defaultdict(set)   # name -> files that call it

DEF = re.compile(r'^([A-Za-z_]\w*)\s*\(')          # K&R definition at col 0
CALL = re.compile(r'\b([A-Za-z_]\w*)\s*\(')

# assembler modules export symbols via .globl _name
for fn in sorted(os.listdir('src')):
    if not fn.endswith('.S'):
        continue
    body = open(os.path.join('src', fn), encoding='utf-8',
                errors='replace').read()
    # A `.globl _x` is only a DECLARATION; the symbol is defined only if the
    # file also carries a label `_x:` (or `_x` on a .comm/.ds line).
    for m in re.finditer(r'^\s*\.globl\s+_(\w+)', body, re.M):
        n = m.group(1)
        if re.search(r'^_%s\s*:' % re.escape(n), body, re.M) or \
           re.search(r'^_%s\s*\.(?:ds|dc|comm)' % re.escape(n), body, re.M):
            defs[n] = fn
        else:
            asm_undef.setdefault(n, set()).add(fn)

for fn in sorted(os.listdir('src')):
    if not fn.endswith('.C'):
        continue
    path = os.path.join('src', fn)
    body = open(path, encoding='utf-8', errors='replace').read()
    body = re.sub(r'/\*.*?\*/', ' ', body, flags=re.S)      # strip comments
    # ...and string literals: the compiled-in GEM resource puts English text
    # like "Copyright (c) 1987" in the source, which otherwise reads as a call.
    body = re.sub(r'"(?:[^"\\\n]|\\.)*"', '""', body)
    for line in body.split('\n'):
        m = DEF.match(line)
        if m and not line.rstrip().endswith(';'):
            name = m.group(1)
            if name in ('if', 'while', 'for', 'switch', 'return', 'sizeof'):
                continue
            if name in defs:
                print(f'DUPLICATE DEFINITION {name}: {defs[name]} and {fn}')
            defs[name] = fn
    # global VARIABLE definitions also provide symbols (skip `extern` ones).
    # K&R parameter declarations also sit at column 0, between a function
    # header and its '{', so skip those or they look like file-scope globals.
    in_krparams = False
    for line in body.split('\n'):
        if DEF.match(line) and not line.rstrip().endswith(';'):
            in_krparams = True
            continue
        if in_krparams:
            if line.startswith('{'):
                in_krparams = False
            continue
        if line.startswith('extern'):
            continue
        m = re.match(r'^(?:unsigned\s+)?(?:struct\s+\w+|int|char|long|short)'
                     r'\s+([\w\s\*,\[\]]+);', line)
        if m:
            for part in m.group(1).split(','):
                nm = re.sub(r'[\*\[\]].*$', '', part).strip()
                if nm:
                    defs.setdefault(nm, fn)
    for m in CALL.finditer(body):
        n = m.group(1)
        if n in ('if','while','for','switch','return','sizeof','struct','int',
                 'char','long','unsigned','short','void','register','defined'):
            continue
        calls[n].add(fn)

# all-caps names are #define constants/macros, not functions
for n, fs in sorted(asm_undef.items()):
    if n not in defs:
        print(f'ASM DECLARES BUT NOTHING DEFINES: {n}  (.globl in '
              f'{" ".join(sorted(fs))})')
print()
missing = {n: f for n, f in calls.items()
           if n not in defs and n not in KNOWN_EXTERNAL and not n.isupper()}
print(f'{len(defs)} definitions, {len(calls)} distinct called names\n')
if missing:
    print('UNRESOLVED (called but never defined; the link would fail):')
    for n in sorted(missing):
        print(f'  {n:12s} called from {" ".join(sorted(missing[n]))[:90]}')
else:
    print('no unresolved symbols')

# Global-variable name splits: agents record the ANSI name in a trailing
# comment, e.g.  int scortab[16];   /* score_table */
# Two files giving the SAME ansi name DIFFERENT short names would become two
# separate symbols at link time. linkcheck's call-graph pass cannot see this
# (globals are never "called"), so check the comments.
DECL = re.compile(
    r'^(?:extern\s+)?(?:unsigned\s+)?'
    r'(?:struct\s+\w+|int|char|long|short)\s+\*?(\w+)\s*(?:\[[^\]]*\])?\s*;'
    r'\s*/\*\s*([A-Za-z_]\w*)')
ansi = collections.defaultdict(set)
for fn in sorted(os.listdir('src')):
    if not fn.endswith('.C'):
        continue
    for line in open(os.path.join('src', fn), encoding='utf-8',
                     errors='replace'):
        m = DECL.match(line)
        if m:
            ansi[m.group(2)].add((m.group(1), fn))
split = {a: v for a, v in ansi.items() if len({n for n, _ in v}) > 1}
print()
if split:
    print('GLOBAL NAME SPLITS (same ANSI global, different short names ->')
    print('two distinct symbols at link time):')
    for a, v in sorted(split.items()):
        shorts = collections.defaultdict(list)
        for n, f in v:
            shorts[n].append(f)
        print(f'  {a}:')
        for n, fs in sorted(shorts.items()):
            print(f'      {n:10s} in {" ".join(sorted(fs))}')
else:
    print('no global name splits detected')

# 7-char external collisions across all defined names
g = collections.defaultdict(list)
for n in defs:
    g[n[:7]].append(n)
bad = {k: v for k, v in g.items() if len(v) > 1}
print()
if bad:
    print('7-CHAR COLLISIONS among definitions (as68 would silently merge these):')
    for k, v in sorted(bad.items()):
        print(f'  {k!r}: {v}')
else:
    print('no 7-char collisions among definitions')
sys.exit(1 if (missing or bad or split) else 0)
