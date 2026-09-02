# MIDI Maze decompilation conventions (Alcyon C, byte-exact)

GOAL: for each game function produce K&R C that compiles BYTE-IDENTICAL
(relocations masked) to the original, using `./vfunc.sh <SRC.C> <hexoff>`.

## Workflow per function
1. Disassemble the target range from the original.  (This was done with a
   throw-away `fdis.py` that annotated relocated longwords as `; T:0x…`/`D:`/`B:`
   for text/data/bss targets; it was removed once the source was complete —
   recover it from git history if you ever need to re-derive a function.)
2. Write `src/<NAME>.C` containing ONLY the target function(s) plus needed
   declarations (globals as shown below, extern funcs implicitly int).
3. `./vfunc.sh <NAME>.C <hexoff>` compiles natively and diffs. Iterate to 0 diffs.

## Language rules (Alcyon C = pre-ANSI K&R!)
- NO prototypes. `f(a, b) int a, b; { ... }`. Untyped functions return int.
- `extern long bios(); extern long xbios(); extern long gemdos();` when used.
- OSBIND macro equivalents are written as direct calls in this codebase:
  gemdos(0x3f,...)=Fread etc., bios(1,3)=Bconstat(3), xbios(4)=Getrez.
  AES/VDI: appl_init(), form_alert(), graf_mouse(), v_opnvwk(handle...), etc.
- Types: `int` = 16 bit, `long` = 32 bit, `char` = 8 bit signed.

## Codegen idioms (what asm shape implies what source)
- Function frame: `link a6,#-N`. N = locals + 4-byte outgoing-arg slot (the slot
  holds the LAST argument of calls, written `move.x ...,(sp)`), rounded even.
  If all local offsets match but N is off by 2/4: add unused locals at the END
  of the declaration list (the original had spares).
- Locals allocated top-down in declaration order: first declared = closest to fp.
  Args at 8(fp), 10(fp), ... (ints word-sized; longs 4 bytes).
- Calls: args evaluated right-to-left; LAST arg stored to `(sp)` slot, the rest
  pushed `-(sp)`; `addq/adda #n,sp` pops all but the slot.
  EXCEPTION: if a computed lvalue address (a0) must survive the call, c168 pushes
  a0 (`move.l a0,-(sp)`) before args and pops after — then ALL args are pushed
  and the slot is unused for that call.
- `for (i = 0; i < N; i++)` = clr/bra test; body; add #1; test: cmp;blt back.
  `<=` gives ble. Count-down `for (i = N; i >= 0; i--)` = move #N; test at bottom
  `tst/bge`. do{}while = no initial bra. while(1){} = plain bra back at end.
- Global int array idx: `movea.w i,a0; adda.l a0,a0; adda.l #_arr,a0; (a0)`.
  Byte array: no doubling. 2D/struct rvalue read: `move i,d0; muls #stride,d0;
  movea d0,a0; move.l #_arr,d1; op a0@(off,d1:l)`. Lvalue store form:
  `move i,d0; muls #stride; add.l #_arr,d0; movea d0,a0; ... (a0)`.
- Local array: `movea.w i(fp),a0; adda.l a0,a0; adda.l fp,a0; op off(a0)`.
- `x ? a : b` assigned = branches then single store. `v = (x != 0)` =
  tst/bne/clr/bra/moveq#1/store.
- `p4dc80 = &arr[130]` = `move.l #_arr+130,...` (addend folded into reloc).
- switch: `move var,d0; bra DISPATCH; ...cases...; DISPATCH: sub #-min,d0;
  cmp #range,d0; bhi DEFAULT; asl #2,d0; movea d0,a0; adda.l #Ltab,a0;
  movea (a0),a0; jmp (a0)`. Case code order = source order. If the final case
  has no `break`, there is no extra bra before DISPATCH.
- `register int` vars → d7,d6,d5 in declaration order; `register TYPE *` →
  a5,a4,a3. Prologue `movem.l` saves declared D-regs PLUS ONE EXTRA D reg,
  A-regs exactly; epilogue restores only USED regs, with `tst.l (sp)+` filling
  gaps. To infer declarations: restored regs = used; saved D count-1 = declared
  int count... actually saved-D = declared+1. (1 reg int → save d6-d7.)
- `x <<= 8` etc. recompute the lvalue address twice (load & store).
- Struct array member access `arr[i].fld`: `move i,d0; muls #sizeof,d0;
  add.l #_arr,d0; movea d0,a0; op off(a0)`. Member-array subscript
  `arr[i].fa[j]`: j scaled as `asl #1,d1; ext.l d1` — but if the source
  subscript is long (`[(long) j]`, `[(long) (k = 0)]`, `[(long) k++]`) the
  order flips to `ext.l d1; asl.l #1,d1` (seen in f40f8; game uses casts).
- Frame spares can sit at the HEAD of the declaration list too (first-declared
  locals unused): used offsets starting at -6 with 2 spare ints declared first
  (f3f56, f40f8).
- 132-byte player struct array at bss 0x28a2c (v28a2c[]): int fields at
  offsets 0, 2 (coords), 24 (team, switch 0-3), 26 (=107/108 check),
  int[18] at 80, ints at 116, 118.
- Long compare against constant: call returns long in d0, `cmp.l #imm,d0`.
- `(long)buf + 255` folds into reloc addend `#255+_buf`.
- Word global = `int`; long global = `long`; `move.b` implies char.
- moveq only for value in [-128,127] (as68 does this; write natural C).
- **Beware mixed radix in 68k disassembly listings**: the (d8,An,Xn) form often
  prints its displacement in HEX (`a0@(18,d1:l)` = offset 0x18 = 24!) while the
  (d16,An) form `a0@(122)` is DECIMAL. Always re-read the raw extension word for
  indexed struct/array member offsets.
- `auto + register` (e.g. `f17706(i + gx, ...)`, i a local, gx a `register int`)
  stays in SOURCE order: `move.w i,-(sp); move.w gx,d0; add.w d0,(sp)`. Requires
  c168 patch #12 (canon.c harder()); write the operands in game order.
- `if (--s[n].f == 0)` = subq #1,mem; bne. `if (++s[n].f < 3)` = addq #1,mem;
  move mem,d0; cmp. `if ((s[n].f = g) == 3)` = move g,d0; move d0,mem; cmp #3,d0.
- Frames: c168 does NOT always reserve the 4-byte outgoing-arg slot beyond the
  locals -- when there are many locals the slot OVERLAPS the last one (f1a792
  link #-40 with 20 int locals down to -40; f1b0e0 link #-20 with 10 locals).
  Just declare the locals you see and the link value comes out right.
- Comparisons `if (x niceop 0)`: tst; bge/blt/bgt/ble as expected. `if (x)` on
  long: tst.l.

## Data segment rules
- String literals: all collected in ONE `.data` block at END of module, in usage
  order. Initialized globals emit at declaration position. Switch jump tables
  emit right after their function. This ordering identifies where declarations
  sit between functions in the original source.
- Uninitialized globals become .comm (declaration order does not affect text
  bytes; bss addresses are masked). Use names like `v49eee` (bss hex addr) for
  unknowns; known ones have semantic names (see src/GAME1.C).

## Known globals (bss addr → name in GAME1.C)
0x49de6 rez, 0x49dd6 handle, 0x20ac0 junk, 0x1f598 timeval, 0x1f59a end_time,
0x49dda d8a_fd, 0x294ce d8a_buf[66742], 0x28a26 p28a26, 0x4dc80 p4dc80,
0x49ef0 p49ef0, 0x49e76 v49e76[33], 0x49de8 p49de8 (char*), 0x4af60 p4af60,
0x49eb8 scr_idx, 0x4dd08 scrptr[2] (long), 0x20ac6 scrbuf, 0x20230 plotbase
(long), 0x49ddc v49ddc, 0x4dd0c = scrptr[1] abs-folded, 0x49e2a sndsave[14]
(char), 0x49ee6 p49ee6 (int*), 0x49eea p49eea, 0x49ee2 v49ee2, 0x49dec v49dec,
0x49dee v49dee, 0x20ac4 v20ac4, 0x4dcc2 v4dcc2.
Data: 0x1c8b6 pal1[16], 0x1c8d6 tab1c8d6[16], 0x1c8f6 tab1c8f6[16],
0x1c916 tab1c916[4], 0x1c91e dirtab[8][7], 0x1c98e sndtab1[98],
0x1ca52 sndtab2[9], 0x1ca7c shape1[72] (char), 0x1cac4 shape2[24] (char).
From the 0x19490..0x1a07c block (3-D span/line renderer + HUD):
bss 0x1f85e v1f85e (span count), 0x1f860 v1f860[] = array of 12-byte structs
{int e00 kind(1/2/3), e02, e04, e06, e08, e0a}; 0x204bc v204bc[16] (int),
0x2926e v2926e[16] (int), 0x288de v288de (int), 0x49de2 p49de2 (int *, points
at data 0x1ecb6), 0x4dd06 v4dd06.
NOTE: 0x4dc80 p4dc80 is `char *` in GAME1.C (&d8a_buf[130]) but is subscripted
as `int *` at 0x198ea — pick one type when the modules are merged.
Data: 0x1ecb6 tab1ecb6 (int[]), 0x1efd6 v1efd6[] (int; [0] and [1] set to 2 in
hi-res), 0x1f108 tab1f108[] (long, ~19 entries; [2] used), 0x1f154 tab1f154[]
(long, >=15 entries; [14] used).

## Known functions (text addr → name)
0x4a readhz, 0x5a gettime, 0x7e waitmidi(t), 0xe2 main, 0x1ea dogame,
0x3bc f03bc, 0x480 f0480, 0x516 f0516, 0x596 f0596(a,b,c), 0x6a6 f06a6,
0x7ee f07ee, 0x86c f086c, 0x8f2 f08f2(n), 0x926 f0926, 0x99c f099c,
0x5d4e f5d4e(n,&west,&east,&south,&north,mode,x,y) — probe free directions
(mode 0 = at player pos, args x,y ignored/0; mode 1 = at cell x,y),
0x1128e f1128e(n,c), 0x12b6a f12b6a(n,c) — route planners, c = 110 or 115,
return 1 if a route was stored in v28a2c[n].route[]/cmd[], else 0.
0x9fe f09fe, 0xa26 f0a26, 0xa78 f0a78, 0xaba f0aba, 0xba6 f0ba6,
0x5d4e f5d4e(n,&fl,&fr,&fd,&fu,mode,x,y) maze probe, 0xe350 fe350(n,c),
0xfc36 ffc36(n,c), 0x1128e f1128e(n,c), 0x12b6a f12b6a(n,c) route builders.
Library (extern, do not decompile): 0x1b930 xbios, 0x1b940 bios, 0x1b950 gemdos,
0x1b9ca appl_init, 0x1ba2c appl_exit, 0x1bb98 form_alert, 0x1bc38 graf_handle,
0x1bc7a graf_mouse, 0x1be68 v_clrwk, 0x1be92 v_clsvwk, 0x1bebc v_opnvwk.
Game asm (extern): 0x1b5f2 a1b5f2, 0x1b604 a1b604, 0x1b61c a1b61c,
0x1b722 a1b722, 0x1c016 a1c016, 0x1c6c0 a1c6c0 (in text tail).
More asm entries used by the 0x19490 block (hi-res / lo-res pairs):
0x1b4ce a1b4ce / 0x1c2cc a1c2cc (blit, 6 args), 0x1b65e a1b65e / 0x1c4c8 a1c4c8
(hline, 4 args), 0x1b688 a1b688 / 0x1c4f2 a1c4f2 (vline, 4 args),
0x1b6ea a1b6ea / 0x1c51c a1c51c (5 args), 0x1b722 a1b722 / 0x1c554 a1c554.
Done in this block: 0x19490 f19490(&x1,&y1,&x2,&y2) clip, 0x197ca f197ca(v,ang),
0x1982e f1982e(v,ang), 0x19850 f19850(&a,&b,ang) rotate, 0x198ba f198ba,
0x198ea f198ea HUD, 0x19af8 f19af8 (v1f85e=0), 0x19b06 f19b06(6 args) push span,
0x19ba2 f19ba2 flush spans, 0x19de2 f19de2(&a,&b), 0x19e40 f19e40(x,y) vline,
0x19ee2 f19ee2(x1,y1,x2,y2,col) mirrored line.
Called but not yet decompiled: 0x19316 f19316(x1,y1,x2,y2,mode,&ox,&oy),
0x193c4 f193c4(x1,y1,x2,y2,x3,y3), 0x1a3fc f1a3fc(5 args), 0x1a366 f1a366(p,n).
Unknown game C functions: call them fXXXXX (hex addr, e.g. f14b6e) and declare
nothing (implicit extern int).

## Struct-array addressing forms (learned from F5E5E/F6400, 0x28a2c player array)
`struct plyr v28a2c[16]` (132 bytes/elem, bss 0x28a2c). Two codegen forms for
`v28a2c[n].field`:
- ADD-form `muls #132; add.l #_arr,d0; movea d0,a0; op a0@(off)` — used for ALL
  lvalue stores, for rvalues moved straight into a local (`x = s[n].f;`), for
  `tst`-able conditions written with an explicit comparison (`s[n].f == 0`,
  `!= 0`), and for compares against constants (`s[n].f == 64` → cmpi).
- D1-INDEX form `muls #132; movea d0,a0; move.l #_arr,d1; op a0@(off,d1:l)` —
  used when the member is a BARE truth-value condition (`if (s[n].f)`) or feeds
  further arithmetic (`(s[n].x >> 7) | 1`, compare against a VARIABLE).
So a bne/beq after tst tells you whether source wrote `if (x.f)` (d1-form) or
`if (x.f != 0)` / `== 0` (add-form).
Member-array subscript scaling: `s[n].arr[j]` scales j as `asl #k,d1; ext.l d1`
(word shift first). The game often shows `ext.l d1; asl.l #k,d1` instead —
that is a LONG index in source: `s[n].arr[(long) j]` (and `(long)(j - 1)`
gives `subq #1` on the word before ext.l). `arr[0]` folds to the plain member
offset (identical bytes to a scalar field).
Other idioms: `j = ++s[n].f;` = addq mem; move mem,d0; move d0,local (one
address computation). `if (s[n].f++ > K)` = cmpi #K,mem; move sr,d0;
recompute addr in a1; addq mem; move d0,ccr; ble.

## Idioms learned from the 0x19490..0x1a07c block
- `link a6,#0` WITH calls: when a function has `register int` vars, the ONE EXTRA
  saved D register (see movem rule) doubles as the 4-byte outgoing-arg slot.
  So `movem.l d4-d7,-(sp)` + `move x,(sp)` = 3 register ints (d7,d6,d5) and the
  d4 slot is the arg slot; epilogue `tst.l (sp)+; movem.l (sp)+,d5-d7`.
- `while (++i <= n) { ... }` = `bra TEST; BODY: ...; TEST: addq #1,i; move i,d0;
  cmp n,d0; ble BODY`. (Increment sits AT the test label, before the compare.)
- Operand order matters: `-a + K` = `move a,d0; neg d0; add K,d0`, whereas
  `K - a` = `move K,d0; sub a,d0`. Same for `b + 50` (push b; addi #50,(sp))
  vs `50 - b` (push 50; sub b,(sp)).
- `v = cond ? (p < q) : (p < r);` — the ternary at the TOP of the assignment
  duplicates the whole relational (clr/bra/moveq) in both arms with ONE final
  store. `tst x; blt ELSE` means the condition was written `x >= 0`.
- if/else-if chains: every nested if-else emits an end-of-then `bra` to its own
  JOIN label, and JOINs chain (`bra L2` at L1, `bra Lend` at L2 ...). A `bra`
  that looks dead right after a `return` is that end-of-then jump — if it
  targets something further than the next statement, the source has an `else`
  (or `else if`) there, not two sequential ifs.
- Pointer arithmetic `int *p; p + i` (i an int) emits `move i,d0; ext.l d0;
  asl.l #1,d0; add.l _p,d0` ONLY when the index is long in source
  (`p + (long) i`); a plain `p + i` gives `asl #1,d0; ext.l d0` — same rule as
  member-array subscripts.
- Storing through a pointer param when the RHS contains calls: c168 leaves the
  value on the stack and does `moveal 8(fp),a0; move (sp)+,a0@` afterwards.
- `&local` as an argument = `move.l fp,(sp); subq.l #N,(sp)` (or `move.l fp,-(sp);
  subq.l #N,(sp)`).

## Pointer/index addressing order (learned from F189D6/F18AEE/F18970)
For `p[i]` with `char *p` and `int i` there are THREE distinct shapes; pick the
source form that matches:
- `moveaw i(fp),a1; addal 8(fp),a1; moveb (a1),..` — index FIRST, pointer added:
  source is `*(i + p)`, NOT `p[i]`. (Same "index first" shape as a global array
  `arr[i]`, which is `moveaw i,a0; addal #_arr,a0`.)
- `moveaw i(fp),a0; movel #_arr,d1; moveb a0@(0,d1:l),d0` — index in An, base in
  d1: also `arr[i]`-style with the index expression on the left.
- `moveal 8(fp),a0; movew i(fp),d1; extl d1; moveb a0@(0,d1:l),d0` — pointer in
  An, index ext.l'd into d1: source is `p[(long) i]` (LONG subscript).
`if (glob[1] & 128)` on a char array compiles to `btst #7,<addr+1>` — write the
natural `& 128`, c168 makes the btst.

## if/else with a `break` (or other jump) as the then-clause
c168 collapses `if (c) break; else S;` into a single `b<c> Lbreak` when the
then-clause is a BARE jump statement. If the game shows the unoptimised
`b<!c> Lelse; bra Lbreak; bra Lendif` sequence, the original had BRACES:
`if (c) { break; } else if (...) {...}` (verified byte-exact in F191AC).

## switch compiled as a compare chain
Few/sparse cases → no jump table: `move expr,d0; bra DISPATCH; <case bodies>;
DISPATCH: cmp #k1,d0; beq C1; cmp #k2,d0; beq C2; ...; bra DEFAULT`. Count the
trailing `bra END`s just before DISPATCH: one per `break` plus ONE for the end of
the switch body. Three of them with only 3 cases = the last case has `break;`
AND there is an explicit `default: break;` (F1845E).

## Commutative binop operand order (c168 quirk)
c168 ALWAYS canonicalises `a op b` (op commutative) so the REGISTER-class operand
is loaded into d0 and the other becomes the ea. `x * u` and `u * x` (x = param,
u = register var) both give `move u,d0; muls 8(fp),d0`. reg*reg and mem*mem keep
source order (left into d0). Therefore `move <mem>,d0; muls <Dn>,d0` is NOT
reachable from C with this c168 — see src/F19316.NOTES (only unresolved diff so
far, 10 bytes).
`long = int * int` compiles to a plain 32-bit `muls.w` with NO ext.l — write
`n = x1 * u;` (a `(long)` cast on either operand forces a call to `lmul`).

## Globals of the 0x18290..0x19490 block (wall subdivision + span occlusion)
- `int grid[9][17][2]` at bss 0x1f5a8 (612 bytes, 68/row, 4/elem: [ ][ ][0]=x,
  [ ][ ][1]=y). Corners live at [0][0], [8][0], [0][16], [8][16]
  (0x1f5a8/0x1f7c8/0x1f5e8/0x1f808); f18b38 fills it by midpoint subdivision.
- `int v1f80c` at 0x1f80c — count of occluding spans.
- `int seg[N][2]` at 0x1f80e — sorted, merged [xleft,xright] span list.
  f18fe4(a,b) = "is [a,b] covered", f1909e() = "is the whole line covered",
  f190de(a,b) = insert/merge span, f191ac/f19224 are its helpers,
  f18f0a() resets v1f80c = 0.
- `long *p49ec6` = Kbdvbase() (xbios 34); [0]=midivec [1]=vkbderr [2]=vmiderr
  [3]=statvec [4]=mousevec [5]=clockvec [6]=joyvec [8]=kbdsys. Saved copies in
  v4af16/1a/1e/22/26/2a/2e/36. f18872 hooks joyvec=f189d6 + Bconout(4,21);
  f18a18 hooks mousevec=f18aee; f18928/f18aba unhook (Bconout(4,26) /
  Initmous(1, tab1ec1e, saved_vec) via `xbios(0,1,tab,vec)`).
  v49f0c[2] = last joystick packet, v1f5a4 = packet-ready flag,
  v1f5a6 = fire-seen flag; v49e38[3] = accumulated mouse packet.
- `int v1ebb0` (DATA 0x1ebb0, initialised) cleared by f18290.
- 132-byte player struct `drones[16]` at 0x28a2c: used offsets in this block are
  0,2 (x,y <<7), 4 (facing 0/64/128/192), 10 (state), 12, 14, 16, 18, 26 (kind
  107/108/114), 28, 30, 32, 34, 36, 72, 74, 76, 120 (=-1), 128.

## Naming
Unknown globals: vXXXXX/pXXXXX by hex address. Known: semantic names. This keeps
renaming trivial later; names never affect code bytes.

## MODULE BOUNDARY: where the C ends
Game C region is 0x0004a .. 0x1b4ce ONLY.
0x1b4ce..0x1b930 is a HAND-WRITTEN ASSEMBLER module (second one; the other is
0x1c016..0x1c75a). Signs: `movem.l d2-d7` / use of d0-d3 as long-lived vars
(NOTE: plain `movem.l d3-d7` is NORMAL C — 4 `register` vars d7,d6,d5,d4 plus one
spare; see F18B38/F19316), `moveal 0x20230,a0` loading plotbase directly, `lea 0x1ff10,a2` + `a2@(0,d2:w)`
indexed tables, `bsr` into shared helpers, `dbf` loops. Do NOT decompile these to
C — they must be reconstructed as AS68 .S source instead.
Functions in it: 0x1b4ce, 0x1b634, 0x1b65e, 0x1b688, 0x1b6b2, 0x1b6ea (+ internal
bsr targets 0x1b722, 0x1b768, 0x1b816, 0x1b8de).

## Pathfinder family (f5d4e probe + route builders)
`f5d4e(n, &fl, &fr, &fd, &fu, mode, x, y)` probes the maze around a cell and
sets four int flags: fl=west/x- free, fr=east/x+ free, fd=south/y+ free,
fu=north/y- free (same order/meaning as globals v49f14, v4d87e, v49ec4, v4dc86
in F6400). mode 0 = probe at the drone's own position, mode 1 = probe (x,y).
Route builders `fe350`/`ffc36`/`f1128e`/`f12b6a`(n, c) all share one skeleton:
`link a6,#-24`, locals -2 fl, -4 fr, -6 fd, -8 fu, -10 x, -12 y, -14 tx (stored
but never read), -16 ty, -18 UNUSED SPARE, -20 t (= v28a2c[n].f116, the target
drone index). They clear f72/f30/f28/cmd[0]/route[0][0], compute x,y and tx,ty
as `(coord >> 7) | 1`, probe, then run an if/else-if chain of nested
`do { ... } while (flag);` loops that step x/y by +-2 while recording waypoints
into route[][] and finally fill cmd[0..4] with direction codes
(256 = west, 128 = east, 64 = south, 192 = north, -1 = terminator) and
`return(1)`; every failure path does `cmd[0] = 0; f72 = 0; return(0);`.

## Loop/break codegen (confirmed on FE350/FFC36)
- `do { ... } while (v);` = body then `tst v; bne BODY` at the bottom, no
  leading bra. A `break` inside is a `bra` to the instruction after that test.
- `if (cond) break;` where the then-part is ONLY the break collapses to a
  SINGLE conditional branch to the break label (c168 peepholes
  `bcc L; bra BRK; L:` into `bcc' BRK`). With a statement before the break
  (`{ x = ...; break; }`) you instead see the normal `bcc SKIP` over the block.
- An `if`/`else if` chain whose then-body ends in `return` STILL emits the
  chain-skip `bra JOIN` after it; that dangling bra identifies where the whole
  chain ends (useful for finding the top-level structure of huge functions).
- Nested `if`s that are the LAST statement of their block all share one false
  target, so several different source-level `if`s can branch to the same label.
- `s[n].route[3][0] = x + 2;` (non-trivial RHS) computes the value in d0 first,
  then the element address in d1/a1: `move X,d0; addq #2,d0; move n,d1;
  muls #132,d1; add.l #_arr,d1; movea d1,a1; move d0,a1@(60)`.

## Idioms learned from F8BE0 (22384-byte AI path-search)
- `if (A && B && C) break;` where the body is a SINGLE unconditional jump
  (`break`/`continue`/`goto`) collapses: the last test inverts and branches
  straight to the target (`tst c; beq TARGET`) instead of `bne skip; bra TARGET`.
  With a 2+ statement body the full form (`bne skip` x3, then body) is emitted.
- `do { ... } while (cond);` nesting: a `break` targets the address right AFTER
  the bottom test. So `clr X; clr Y; braw <after-test>` == `X=0; Y=0; break;`
  emitted inside the loop; the identical `clr X; clr Y` that follows the test is
  the next source statement. Deeply nested loops make a ladder of these.
- An `else`/`else if` after a then-body that already returns/breaks still emits
  the unreachable "skip else" `braw` — its presence distinguishes
  `if(..){..break;} else if(..)` from two separate `if` statements (no bra).
- `if (a < b)` = `move a,d0; cmp b,d0; bge <skip>` (operands in source order).
- Helper `cond.py <fdis-out>` collapses the 5-instruction
  `muls #132 / add #_arr / movea / op` struct idiom and whole call sequences
  (`CALL fXXXX(arg1, ..., argN)` in SOURCE order) — makes huge functions
  readable. Comparing the four direction blocks of one function is easiest by
  slicing and rebasing branch targets relative to each block's start.

## Additions from the 0x156de..0x16e5a block (menu / MIDI-sync module)

### Reading fdis output
- objdump prints the 16-bit displacement of `(d16,An)` in DECIMAL but the 8-bit
  displacement of the brief index form `a0@(d8,d1:l)` in HEX. `%a0@(18,%d1:l)`
  is offset **24**, `%a0@(c,%d1:l)` is offset 12. Getting this wrong shows up as
  a single wrong byte in the extension word.
- `obj/<BASE>/` must be REMOVED before re-verifying: stale `M.1/M.2/M.S` can make
  c168 emit a different index register (a1 instead of d1) and produce phantom
  diffs. `rm -rf obj/<BASE>` then `./vfunc.sh`.

### Loop / control-flow shapes
- `while (1) { B }` = `bra L_test; B; L_test: bra B` (an ENTRY bra to a bottom
  bra). `for (;;) { B }` = plain `bra B` at the end, no entry bra. Both appear in
  this block; pick by whether an entry bra exists.
- `while (c) ;` with an empty body (e.g. `while (*d++ = *s++) ;`) still emits the
  entry `bra` — to the very next instruction.
- `if (a || b) <single-goto/break>` folds to two identical conditional branches to
  the target (`beq X; beq X`) because c168 chains `bne L; bra X` -> `beq X`. When
  the body is real code the normal shape appears instead: `b<true> BODY;
  b<false> ENDIF`.
- `for (i..) if (A) {..break;} else if (B) {..break;}` leaves a DEAD `bra` to the
  loop increment right after the first break — normal, not a decompilation error.
- A `goto` to a label placed before an inner `for(;;)` reproduces `bra <top>`
  exactly; nested-loop `break`/`continue` would add an extra branch (used in
  f15fae/f1579e).

### Expression shapes
- `if ((c = expr) == 0)` reuses the flags of the store: no `tst` is emitted.
  Seeing a store immediately followed by `bne/beq` means the assignment is the
  condition (also `if (v = arg)`).
- An assignment folded into a call argument keeps the value in d0:
  `bios(3,3,(v = c) + 1)` -> `move c,d0; move d0,_v; move d0,(sp); addq #1,(sp)`.
  Two separate statements would emit a memory-to-memory move instead.
- Subscripting a LOCAL `char *p` with an int: the game writes `p[(long) i]`.
  - `p[(long) i]` (or `i[p]`) -> `movea.w i,a0; adda.l p,a0` for lvalues/`tst`,
    and `movea.l p,a0; move.w i,d1; ext.l d1; move.b a0@(0,d1:l),d0` for rvalues.
  - plain `p[i]` gives the mirrored (wrong) operand order.
- Global-array subscript for a POINTER base uses base->a0, index->d1
  (`movea.l _ptr,a0; ... a0@(off,d1:l)`); for an ARRAY-address base it is
  index->a0, `move.l #_arr,d1`.
- Ternary with a shared tail: `x = (c ? a/10 : a%10) + '0'` puts the `+48` after
  the merge; `x = c ? a%10 + '0' : ' '` keeps it inside the branch.

### AES / GEM in this module
```
struct object {                 /* 24 bytes */
    int ob_next, ob_head, ob_tail, ob_type, ob_flags, ob_state;
    char *ob_spec;              /* 12 */
    int ob_x, ob_y, ob_w, ob_h; /* 16,18,20,22 */
};
```
`tree[N].ob_state & 1` compiles to `btst #0,a0@(24*N+11)`.
Library (extern, do not decompile): 0x1bb1c form_do, 0x1bb3e form_dial,
0x1bbba form_center, 0x1bce8 objc_draw (plus the already-known 0x1bb98
form_alert, 0x1bc7a graf_mouse).

### Known functions added
0x156de f156de(tree), 0x1579e f1579e(tree,limit,outp), 0x15eb8 f15eb8(int *cnt),
0x15f88 f15f88(src,dst) = strcpy, 0x15fae f15fae(n) main menu loop,
0x165c0 f165c0(n), 0x1680e f1680e(), 0x169d2 f169d2(n), 0x16aec f16aec().
Called but not yet decompiled: 0x146d4, 0x1719c, 0x1738c, 0x18928, 0x18aba,
0x16e5a.

### Globals/data added
bss: 0x1f59c p1f59c(char*), 0x1f5a0 v1f5a0(char*), 0x2049e v2049e,
0x204a2 v204a2, 0x20ac2 v20ac2, 0x28a2a v28a2a, 0x49ebe v49ebe, 0x49eee v49eee,
0x49ef6 v49ef6, 0x49f16 v49f16[4096](char), 0x4af5e v4af5e, 0x4af6c v4af6c,
0x4dcac p4dcac(object*), 0x4dcb4 p4dcb4(object*), 0x4dcb8 p4dcb8(object*),
0x4dcc0 v4dcc0, 0x4dcc8 v4dcc8, 0x4dccc v4dccc[3].
Player struct v28a2c[i]: int field at offset 24 (team) also written by f1579e/f16aec.
data: 0x1cf9e p1cf9e(char*), 0x1e4aa tab1e4aa[3]={42,43,44},
0x1e4b0 t1e4b0[3] (counts), 0x1e4b6 {11,16,21}, 0x1e4bc {12,17,22},
0x1e4c2 {14,19,24}, 0x1e4c8 {10,15,20}, 0x1e4ce t1e4ce[16][4] (object ids),
0x1e54e t1e54e[16]={3,9,15,21,28,34,40,46,53,59,65,71,78,84,90,96},
0x1e56e char *t1e56e[5] = {"(Target)","(Standard)","(Ninja)","-------",
"Player# xx"}, 0x1e582 char *t1e582[3] = {"Target #","Std.Drone ","Ninja #"},
0x1eba6 "(Remote)".

## Additions from the 0x16e5a..0x18290 block (maze store / sprite dispatcher)

### The maze array (bss 0x49f16) — IMPORTANT, used game-wide
`char maze[4096]` — logically 64x64, row stride 64. It is NOT declared as
`char maze[64][64]` in the original: `maze[x][y]` produces the ext.l/add.l
D-register index form, while the game consistently emits the a0/a1 form.
The matching source is the FLAT array with a LONG-cast column index:
    rvalue: `maze[(x << 6) + (long) y]`
    lvalue: `maze[(x << 6) + (long) y] = v;`
giving `move.w x,d0; asl.w #6,d0; movea.w d0,a0; movea.w y,a1; adda.l a1,a0`
(then `move.l #_maze,d1; move.b a0@(0,d1:l),d0; ext.w d0` for the read, or
`adda.l #_maze,a1; move.b d0,(a1)` for the write).
Accessors: `f17706(x, y, flip)` READ (-1 = empty, 1 = wall/border; out of range
returns `(x & y & 1) ? -1 : 1`; flip != 0 swaps x/y), `f17796(x, y, v)` WRITE
(ignores out-of-range). A cell value 0..15 = a player/drone index, 16..31 =
a shot/missile index (index-16 into the same v28a2c[] struct).

### Codegen notes confirmed/added here
- `while ((v = expr) >= lim) ;` with an EMPTY body: entry `bra` to the test,
  which is also the (empty) body label — i.e. a `bra` to the very next
  instruction followed by the condition code.
- `if ((s = a / b) < 1) s = 1;` — the compare uses d0 (`cmp #1,d0`); writing it
  as two statements gives `cmpi #1,fp@(-6)` instead. Same for `== 0` (the
  store's own flags are reused, no cmp at all).
- Large `int` constants are TRUNCATED by c068 when they are the RIGHT operand of
  `+`: `v * 6907 + 130253L` emits `add.w #-819,d0`. Put the constant FIRST
  (`130253L + v * 6907`) or cast the left side (`(long)(v * 6907) + 130253L`)
  to get the game's `add.l #130253,d0`.
- `*(char *) 0x484 &= 0xf7;` — as68 encodes `and.b #-9` as a WORD immediate
  (`fff7`); write the constant as the positive byte value `0xf7` to get `00f7`.
- `x ? f1 : f2` as a function-pointer argument: each arm stores `move.l #_fN,(sp)`
  directly (needs `extern f1(), f2();` declarations to compile).
- Local array of 3-int structs indexed by a local: rvalues feeding a compare use
  the fp-indexed form `move.w fp@(-82,d0:l),d0` (d0 = i*6, no `add.l fp`), while
  lvalues and rvalue-into-local use `muls #6; add.l fp,d0; movea d0,a0;
  ... a0@(-82)`.
- 3-arg call where two args are `p +/- s`: the game reuses the slot/pushed word
  (`move p,(sp); add s,(sp); subq #1,(sp)` = `p + s - 1`) — count `addq #N,sp`
  after the jsr to get the true ARG COUNT, not the number of visible pushes.

### Known functions added
0x16e5a f16e5a() — MIDI "receive maze" handshake: `waitmidi(20)` for every byte,
  echo each with `bios(3,3,c)`, expects lead byte 131, then reads 9 int globals,
  4096 maze bytes, 1 global, 16 x `v28a2c[i].f24` (team), 1 global; -1 on error.
0x1719c f1719c(n) — form_center/form_dial(0)/objc_draw/form_dial(3) on trees[n].
0x17264 f17264(n) — same + form_do(trees[n],0), then graf_mouse(256,0L),
  f146d4(v4dcc0), graf_mouse(257,0L).
0x17370 f17370() = `*(char *)0x484 |= 8;`   (conterm: enable key-click/repeat)
0x1737e f1737e() = `*(char *)0x484 &= 0xf7;`
0x1738c f1738c(f) = `xbios(38, f ? f17370 : f1737e);` (Supexec)
0x173b8 f173b8(path, name) — load a .MAZ file: Fopen, 2 ASCII digits = size
  (v204a2), skip CR/LF, then per row `Fread(v204a2+3)` and fill the maze with
  'X' -> 1 and '.' -> -1 (anything else sets the "format boo-boo" flag);
  cells outside the file get `(i & j & 1) ? -1 : 1`. Returns 0 / -1 (open) /
  -2 (read) / -3 (header).
0x17706 f17706(x,y,flip) maze read, 0x17796 f17796(x,y,v) maze write.
0x177dc f177dc() — rebuild the maze occupancy: pop the undo stack (v1ebb0 /
  v2928e[]) clearing every cell back to -1, then re-insert every live player
  (f17928(i, x, y)) and every live shot (f17928(i+16, sx, sy)).
0x17928 f17928(n, px, py) — insert object n at pixel pos (px,py): cell coords
  are `(p >> 7) | 1`; if the cell is empty write n and push (x,y,n) on the undo
  stack, otherwise walk the collision chain (f120 for players, f130 for shots)
  and link n at its end.
0x17a76 f17a76(px,py,dx,dy,sw,sw2) — 8x16 visibility/raycast grid: 4 nested
  scans per row calling f17d2c/f17706/f18e16/f1909e.
0x17cc0 f17cc0() — LCG `v49e3e = 130253L + v49e3e * 6907; return(v49e3e);`
0x17ce8 f17ce8(n) — unbiased random 0..n-1 from f17cc0 (`(r >> 4) & 255`).
0x17d2c f17d2c(px,py,sw) — collect every object in the cell at (px,py) into a
  local `struct {int dx,dy,who;} list[10]`, rotate each by v20ac4 (f19850),
  bubble-sort by dx, then draw back-to-front with f19b06 (kind 2 = player
  sprite with tab1ebde[] facing table, kind 3 = shot).

### Globals/data added
bss: 0x49e3e v49e3e (random seed), 0x4dc88 trees[] (long, AES OBJECT trees),
0x2928e v2928e[] = `struct {int x, y, who;}` undo/occupancy stack (stride 6),
0x49ee2 v49ee2 (own player index), 0x4dd06 v4dd06, 0x4dcc4/0x4dcc6 screen
centre x/y, 0x49ebc v49ebc, 0x49f16 maze[4096].
Player struct v28a2c[] fields seen here: 0 x, 2 y, 4 angle, 14 flag,
20 alt-index, 24 team, 120 next-player-in-cell, 122/124 shot x/y,
128 shot-alive, 130 next-shot-in-cell.
data: 0x1ebb0 v1ebb0 (undo stack count), 0x1ebb6/0x1ebba/0x1ebbe `char *`
alert strings ("[3][ |Error reading|maze file][OK]",
"[3][ |Maze file|format boo-boo][Who cares?]",
"[3][ |Maze file|header boo-boo][OK]"), 0x1ebc2 `char[20]` = "[3][ |Can't open|\"",
0x1ebd6 `char[6]` = "\"][OK]", 0x1ebde tab1ebde[32] (sprite-facing table
{0,19,18,17,16,15,14,13,12,11,10 x12,9,8,7,6,5,4,3,2,1,0}).
Called but not yet decompiled: 0x146d4, 0x18928(?), 0x18f0a, 0x19af8, 0x19b06.

## GEM menu/window layer 0x14476-0x156de (F14476..F14B6E)

### New codegen idioms learned here
- **`switch` always has an explicit `default: break;` in the game source.** With
  it, the default label is the last thing in the switch BODY (a `bra END` sitting
  just before the DISPATCH block), so the dispatch's default branch is a BACKWARD
  short branch (`60ee` / `bhis`). Without `default:` in the source c168 emits that
  `bra END` AFTER the dispatch (forward => long branch, `-n`), making the switch
  2 bytes longer. Layout: `<case bodies> ; bra END (break of last case) ;
  bra END (default:) ; bra END (end of body) ; DISPATCH ; END:`.
- **char-array rvalue with variable subscript** is written `buf[(long) i]` in the
  source: `move i,d0; ext.l d0; op fp@(off,d0:l)`. Without the cast the index is
  a word (`fp@(off,d0)`) — 2 bytes shorter, does NOT match. Stores
  (`buf[i++] = c`) use the address form `movea.w i,a0; adda.l fp,a0; move.b c,off(a0)`
  and need NO cast. `(long) j++` keeps the post-increment inside the cast.
- **`ext.w` right before a `move.b` store** = explicit `(char)` cast in the
  source: `path[0] = (char) (i + 65);`. A plain int->char assignment emits no
  ext.w.
- **Assignment used as a call argument**: `move x,d0; move d0,_glob; move d0,(sp)`
  = `bios(3, 3, glob = x);` (one load, value reused).
- **`if ((x = f()) < 0)`** => `move d0,x(fp)` immediately followed by `blt`
  (the move sets CC, no `tst`). Two separate statements would emit a `tst`/`cmp`.
- Empty-body loop (`while (cond) ;`) emits the initial `bra` to the very next
  instruction (`6000 0002`) because BODY == TEST.
- `a = b = <constant>` where both are indexed lvalues: address of b goes into the
  NEXT register pair (d1/a1) and the constant into d0 AFTER it — handled by the
  patched c168 (fr_assign ctasg04 uses S_NEXT/NAR); no source-level trick needed.

### AES/VDI bindings identified (extern, do not decompile)
0x1ba3e evnt_multi, 0x1bc04 fsel_input, 0x1bc9c menu_bar, 0x1bcbe menu_tnormal,
0x1bd32 rsrc_obfix, 0x1bd54 wind_create, 0x1bd8e wind_open, 0x1bdc8 wind_close,
0x1bde2 wind_delete, 0x1bdfc wind_get, 0x1be4e wind_update, 0x1bf3c vro_cpyfm,
0x1bfc2 lmul (long-multiply runtime helper; two longs pushed, no arg slot).

### Functions
0x14476 f14476(n), 0x144e2 f144e2(n), 0x14564 f14564(n), 0x145e6 f145e6(n),
0x14652 f14652(n) — five siblings, all
  `[drones[n].d1c/d1e = k;] if (drones[n].d4c) v2036e[n] = drones[n].d20 = X|16;
   else v2036e[n] = drones[n].d20 = X;`  (X = 2/9/5/1/8, pre-store only in
  f144e2/f14564 (d1e=3) and f14652 (d1c=15)).
0x146d4 f146d4(handle) — walk the window's rectangle list
  (`wind_get(handle, kind=11/12, &x,&y,&w,&h)`) and `vro_cpyfm(handle, 3, pxy,
  mfdb1, mfdb2)` each rect (pxy[0..3] = src rect, pxy[4..7] = dst rect),
  wrapped in wind_update(1)/wind_update(0).
0x147a8 f147a8() — hand-rolled rsrc fixup: `rsrc_obfix(rsrc, i)` for all 219
  objects, patch ob_spec of G_TITLE/G_STRING/G_BUTTON from strtab[j++]
  (G_FBOXTEXT skips 3), build trees[14] from trindex[], fix the single TEDINFO,
  menu_bar(trees[0], 1), fill both MFDBs (rez ? 640x400x1 : 320x200x4) and the
  full-screen pxy[8], then wind_create/wind_open (returns -1 on failure).
0x14b3e f14b3e() — wind_close/wind_delete(v4dcc0) + menu_bar(trees[0], 0).
0x14b6e f14b6e(solo) — the whole desktop event loop (2928 bytes): SOLO/MASTER
  alert, build "d:\path\*.MAZ", f173b8("MIDIMAZE.MAZ","MIDIMAZE.MAZ") preload,
  then `while (loop) { evnt_multi(17,...); if (ev & 1) <Alt-M/J/R/S + CR keys>
  else switch (msg[0]) { case 10: menu; case 20/21/29: redraw } }`.
  Menu title 3 item 7 = "about"; title 4: 16 = load maze (fsel_input + path
  splice), 17 = restart, 22 = f165c0, 19 = play (MIDI ring sync, f1579e dialog,
  f0bf4 game loop, f36ee, f18928/f18aba), 20 = quit alert. Returns res (-1/1/3).
  `goto play;` from the CR key jumps into case 19 — the original really uses a
  label there, and both MIDI error paths use `goto ringerr/midierr`.

### Globals/data added
bss: 0x4dc88 trees[14] (`struct obj *`), 0x4dcc0 window handle, 0x4dccc/0x4dcce/
0x4dcd0, 0x49eca mfdb1, 0x49ef8 mfdb2 (MFDB: long fd_addr; int w,h,wdwidth,
stand,nplanes,r1,r2,r3), 0x2038e pxy[8] (vro_cpyfm coords), 0x49df4 p49df4
(`struct obj *` = rsrc), 0x49eee player count, 0x2049e, 0x20ac2, 0x28a2a,
0x49ebe, 0x4af5e, 0x4af6c.
data: 0x1cdf6 strtab[113] (`long`, rsrc string pointers), 0x1cf9e the single
TEDINFO (28 bytes), 0x1cfba rsrc[219] (24-byte OBJECT array, ends exactly at
0x1e442), 0x1e442 trindex[14] (`long` object indices of the 14 trees),
0x1e48c v1e48c (maze-loaded flag), 0x1e48e switch jump table (items 16..22 of
menu title 4), strings 0x1e916.. (alerts, "MIDIMAZE.MAZ" twice - two separate
literals with identical text).
OBJECT layout used: ob_next 0, ob_head 2, ob_tail 4, ob_type 6, ob_flags 8,
ob_state 10, ob_spec 12, ob_x 16, ob_y 18, ob_width 20, ob_height 22 (24 bytes).
