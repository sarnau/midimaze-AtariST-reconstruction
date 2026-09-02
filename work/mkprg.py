#!/usr/bin/env python3
"""Wrap a flat position-independent binary (from m68k-elf-as/objcopy) as an
Atari ST PRG with no relocations."""
import struct, sys

flat, out = sys.argv[1], sys.argv[2]
code = open(flat, 'rb').read()
if len(code) & 1:
    code += b'\0'
hdr = struct.pack('>HLLLLLLH', 0x601a, len(code), 0, 0, 0, 0, 0, 0)
open(out, 'wb').write(hdr + code + b'\0\0\0\0')  # empty reloc table
print(f'{out}: text={len(code)}')
