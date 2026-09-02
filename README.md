# MIDI Maze — byte-exact source reconstruction

Reconstructed C and assembler source for **MIDI Maze** (Hybrid Arts, 1987,
Atari ST), together with the period toolchain needed to build it.

Rebuilding from this source with Alcyon C reproduces the shipped executable
**byte for byte**:

```
132496 bytes   sha256 77d321b2a3cf6161cea6c5bcebf58776e46dece1577de5d302fe1a803ce6fd19
```

## Layout

    work/            the reconstruction — see work/README.md for the details
      src/          12 C modules + 2 assembler modules + the game headers
      include/      Atari Developer Kit system headers, verbatim
      lib/          read-only link inputs (LINK68, RELMOD, APSTART, the
                    AESBIND/VDIBIND/GEMLIB/LIBF libraries)
      ntools/src/   the Alcyon cross-toolchain sources, patched to build
                    natively on macOS and to restore 1986 code generation
      *.md          how the toolchain was identified and how the binary maps
                    back to source
      *.py *.sh     the verification harness

    MIDIMAZE.PRG     the original executable — the reference every check
                     compares against
    MIDIMAZE.D8A     sampled sound data
    MAZES/           maze files

## Building

```bash
cd work && ./ntools/build.sh && ./link68.sh && cmp build/MM.PRG ../MIDIMAZE.PRG
```

`./verify_all.sh` checks each module's code bytes against the original
independently; `python3 linkcheck.py` catches cross-module symbol errors that
per-module verification cannot see.

## Notes

The shipped executable is a cracked release: the RMP 1.00 fuzzy-bit floppy
protection at `0x1c016` has its entry replaced by `st d0 / rts`. That is
reproduced as it ships (see `work/src/COPYPROT.S`), along with several original
bugs, because the goal is the exact binary rather than a corrected game.

Private repository — it contains the original game and Atari Developer Kit
files for reference only.
