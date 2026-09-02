# How the binary is laid out, and how the build reproduces it

Reference notes on the shipped executable's structure: what fixes the order of
each segment, how the module boundaries were derived, and the two linker facts
that make the difference between a byte-exact result and a near miss.

The dated progress log that used to make up most of this file is in git
history; what remains is the part still worth reading.

Per-function verification (`vfunc.sh`) compares TEXT ONLY, with relocated words
masked. Two things it does NOT check, which must be right for a byte-identical
PRG:

## 1. Data-segment order

Each object's `.data` is concatenated in link order. Within one c168 module:
  - initialized globals emit at their DECLARATION position in the source file
  - switch jump tables emit immediately after their function's code
  - ALL string literals collect in one block at the END of the module
So the data layout tells us the declaration order and the module boundaries.

Observed layout of the first module (data 0x1c8b6..0x1cde6), which proves
functions 0x4a..0x3a10+ are ONE source file:

  0x1c8b6 pal1[16]        declared before... (used by f07ee, f0bf4)
  0x1c8d6 tab1c8d6[16]    (f0bf4)
  0x1c8f6 tab1c8f6[16]    (f0bf4)
  0x1c916 tab1c916[4]     (f0bf4, f324c)
  0x1c91e dirtab[8][7]    (f0516, f0596)
  0x1c98e sndtab1[98]     (f0a26)
  0x1ca52 sndtab2[9]      (f0a26)
  -- 0x1ca64 f0aba's switch table (auto, follows f0aba at text 0xaba) --
  0x1ca7c shape1[72]      (f0ba6)   declared AFTER f0aba in the file
  0x1cac4 shape2[24]      (f0ba6)
  0x1cadc tab1cadc[58]    (f0bf4)
  0x1cb16 tab1cb16[58]    (f0bf4)
  -- 0x1cb50 f282a's switch table (auto) --
  0x1cbe8 tab1cbe8[4][3]  (f2b70)
  0x1cc00 tab1cc00[15]    (f3148, f31da)
  0x1cc78 tab1cc78[5]     (f31da)
  0x1cc8c tab1cc8c[5]     (f31da)
  0x1cca2 v1cca2          (f3888)
  0x1cca4..0x1cde6  STRINGS, in first-use order:
      f01ea(dogame), f0480, f06a6 x2, f0bf4 x10, f3a10
Note the declaration order is NOT usage order (pal1 precedes dirtab though
f0516 runs before f07ee) — file-scope declarations simply sit above the code.

The strings block ending at 0x1cde6 and the next data (0x1cdf6, f147a8's table)
marks the END of module 1. So module 1 = text 0x4a .. (function before f147a8's
module). Continue this analysis per string-block to find all boundaries.

## 2. Link order

Devkit GEM link line (LINKAP.BAT):
  aln -o out.prg -u apstart <objs> vdibind aesbind osbind libf
Established link map (from work/libmap.py, byte-exact vs ATARI_DK libs):
  0x00000 APSTART.O
  0x0004a game C objects ... ending with PLOT.S's module at 0x1b4ce
  0x1b930 OSBIND.O
  0x1b950 GEMLIB:rta.o
  0x1b960 AESBIND members (header, ev_multi, fm_do, ... wn_updat) end 0x1be68
  0x1be68 VDIBIND members (vclrwk ... vdi.o)
  0x1bfc2 GEMLIB:lmul.o  end 0x1c016
  0x1c016 the SECOND game asm module -- it comes AFTER the
          libraries, so it is listed last on the link line.
Final step: link, then diff vs work/../MIDIMAZE.PRG.
NOTE: MIDIMAZE.PRG is NOT packed — it is a plain GEM executable (text 116570
starting with APSTART, data 10810, bss 191358, 5036 relocations, no packer
signature). An earlier note claiming it was "Arc's PFX 1.13P" packed was wrong
and has been corrected; there is NO repack step.

## Deriving module boundaries from the data segment (method)

`work/module_analysis.txt` (regenerate with the script in git history / below)
lists every data block, its size, whether it looks like a string block, and the
functions that reference it, in address order.

Rule: within one module the emitted order is
    [initialized globals, in declaration order]
    [switch jump tables, at their function's position]
    [ALL string literals, grouped, in first-use order]
So **a module boundary sits immediately after each string block**. A data block
belongs to the module that DECLARES it; other modules may reference it (that is
why a block's referencing-function list can span modules).

Boundaries derived so far (data block -> owning module's text range):
  M1  data 0x1c8b6..0x1cdf6 (ends with strings; CORRECTED from 0x1cde6 — the
      15-space erase string at 0x1cde6..0x1cdf6 belongs to M1)  -> text 0x0004a..~0x03bc2
      contains f01ea,f0480,f0516,f0596,f06a6,f07ee,f0a26,f0aba,f0ba6,f0bf4,
      f282a,f2b70,f3148,f31da,f324c,f3888,f3a10
  (modules with NO data at all cover ~0x3bc2..0x147a8 - these .c files have no
   initialized globals and no string literals)
  M2  data 0x1cdf6..0x1eba6 (ends with strings)  -> text ~0x147a8..~0x173b8
      f147a8, f14b6e, f156de, f1579e, f15eb8, f165c0, f1680e, f169d2
  M3  data 0x1ebb0..0x1ebd6 (ends with strings)  -> text ~0x173b8..~0x17d2c
  M4  data 0x1ebde..0x1ec1e (ends with strings)  -> text ~0x17d2c..~0x198ba
  M5+ data 0x1ecb6, 0x1efd6, 0x1efd8            -> text ~0x198ba..
      data 0x1efda..0x1f02a  = PLOT.S's tables (_planepat/_lmask/_rmask/_pixmask)
      data 0x1f108..0x1f194  = shared colour/plane pointer tables, LAST module
Finish this segmentation once every function verifies, then split the per-
function src/F*.C files into per-module .c files in text order, with the
initialized globals declared in the order above.

## Caveat: initialized char arrays look like string literals

`char name[] = "RSTEST.RSC";` is an INITIALIZED GLOBAL and emits at its
declaration position; `f("RSTEST.RSC")` is a STRING LITERAL and emits in the
module-end block. They are indistinguishable by content in the data segment
(e.g. 0x1e442 = a long table immediately followed by "RSTEST.RSC" mid-module,
while f147a8's actual literals sit later at 0x1e916).
So `derive_modules.py` produces CANDIDATE boundaries, not final ones.

## Phase-2 method (verify-driven, not derive-driven)

For each candidate module:
  1. concatenate the per-function src/F*.C files in text order into one .c,
     with the initialized globals declared in the data-segment order above;
  2. compile it and check BOTH:
       - text still matches (objcmp at the module's start address), and
       - the object's DATA segment matches the game's data at the expected
         offset (extend objcmp.py to diff the data segment as well);
  3. if data mismatches, move the boundary / reorder declarations and repeat.
This is self-checking, so a wrong candidate boundary simply fails to verify.

TODO: extend objcmp.py with a --data mode (parse the .O's data segment and its
reloc words, mask them, diff against the game data segment at an offset).

## BSS: how to find an under-declared array

bss size is not stored in the file but IS in the PRG header, so it must match.
Ours was 121204 vs the game's 191358. Method that found it: list every bss
address the game's relocations point at, sort, and look at the GAPS — a gap is
an array's extent.
  0x294ce .. 0x49f16 = 133704 bytes, with pointers into it at +130 and +3302
  => `d8a_buf` is 133704 bytes, NOT the 66742 we had inferred from the Fread
     length. The file is 66742 bytes; the buffer also serves as the
     decompression target. Corrected in M1.C (text and data still 0 diffs).
Remaining shortfall after that fix: ~3192 bytes — find it the same way.

## BSS: how the shortfall was closed (2026-09-02)

Method: bss size is not stored in the file but IS a PRG header field, so it must
match. List every bss address the game's relocations point at, sort, and read the
GAPS — a gap is an array's extent. Cross-check against what the CODE requires.
  d8a_buf  66742 -> 133704   extent 0x294ce..0x49f16; the 66742 was the Fread
                             length, not the buffer (it also holds the
                             decompressed image). Pointers into it at +130/+3302.
  savpbuf   6528 -> 10512    DERIVED FROM CODE, not the gap: save_part_of_screen
                             copies (202*20) + (76*16) = 5256 words. Exactly the
                             game's extent — a genuine cross-check.
  objtabl   1536 ->   192    extent 0x2928e..0x2934e = 32 entries x 6 bytes, and
                             32 = 16 players + 16 shots. No loop bound in the
                             code, so the extent + the semantics are the evidence.
  drellst    768 ->  1200    extent 0x1f860 +1200 = 100 entries x 12 bytes.
Also: tables DEFINED in PLOT.S/ASM2.S (bwfillp, colsetc) must be declared
`extern` in C, never as plain arrays, or they become bss commons as well.
Progress: 121204 -> 188166 -> 192150 -> 191238 (game 191358).

CAUTION for whoever finishes this: the last ~120 bytes must be DERIVED, not
fitted. Many array sizes are genuinely underdetermined by the binary (any size
big enough to hold the used range generates identical code), so it is easy to
"fix" the total by padding an arbitrary array. Don't. Find the array whose size
the CODE or a reloc extent actually pins down. Unmatched game extents still to
explain: 0x1f5ea+478, 0x1f810+78, 0x20ac4+257, three more 256-byte arrays.

## Library ordering: ALN is the WRONG LINKER (2026-09-02)

The load map (`aln -m`, output goes to the console -> hatari.log) showed our
library region symbol-by-symbol. Comparing with the game:

  game : header.o ev_multi fm_do fm_dial fm_alert fm_cente fs_input gr_handl
         gr_mouse mn_bar mn_tnorm ob_draw rs_obfix wn_creat wn_open wn_close
         wn_delet wn_get wn_updat
  ours : wn_updat wn_get wn_delet wn_close wn_open wn_creat rs_obfix ob_draw
         mn_tnorm mn_bar gr_mouse gr_handl fs_input fm_cente fm_alert fm_dial
         fm_do ev_multi header.o

Ours is the EXACT REVERSE of the game's. That is not a link-line problem — it is
a different linker. Our `ALN.PRG` is dated **Nov 1990**; MIDI Maze is a **1987**
build. The 1985 devkit's own LINKAP.BAT uses the older CP/M-68K chain:
    link68 [u] X.68k=apstart,X,vdibind,aesbind
    relmod X
`work/link68.sh` does exactly that with our 14 modules (LINK68.PRG and
RELMOD.PRG copied from the alcyon2 1985 disk). The whole link command still fits
in the 128-byte GEMDOS command line, so no command file is needed -- but only
just: it is 123 bytes with 14 modules, and each further module costs 5 more
("Lnnn,"). CAUTION: splitting one more module out overflows the limit and the
build will need an ALN-style command file (or shorter object names) instead.
TIP: `aln -m` prints a full LOAD MAP (all TEXT/DATA/BSS symbols with addresses).
That is how the member order — and our whole bss layout — was recovered.

## DONE: BYTE-IDENTICAL (2026-09-02)

`./link68.sh` now produces a `hd/MM.PRG` that is byte-for-byte ../MIDIMAZE.PRG
(132496 bytes, sha256 77d321b2…6fd19; `cmp` reports no differences).

    ./verify_all.sh   14 modules byte-exact, 0 diffs, 114730 bytes of text
    ./linkcheck.py    clean
    ./link68.sh       text/data/bss exact, 5036/5036 relocation values match,
                      then `cmp build/MM.PRG ../MIDIMAZE.PRG` — no differences

(The bss layout was originally confirmed by two throw-away tools, bsscheck.py
and bsspredict.py — an offline model of the allocator described below.  Both
were removed once the link itself proved byte-identical; recover them from git
history if that model is ever needed again.)

The last piece was LINK68's common-allocation rule, read out of LINK68.PRG:
commons live in a 32-bucket CHAINED HASH TABLE (base 0x61e2, 8 bytes/bucket),

    bucket = ((sum of the 8 symbol-name bytes) & 62) >> 1

walked bucket 0..31, each chain in INSERTION order, sizes rounded up to even,
and the whole block placed AFTER every module's own `.bss` section (a C
file-scope `static`, as opposed to a `.comm`). So the bss layout is a function
of the original variable NAMES and DECLARATION ORDER — neither of which is in
the binary, and neither of which appears in the output, so both could simply be
CHOSEN to reproduce the original addresses. The specification was the address
of every bss common, recovered from every relocation value in the original and
kept in a `bss_target.txt` (removed with the analysis scaffolding — it is in
git history, and the linked binary now embodies it);
`src/BSS.NOTES` has the full derivation, the 11 statics, the size corrections,
the VDI parameter block discovery that closed the last 26 relocations, and the
one real source bug (a reversed chained assignment in DRONE.C) it exposed.
