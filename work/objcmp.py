#!/usr/bin/env python3
"""Compare a CP/M-68K .O file's text against a region of the game text.

Reloc types (one reloc word per text word):
  0=absolute data, 1=data-seg, 2=text-seg, 3=bss-seg, 4=undef external,
  5=longword flag (next word carries type for the 32-bit value), 6=pcrel ext,
  7=instruction.
Words carrying relocated values (types 1,2,3,4,6 and the pair flagged by 5)
are masked in BOTH buffers before comparison.
"""
import struct, sys

def load_obj(path):
    d = open(path, 'rb').read()
    magic, tlen, dlen, blen, slen = struct.unpack('>HLLLL', d[:18])
    assert magic == 0x601a, hex(magic)
    text = d[28:28+tlen]
    off = 28 + tlen + dlen + slen
    reloc = d[off:off+tlen+dlen]
    return text, reloc[:tlen]


def load_obj_data(path):
    """Return (data segment, its reloc words) for a CP/M-68K object."""
    d = open(path, 'rb').read()
    magic, tlen, dlen, blen, slen = struct.unpack('>HLLLL', d[:18])
    assert magic == 0x601a, hex(magic)
    data = d[28+tlen:28+tlen+dlen]
    off = 28 + tlen + dlen + slen
    reloc = d[off:off+tlen+dlen]
    return data, reloc[tlen:tlen+dlen]

def mask_from_reloc(reloc):
    n = len(reloc)//2
    mask = bytearray(n*2)  # 0xff where masked
    i = 0
    while i < n:
        t = struct.unpack('>H', reloc[i*2:i*2+2])[0] & 7
        if t == 5:
            mask[i*2:i*2+4] = b'\xff\xff\xff\xff'
            i += 2
            continue
        if t in (1, 2, 3, 4, 6):
            mask[i*2:i*2+2] = b'\xff\xff'
        i += 1
    return bytes(mask)

def compare(obj_path, game_text_path, game_off, verbose=True):
    text, reloc = load_obj(obj_path)
    mask = mask_from_reloc(reloc)
    game = open(game_text_path, 'rb').read()
    ref = game[game_off:game_off+len(text)]
    diffs = []
    for i in range(len(text)):
        if i < len(mask) and mask[i]:
            continue
        if i >= len(ref) or text[i] != ref[i]:
            diffs.append(i)
    if verbose:
        print(f'{obj_path}: text {len(text)} bytes vs game @{game_off:#x}: '
              f'{len(diffs)} diff bytes')
        # group diffs
        groups = []
        for i in diffs:
            if groups and i - groups[-1][1] <= 2:
                groups[-1][1] = i
            else:
                groups.append([i, i])
        for a, b in groups[:30]:
            print(f'  @{a:#06x} mine={text[a:b+1].hex()} game={ref[a:b+1].hex()}')
    return len(diffs), len(text)

def compare_data(obj_path, game_data_path, game_off, verbose=True):
    """Diff an object's DATA segment against the game data segment.
    game_off is an absolute image address (>= 0x1c75a); it is converted to an
    offset into data.bin. Relocated longwords are masked in both buffers."""
    TEXT_LEN = 116570
    data, reloc = load_obj_data(obj_path)
    mask = mask_from_reloc(reloc)
    game = open(game_data_path, 'rb').read()
    base = game_off - TEXT_LEN if game_off >= TEXT_LEN else game_off
    ref = game[base:base+len(data)]
    diffs = [i for i in range(len(data))
             if not (i < len(mask) and mask[i])
             and (i >= len(ref) or data[i] != ref[i])]
    if verbose:
        print(f'{obj_path}: data {len(data)} bytes vs game @{game_off:#x}: '
              f'{len(diffs)} diff bytes')
        groups = []
        for i in diffs:
            if groups and i - groups[-1][1] <= 2:
                groups[-1][1] = i
            else:
                groups.append([i, i])
        for a, b in groups[:30]:
            print(f'  @{a:#06x} mine={data[a:b+1].hex()} game={ref[a:b+1].hex()}')
    return len(diffs), len(data)


if __name__ == '__main__':
    import os
    d = os.path.dirname(os.path.abspath(__file__))
    args = [a for a in sys.argv[1:] if a != '--data']
    obj, off = args[0], int(args[1], 16)
    if '--data' in sys.argv:
        compare_data(obj, os.path.join(d, 'data.bin'), off)
    else:
        compare(obj, os.path.join(d, 'text.bin'), off)
