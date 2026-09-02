#!/usr/bin/env python3
"""Annotated disassembly of a game-text function range.
Usage: fdis.py <start_hex> [<end_hex>]
Marks relocated longwords with their segment (T=text, D=data, B=bss) and target.
"""
import json, struct, subprocess, sys

TEXT_LEN = 116570
DATA_LEN = 10810
DATA_BASE = TEXT_LEN            # game-image offset of data
BSS_BASE = TEXT_LEN + DATA_LEN  # 0x1f194

def seg(v):
    if v < TEXT_LEN: return 'T'
    if v < BSS_BASE: return 'D'
    return 'B'

def main():
    start = int(sys.argv[1], 16)
    if len(sys.argv) > 2:
        end = int(sys.argv[2], 16)
    else:
        bounds = json.load(open('funcs.json'))
        end = next((b for a, b in bounds if a == start), start + 0x100)
    relocs = set(json.load(open('relocs.json')))
    text = open('text.bin', 'rb').read()
    out = subprocess.run(['m68k-elf-objdump', '-D', '-b', 'binary', '-m',
                          'm68k:68000', f'--start-address={start:#x}',
                          f'--stop-address={end:#x}', 'text.bin'],
                         capture_output=True, text=True).stdout
    for line in out.splitlines():
        p = line.split(':', 1)
        try:
            addr = int(p[0].strip(), 16)
        except (ValueError, IndexError):
            continue
        ann = []
        # which relocated longs start within this instruction? scan addr..addr+10
        for o in range(addr, min(addr + 10, end), 2):
            if o in relocs:
                v = struct.unpack('>L', text[o:o+4])[0]
                ann.append(f'{seg(v)}:{v:#x}')
        print(line + ('   ; ' + ' '.join(ann) if ann else ''))

main()
