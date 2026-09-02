# Phase 2: assembling modules & the final link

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

## Tooling ready for phase 2
`python3 objcmp.py <obj> <hexaddr> --data` diffs an object's DATA segment
against the game data segment (relocs masked), the counterpart of the
default text mode.
`python3 derive_modules.py` prints candidate module boundaries from the data
layout (candidates only - see the char-array caveat above).

Validated on GAME1.C (2026-09-02): after moving `pal1` above `dirtab` at the top
of the file, text stays 0-diff AND the first 32 data bytes (pal1) now match the
game at 0x1c8b6. The remaining data diff begins exactly at 0x20, where the game
has f0bf4's tab1c8d6/tab1c8f6/tab1c916 - i.e. those declarations interleave
between pal1 and dirtab, proving GAME1.C and F0BF4.C are the SAME module and
must be merged with declarations in data order.

Confirmed declaration order for module 1 (text 0x4a..~0x3bc2):
  pal1[16], tab1c8d6[16], tab1c8f6[16], tab1c916[4], dirtab[8][7],
  sndtab1[98], sndtab2[9], <f0aba switch tbl>, shape1[72], shape2[24],
  tab1cadc[58], tab1cb16[58], <f282a switch tbl>, tab1cbe8[4][3],
  tab1cc00[15], tab1cc78[5], tab1cc8c[5], v1cca2, <strings>

## Phase-2 tool: mkmodule.py
`./mkmodule.py <outname> <startaddr> <endaddr> [--data <dataaddr>]` merges every
src/F<hex>.C in the address range (plus GAME1.C) into one candidate module,
hoisting file-scope declarations and de-duplicating identical ones, then
compiles and reports the text diff and (optionally) the data diff.

Verified working: merging GAME1.C alone hoists 27 declarations and still gives
0 text diffs.

Merging the full candidate module 1 (0x4a..0x3bc2, 17 files, 84 declarations)
currently FAILS TO COMPILE, which is the expected and informative failure:
different per-function files declare the SAME global with different shapes,
because each agent only needed the fields it touched. Examples:
  - `v28a2c` / `drones` — the 132-byte player struct, declared with different
    member layouts in nearly every file (each agent named only its own fields)
  - `p4dc80` is `char *` in GAME1.C but subscripted as `int *` in f198ea
So phase 2 is really two jobs:
  1. UNIFY the shared types: settle one `struct plyr` (132 bytes) with all known
     fields, one name per global, and put them in a shared header or at the top
     of each module. The field offsets are all recorded in CONVENTIONS.md.
  2. ORDER the initialized globals per the data segment, then verify text+data.
Job 1 must not change codegen: member NAMES are free, but offsets/sizes and the
declared type (int vs char vs pointer) are load-bearing. Re-verify every
function after unifying.

## MILESTONE 2026-09-02: the full link reproduces the game's code region
`./link.sh` builds all 113 modules, links them with ALN + the devkit libraries,
and diffs against ../MIDIMAZE.PRG. Result:

    linked: text=116570   game: text=116570      <- EXACT match on text size
    text bytes differing OUTSIDE relocated longwords: 627
    diff range 0x1b930..0x1c00f only
    => the game's own code region 0x4a..0x1b930 matches the original
       byte-for-byte once relocated longwords are masked.

The 627 differing bytes are entirely inside the STOCK DEVKIT LIBRARY region
(OSBIND/GEMLIB/AESBIND/VDIBIND) — i.e. ALN pulled library members in a
different order than the original link, not a defect in our source.

Two mechanical issues solved along the way:
  - GEMDOS caps a command line at 128 bytes, nowhere near enough for 113 object
    names. ALN accepts a COMMAND FILE: `aln -c CMD.TXT`. link.sh writes CMD.TXT.
  - COPYPROT (0x1c016) and ASM2 (0x1c2cc) sit AFTER the libraries in the
    original, so they are listed
    last on the link line; every other object goes in address order.

REMAINING to a byte-identical file:
  1. library pull-in order for 0x1b930..0x1c016 (in progress: OSBIND.O is a
     plain OBJECT, so list it explicitly right after the game objects, then
     GEMLIB AESBIND VDIBIND LIBF).
  2. the DATA segment: linked data=3020 vs game data=10810. Our per-function
     files declare the big initialised tables (the RSC OBJECT array, string
     tables, etc.) as UNINITIALISED, so they land in .bss instead of .data
     (linked bss=126148 vs game 191358). This is the module-assembly work in
     the sections above.

## Library ordering: likely fixes ITSELF at module-assembly time
Tuning the link line took the library-region difference 627 -> 623 -> 575 bytes
(OSBIND.O explicit and first, then AESBIND VDIBIND GEMLIB LIBF). It is now
entirely inside 0x1b963..0x1c00d, i.e. stock AESBIND/VDIBIND/GEMLIB members
pulled in a different ORDER than the original.

KEY INSIGHT: ALN includes library members in the order pending externals are
first REFERENCED. We currently link 113 separate per-function objects; the
original linked ~40 grouped .c modules. A different object granularity produces
a different first-reference order, so the library layout is expected to differ.
=> Do NOT keep hand-tuning the link line. Finish the module assembly first, then
re-measure; the library order should fall into place once the object list
matches the original's granularity.

Current best link line (link.sh):
  -o MM.PRG -u APSTART.O <game objects in address order> \
     OSBIND.O AESBIND VDIBIND GEMLIB LIBF <COPYPROT, ASM2 last>

## GAP FOUND 2026-09-02: 7 symbols declared by the asm modules, defined nowhere
`linkcheck.py` originally treated a bare `.globl _x` in a .S file as a
DEFINITION. It is only a DECLARATION — the symbol exists only if the file also
has a label `_x:`. Fixed (and .C global VARIABLE definitions are now counted
too, not just functions). That exposed:

    bmask_d  bmaskdn  bmasksb  bmaskup   -- edge/plane mask tables, INITIALISED
                                            DATA at 0x1efda/0x1efea/0x1f00a/0x1f02a
    mult160  mult80                      -- x/y offset tables, BSS 0x1fd10/0x1ff10
                                            (filled at runtime by calc_color_mult_tab
                                             / calc_bw_mult_tab)
    scroffa                              -- screen_offs_adr

Both PLOT.S and ASM2.S reference them, so they must live in a C module (an
assembler module could define them, but then the OTHER asm module referencing
them still needs the definition — and the data sits with the C tables anyway).
Note 0x1f108 `bwfillp` and 0x1f154 `colsetc` immediately follow the bmask block
and ARE already defined in C, so the bmask tables almost certainly belong to
the SAME module as those two.
=> The module owning 0x1f108/0x1f154 should also define the four bmask tables
   (initialised, real bytes from the data segment) plus mult160/mult80/scroffa (bss).
CORRECTION-OF-THE-CORRECTION (2026-09-02): the ORIGINAL note was right and my
"they are C data" correction was WRONG. Proven by building it: PLOT.S defines
_bmask_d/_bmaskdn/_bmaskup/_bmasksb + the 19 dither patterns + _bwfillp ->
data 0x1efda..0x1f154, 378 bytes, 0 diffs; ASM2.S defines _colsetc ->
0x1f154..0x1f194, 64 bytes, 0 diffs. Corroborated by the reference tree, where
calc_tab.c (part of PLOT.S) defines bmask_allDown/allUp/singlebit and
blit_col.c (part of ASM2.S) defines col_setcolor_jumptable.
_mult160/_mult80 are a real .bss block in PLOT.S; _scroffa needed nothing
because M1.C already defines it (it was GAME1.C's `plotbase`).
LESSON: the DATA is the proof. Reasoning from "both asm modules reference it,
so a C module must define it" was plausible and wrong.

## MODULES ASSEMBLED 2026-09-02: draw2d.c and drone.c (both 0 text diffs)

Two more original .c modules are now reconstructed as single files.

    src/DRAW2D.C   text 0x03bc2 .. 0x040f8   1334 bytes   0 diff   data 0
    src/DRONE.C    text 0x040f8 .. 0x146d4  67036 bytes   0 diff   data 0

Both objects have `data = 0` and `bss = 0` (every global is a .comm), which is
the positive CONFIRMATION of the "modules with NO data at all cover
~0x3bc2..0x147a8" note above: the game's data segment really does jump straight
from M1's string block (ends 0x1cde6) to M2's first table (0x1cdf6), so nothing
in this whole 76 KB of text may emit a single data byte.  Any future edit to
these two files that produces a non-zero .data is therefore wrong by
construction, even if the text still matches.

Boundaries used (and why):
  - draw2d.c = draw_2Dmap + set_ply_2Dmap only.
  - drone.c ends at 0x146d4; 0x146d4 (redraw_window_background) is the FIRST
    function of aesinit.c, not the last of drone.c.
  - calc_drone_angle_table (0x3bc) stays in the first module; the ANSI
    reference's author moved it into his drone.c and says so in his README.

### What the merge actually required
Nothing in the TEXT changed -- both modules were 0 diffs on the first compile.
The whole job was reconciling declarations:
  - ONE full 132-byte `struct PLAYER_DATA` (all ANSI field names, incl. the
    nested `struct { int y, x; } dr_field[6];`) replacing 11 different partial
    layouts (`f04[10]`, `d1c[24]`, `fill[64]`, ...).  The padding members were
    never referenced by any function, so the substitution is textual; the only
    real rename was F5E5E's `dr_dir_0` -> `dr_dir[0]` (folds to the same offset,
    as documented in MAPPING.md).
  - ONE `struct PLAYER_DATA plydata[PLAYER_MAX_COUNT]` -- F40F8 and F3F56 had
    declared `plydata[1]`, which would have sized the .comm wrong at link time.
    That was the one merge defect the MERGE TODO list in MAPPING.md predicted.
  - `clcnvbk`/`clcnvfr` standardised to [PLAYER_MAX_COUNT] (were [1] in F3F56),
    `bwfillp`/`colsetc` to [19].
  - the four `drcan*` and four `drneed*` flags: same names everywhere but
    declared in three different ORDERS; all are .comm, so the order is free --
    one declaration each now.
  - 24 #defines collected into one block; all 25 files agreed on every value,
    so there was nothing to reconcile there.

### modules.txt now lists MODULES, not only functions
DRAW2D/DRONE were added and the 27 per-function entries they supersede were
COMMENTED OUT (the src/F*.C files are kept on disk).  This is required for
link.sh, which builds its object list from modules.txt -- listing both the
merged module and its per-function sources would give ALN duplicate symbols.
verify_all.sh still verifies the same 114730 bytes of text, now in 88 objects
instead of 113.  Per ASSEMBLY.md's "library pull-in order" note, this coarser
granularity is exactly what should start moving the 0x1b930..0x1c016 library
region towards the original layout; re-measure with ./link.sh once the
remaining modules are assembled.

## MODULE M1 DONE (2026-09-02): text 0x0004a..0x03bc2, data 0x1c8b6..0x1cdf6
`src/M1.C` (17 per-function files merged) verifies **0 text diffs at 0x4a AND
0 data diffs at 0x1c8b6**; its data segment is exactly 1344 bytes.
modules.txt: the 17 `F*`/`GAME1` entries are commented out, `M1 0x4a` added.

### CORRECTION: M1's data ends at 0x1cdf6, not 0x1cde6
The earlier boundary missed the LAST string of the block, the 15 spaces that
`midicam_print_current_player` (0x3a10) prints to erase the name field:
`0x1cde6 "               "` + NUL = 16 bytes, ending exactly where M2's
`rs_strings` starts at 0x1cdf6.  So the string-block rule still holds; the
boundary was just cut one literal early.

### What the data blocks turned out to be
    0x1c8b6 coltab[16]   = pal1 in GAME1.C and colortable in F0BF4.C are the
                           SAME global (Setpalette table + Setcolor lookup)
    0x1c8d6 clypbck[16]  color_ply_back  {8,3,9,13,11,12,10,15} twice - only
                         8 distinct pens, players 8..15 repeat them
    0x1c8f6 clypfrm[16]  color_ply_frame {0 x8, 10,11,10,11,10,10,11,10} -
                         this is what tells players 0..7 from 8..15 apart
    0x1c916 tmnotcl[4]   team_notes_color_table {8,3,9,13}
    0x1c91e dirtab[8][7]
    0x1c98e sndtab1[98]  Dosound script published as sound_SHOT_ptr (0x49ee6)
    0x1ca52 sndtab2[9]   Dosound script published as sound_HIT_ptr  (0x49eea)
            (GAME1.C's p49ee6/p49eea; the shot script is the long one)
    0x1ca64 dispatch()'s switch table (auto)
    0x1ca7c shape1[72]   the tongue -> loosershape_ptr (0x4af60)
    0x1cac4 shape2[24]   the eyelashes -> blinzshape_ptr (0x49de8)
            (shape1 is 4 words x 9 rows, shape2 2 words x 6 - the blit_draw_
             shape routines take a pointer to the END of the image, which is
             why the call sites read `+72` / `+24`)
    0x1cadc loseani[29]  lose_anim   {0,1,2,3,3,2,1,0,19,18,17,17,18,19} x2, 0
    0x1cb16 winani[29]   winner_anim {0,0,0,19,19,18..10,10 x6,9..1,0}
    0x1cb50 midicam_keyboard_shortcuts()'s switch table (auto)
    0x1cbe8 mcamstp[4][3] midicam_start_setup
    0x1cc00 smbimg[30]   smileybuster_img: 15 LONGS of artwork followed by 15
                         longs of ROOM, because image_double_width(ptr,30)
                         expands the 30 words in place to 60 -> `long [30]`,
                         not the `long [15]` the per-function file had
    0x1cc78 msmimg[10]   mapsmily_img     {0x7000,0xf800,0xf800,0xf800,0x7000}
                         + 5 words of doubling room
    0x1cc8c msfimg[10]   mapsmilyface_img {0,0x5000,0,0x7000} + room
    0x1cca0 a DEAD zero word - see below
    0x1cca2 mousacc = 0  the ask_mouse() Y integrator (the only initialised
                         scalar in the module)
    0x1cca4 the string block, in first-use order:
            setup_game x1, load_datas x1, init_screen x2, game_loop x10,
            midicam_print_current_player x1 (the 15 spaces).  Identical
            literals are NOT pooled: " M I D I C A M " and
            "\"Have a nice day!\"" each appear twice.

### The one unexplained byte pair: data 0x1cca0
Two zero bytes sit between mapsmilyface_img and mousacc.  NOTHING in the whole
binary references 0x1cca0 (checked against every one of the 5036 relocations),
so its identity cannot be recovered from the code - but the two bytes are
load-bearing: without them the module's whole string block lands two bytes low.
M1.C spends them on an extra zero-initialised int (`mousacx`, commented as an
abandoned X accumulator).  `int msfimg[11]` instead of `int msfimg[10]` would
be byte-identical; there is no evidence to choose between them.

### Declarations that had to be reconciled
  - pal1 (GAME1.C) == coltab (F0BF4.C): one global, kept as `coltab`.
  - scr_idx (GAME1.C) == scrflag (F36EE.C/F0BF4.C): kept as `scrflag`.
  - v49eba -> plydrcn, v2926c -> dronact, v49ee2 -> ownnum, v4dcc2 -> protok,
    v2034e -> scortab, v294ae -> curnots, v49e76 -> drangtb, v28a26 -> sintab,
    v49dec/v49dee/v20ac4 -> vposy/vposx/vposdir, v49ef4/v49f10/v49f12/v4af3a
    -> vscrwof/popchof/scnotof/hqwoffs, v4dcc4/v4dd06/v4dcc6/v2034c/v49ebc ->
    vshcent/vshalfw/vsskyh/vsfloor/vscellp (all confirmed against the
    disassembly, not guessed).
  - GAME1.C's `plotbase` IS `screen_offs_adr`, i.e. the `_scroffa` that PLOT.S
    and ASM2.S .globl but nothing defined -> renamed to `scroffa`.  linkcheck's
    "ASM DECLARES BUT NOTHING DEFINES: scroffa" is gone.
  - mapsmly/mapsmfc were `long` in F324C.C and `char *` in F31DA.C; unified to
    `char *` (byte-identical - `ptr + 20` and `long + 20` generate the same
    add.l).
  - colsetc: [19] in F0BF4.C vs [16] in F2D80.C -> [16] (the table really is
    16 longs, 0x1f154..0x1f194); bwfillp stays [19].
  - four copies of `struct dr_fld` + `struct PLAYER_DATA` + `plydata[16]`
    collapsed into one; three copies of `extern long bios/xbios/gemdos()`.

## Data coverage reached 96.8% (2026-09-02)
With the merged modules, the ACTIVE module set emits 10462 data bytes against
the game's 10810. The 348-byte shortfall is exactly the block at 0x1c75a —
APSTART.O's `_ctrl_cnts` AES opcode table, which comes from the DEVKIT OBJECT,
not from our source. 10462 + 348 = 10810 exactly, so the data segment should be
complete once linked.

Measure it with:
  python3 - <<'X'
  import os,struct
  act=[l.split()[0] for l in open('modules.txt') if l.strip() and not l.startswith('#')]
  print(sum(struct.unpack('>L',open(f'obj/{n}/M.O','rb').read()[6:10])[0] for n in act))
  X
NOTE obj/ keeps stale objects for superseded per-function files; always filter by
the UNCOMMENTED entries in modules.txt or the total reads high.

## PHASE-2 RESULT 2026-09-02: AESINIT.C (the GEM resource) — text AND data 0

`src/AESINIT.C` = game text **0x146d4..0x1719c** (10952 bytes), data
**0x1cdf6..0x1ebb0** (7610 bytes). BOTH diffs are 0.

    ./vfunc.sh AESINIT.C 0x146d4                     -> 0 diff bytes (10952)
    python3 objcmp.py obj/AESINIT/M.O 0x1cdf6 --data -> 0 diff bytes (7610)

It merges what the ANSI tree calls **aesinit.c master.c prefdlg.c string.c
slave.c midicomm.c** — 14 per-function files (F146D4 F147A8 F14B3E F14B6E
F156DE F1579E F15EB8 F15F88 F15FAE F165C0 F1680E F169D2 F16AEC F16E5A).

### Why these six ANSI files are ONE compilation unit (the data proves it)
1. master_solo_loop's switch jump table (data 0x1e48e) sits BETWEEN the RSC
   tables (0x1cdf6..0x1e48c, declared before it) and the prefdlg tables
   (0x1e4aa..0x1e58e, declared after it). A jump table is emitted inside its
   own module, right after its function — so aesinit's and prefdlg's globals
   are in the same module as master's code.
2. The module's ONE string block runs 0x1e58e..0x1ebb0 and is in exact
   first-use order:
       0x1e58e  the 92 literals of the `rs_strs[]` initializer (top of file)
       0x1e916  init_aes_window's "[3][ |Can't open| window!][OK]"
       0x1e935  master_solo_loop's 16 alert/filename literals
       0x1eb5b  drtypbr[]'s 5 literals   (declared after master_solo_loop)
       0x1eb8a  drnames[]'s 3 literals
       0x1eba6  print_playername's "(Remote)"   (midicomm.c)
   The RSC strings are NOT an initialised char array (the ASSEMBLY.md caveat):
   they are the string LITERALS of `char *rs_strs[106] = {...}`, which is why
   they lead the block although their pointer table is the first thing in the
   module's data.

### The DATA-segment layout of AESINIT.C
    0x1cdf6  char *rs_strs[106]    92 literals + 14 NULLs (424 bytes)
    0x1cf9e  struct tedinfo rs_tedi                        (28)
    0x1cfba  struct object rs_obj[219]                     (5256)
    0x1e442  long rs_trin[14]                              (56)
    0x1e47a  struct { int; char *; } rs_frstr[1] = {0}     (6, dead)
    0x1e480  char rs_name[] = "RSTEST.RSC"                 (11 + 1 pad, dead)
    0x1e48c  int mazldfl = 0
    0x1e48e  <master_solo_loop switch jump table>          (28)
    0x1e4aa  revlivi[3] rscdron[3] drcntup[3] drcntdn[3] drcntnr[3] drcntbx[3]
    0x1e4ce  teamgrp[16][4]        0x1e54e rscplyn[16]
    0x1e56e  char *drtypbr[5]      0x1e582 char *drnames[3]
    0x1e58e  <the module's string block>                   ends 0x1ebb0

### c168/as68 data-emission facts confirmed here
  - `(long) "text"` IS legal in a static initializer and emits a relocated
    pointer + a literal in the module's string block. (So `long rs_strs[]` can
    keep its game type while still being initialised with strings.)
  - `struct { int dummy; char *string; } x[1] = { 0 };` emits exactly 6 zero
    bytes in .data (no padding to 8) — that is the 0x1e47a filler.
  - `char a[] = "RSTEST.RSC";` emits 11 bytes and is padded to even only when
    the NEXT datum needs it — matching 0x1e480..0x1e48c exactly.
  - as68 does NOT longword-align .data: the jump table at 0x1e48e is only
    word-aligned.
  - Two struct tags over the same 24-byte layout (`struct object` with
    `long ob_spec`, `struct objtext` with `char *ob_spec`) let both codegen
    shapes coexist in one module — the per-file "type is load-bearing" note in
    MAPPING.md is satisfied without changing a byte.

## PHASE-2 RESULT: the SECOND unit is 0x1719c..>=0x18b38, not six small files
`src/RSCFULL.C` (proof, not registered in modules.txt) merges F1719C..F18AEE:

    ./vfunc.sh RSCFULL.C 0x1719c                     -> 0 diff bytes (6556)
    python3 objcmp.py obj/RSCFULL/M.O 0x1ebb0 --data -> 0 diff bytes (262)

i.e. **rscmisc + conterm + loadmaze + maze_obj + makelist + rnd + maze_set +
setup + joystickmouse are ONE compilation unit**, data 0x1ebb0..0x1ecb6:

    0x1ebb0 objkanz=0                       (maze_obj.c)
    0x1ebb2 4 char* alert pointers          (loadmaze.c; 0x1ebb2 is dead)
    0x1ebc2 alrtopn[20]   0x1ebd6 alrtok[8] (loadmaze.c)
    0x1ebde faceshp[32]                     (maze_set.c   = F17D2C)
    0x1ec1e char mousprm[4] = {0,0,1,1}     (joystickmouse.c = F18928/F18ABA)
    0x1ec22 the module's string block: loadmaze's 4 alert literals, ending
            0x1ecb6 where happyind.c's hqshpim starts the NEXT module.
=> MAZE_SET (0x17d2c), SETUP (0x18290) and JOYMOUSE (0x18872) cannot be
separate objects; registered separately they put loadmaze's literals 66 bytes
too early and orphan faceshp/mousprm. See src/RSCMISC.NOTES.
The upper bound of this unit is 0x198ba (drawwall.c and fastmath.c own no data
at all, so the data segment cannot decide whether they belong to it).

## MILESTONE 2026-09-02: DATA SEGMENT IS BYTE-EXACT
After merging into 13 modules and linking:
    linked: text=116570  data=10810      game: text=116570  data=10810
    TEXT differing outside relocated longwords: 575 (all in 0x1b963..0x1c00d,
      the stock library region — ALN member ordering, not our code)
    DATA differing outside relocated longwords: 0    <-- ALL 10810 BYTES EXACT
The whole game is now 13 compilation units:
  M1 0x4a | DRAW2D 0x3bc2 | DRONE 0x40f8 | AESINIT 0x146d4 | RSCMAZE 0x1719c |
  DRAWWALL 0x18b38 | FASTMATH 0x197ca | HAPPYIND 0x198ba | DRAW3D 0x19af8 |
  DRAWSHAP 0x1a07c | GAMELOGI 0x1a72e | PLOT.S 0x1b4ce
  COPYPROT.S 0x1c016 | ASM2.S 0x1c2cc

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
