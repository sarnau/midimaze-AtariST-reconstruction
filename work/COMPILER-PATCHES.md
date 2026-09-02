# Compiler / assembler changes, and why each was needed

Baseline sources: `Compiler/Alcyon/alcyon/{cpp,parser,cgen,as}` — the portable
Alcyon C sources (preprocessor `cp68`, parser `c068`, code generator `c168`,
assembler `as68`). Patched copies live in `work/ntools/src/`; rebuild with
`work/ntools/build.sh`. Every entry below is verified against the pristine tree
with `diff`, so this list is complete.

## Why any of this was necessary

MIDI Maze was built in 1986–87. Every surviving Alcyon toolchain — the ATARI_DK
binaries (Jan 1990), the alcyon2 snapshot (May 1985) and the portable sources —
generates code that differs from the shipped binary in small, systematic ways.
Each difference below was found the same way: a function that would not match,
traced to one decision inside the compiler, then fixed **in the compiler** so it
fixed every affected function at once. Working around them in the C source would
have produced source that compiles correctly but is not what Hybrid Arts wrote.

Nothing here is speculative: each change was accepted only if it moved specific
functions to 0 diff bytes AND caused no regressions across the whole corpus
(finally 13 modules / 114,730 bytes, and a byte-identical linked binary).

---

## A. Build portability only — NO effect on generated code

These make the 1980s sources compile with clang on macOS. They change include
paths and nothing else.

| file | change |
|---|---|
| `cpp/preproc.h`, `cgen/cgen.h`, `as/as68.h`, `as/putchd.c` | `"../util/util.h"` -> `"util.h"` |
| `parser/parser.h`, `parser/klib.c` | `"../include/compiler.h"` -> `"include/compiler.h"` |
| `parser/main.c`, `parser/klib.c` | `"../include/stdarg.h"` -> `<stdarg.h>` |
| `as/libget.c`, `as/libput.c` | `"../util/libget.c"` -> `"util/libget.c"` |

Plus, on the compiler command line (not in the sources): `-include compat.h`
supplying `sighandler_t`, `lmalloc`/`lrealloc` -> `malloc`/`realloc`,
`__intptr_t`, and `-D'_va_alist=,...' -D'_va_dcl='` to translate the pre-ANSI
varargs declarations.

---

## B. Assembler flags — not patches, but essential

`as68 -a -n -u` is the invocation the original used.

- **`-a` (short addresses).** Still implemented in the late assembler but missing
  from its usage text. Constant addresses whose high word is 0 or -1 become
  `abs.w`, so `move $464,_x` assembles to `33f8 0464` exactly as in the game at
  text 0x4a. Without it every such access is 2 bytes longer.
- **`-n` (no branch optimisation).** Forward branches stay long (`6000 0002`
  even to the next instruction), backward branches short, intra-module calls
  stay `jsr abs.l`. Matches the game everywhere.
- **`-u`** makes undefined symbols external (standard for this workflow).

---

## C. Real behavioural patches

### 1. `as/pass2.c` — do not turn a long branch-to-next into NOPs
```c
- if ((instrlen == 2 && ival.l == 0) || (instrlen == 4 && ival.l == 2))
+ if (instrlen == 2 && ival.l == 0)
```
The late assembler replaces a *long* branch whose target is the next instruction
with two NOPs. The v102a-era assembler only did that under `didorg`. The game
contains the real `6000 0002`, so the unconditional substitution had to go.
Both shipped AS68.PRG binaries have the late behaviour and cannot produce the
game's bytes with any flag combination — this is why we build our own assembler.

### 2. `as/dir.c` — `-a` broke every data directive (11 sites)
```c
- if (itype != ITCN)
+ if (itype != ITCN && itype != ITCW)
```
With `-a`, the tokeniser retypes small constants as word-sized (`ITCW`), but the
directive handlers (`dc`, `ds`, `dcb`, `org`, `equ`, …) only accepted `ITCN` and
rejected them with "undefined symbol". Every `.dc.b` in a string literal failed.
Widening the accepted type in all 11 checks fixes it.

### 3. `cgen/canon.c` — `harder()`: register priority is ASYMMETRIC
```c
- if (ISREG(ntp))            return 0;
+ if (ISREG(ntp) && ISDREG(ntp->t_reg)) return 0;
- if (ISREG(tp))             return 1;      /* removed entirely */
```
Stock `harder()` forces a register operand leftmost in commutative expressions.
The game's compiler keeps a register that is **already leftmost** in place but
never **promotes** one from the right. Consequences, both observable:
`auto + register` stays in source order (`move.w -16(fp),-(sp); move.w d4,d0;
add.w d0,(sp)`), while `register != auto` still compares straight into the
register (`cmp.w -18(fp),d4`) — which is why the first clause must stay.
The `ISDREG` restriction stops address registers (the frame pointer) from being
promoted; the game evaluates the index first and emits `adda.l a6,ax` last
(55 occurrences of `adda.l fp` in the game text, zero `movea.l fp`).

Three variants were built and measured over the whole corpus:
both clauses -> f19316/f1a792/f1b0e0 fail; neither clause -> f376a fails and
every register-vs-memory relational breaks; **only the first clause -> 0 diffs.**
Do not "simplify" this function.

### 4. `cgen/sucomp.c` — `&global` ranks as an address CONSTANT
```c
  case ADDR:
      su = sucomp(ltp, nregs, flag);
+     if (su == SU_ADDR) su = SU_CONST;
```
So `sndsave[i] = x` evaluates the index first and then adds the base
(`adda.l #_sndsave,a0`), instead of loading the base first.

### 5. `cgen/codegen.c` — index register class for `arr[i]`
```c
- xr = codegen(xtp, FORREG, AREG(r));
+ xr = codegen(xtp, FORREG, r);
```
For `INDR(ADD(expr, &global))` the array base belongs in a **data** register
(`move.l #_tab,d1; op (a0,d1.l)`), not an address register.

### 6. `cgen/codegen.c` — subscripts containing a CALL
```c
+ } else if (rtp->t_op == ADDR && lflag && ltp->t_su >= SU_VHARD) {
+     r = codegen(tp->t_left, FORREG, AREG(reg));
+     if (ISDREG(r)) outmovr(r, AREG(r), ltp);
+     tp = snalloc(type, AUTO, (int32_t) off, 0, 0);
+     tp->t_reg = AREG(r);
```
When the subscript expression contains a function call (`tab[f(x)]`), the game's
compiler computes the whole address into an address register
(`adda.l #_tab,a0; (a0)`) rather than using the indexed form. Non-call
subscripts keep the indexed form — the patch matches the game in both cases.

### 7. `cgen/smatch.c` — zero into an ADDRESS register is `clr.l`
Two sites (the `CLR` skeleton token, and the `OP`/`AOP` mnemonic path for
`I_CLR`). Loading zero into an address register must emit `clr.l`, which `as68`
then turns into `suba.l An,An` (`93c9`); the word form gives `suba.w` (`92c9`).
Seen in `scrptr[scr_idx = 0]`. The lookahead has to skip the optional `TLEFT`
token, because the skeleton is `CLR, TLEFT, ' ', CR`.

### 8. `cgen/smatch.c` — `T_UCHAR` must not match `unsigned int`
```c
+ case T_UCHAR: return unsignf && type == CHAR;
  case T_UNSN: case T_UANY: case T_ULONG: return unsignf;
```
The `T_UCHAR` load skeletons are a later ("[vlh] 4.2") addition that matched any
unsigned type, so `unsigned int` locals got an unsigned-char load
(`clr d0; move x,d0`) instead of a plain move. The game has `unsigned` locals —
they are what produce the `bcc/bls/bhi` comparisons in the four line-of-sight
scanners — so this mattered.

### 9. `cgen/smatch.c` — a lost `move` into an address register
```c
- outmovr(sreg, DREG(freg), p);
+ outmovr(sreg, freg, p);
```
When a skeleton wants an operand in an address register but the subtree could
only be computed in a data register (`asl`/`muls`/`divs` cannot target an
A-register), `DREG(freg)` mapped the destination back onto the source register,
`outmovr` saw `r1 == r2` and emitted **nothing** — the value never arrived. The
game emits the `movea.w d0,a0`. This made two functions unreachable from any C
source until it was fixed.

### 10. `cgen/cskels.c` — `ctasg04` uses the NEXT address register
```c
- LEFT, S_INDR,                          ... LOFFSET, '(', CAR, ')',
+ LEFT, S_NEXT | S_INDR,                 ... LOFFSET, '(', NAR, ')',
```
A chained store through a computed address (`a[i] = b[i] = -1;`) used the
current address register; the game uses the next one. Its sibling skeletons
`ctasg03`/`ctasg05` already used `S_NEXT`/`NAR`, so `ctasg04` was the outlier.
Referenced only from `fr_assign[]`, so the change is well scoped.

### 11. `cgen/cskels.c` — new `ctasgz`: chained store of ZERO
```c
+ static char const ctasgz[] = {
+     LEFT, S_NEXT | S_INDR,
+     CLR, TLEFT, ' ', CR, '\n',
+     OP, TLEFT, ' ', CR, ',', LOFFSET, '(', NAR, ')', '\n', 0 };
+ { SU_ANY | T_ANY | T_INDR, SU_ZERO | T_INT,  ctasgz },
+ { SU_ANY | T_ANY | T_INDR, SU_ZERO | T_LONG, ctasgz },
```
`*p = *q = *r = *s = 0;` loaded the value with `move #0,d0`, which `as68`'s
`tryquick` turns into `moveq #0,d0` (`7000`). The game has `clr.w d0` (`4240`).
Stock `fr_assign[]` has no zero-specialised entry, so one was added ahead of the
generic `ctasg04` rows. Both archived C168.PRG binaries emit the `moveq` form,
so the game used a revision that had this entry and later lost it.

---

### 12. `cpp/macro.c` — predefine `__ALCYON__` (byte-neutral)

`install("Newlabel", ...)` / `install("Label", ...)` were the preprocessor's
only built-in defines, so `__ALCYON__` was undefined. The real compiler does
define it: cp68's OWN `main.c` guards its Alcyon inline assembly with
`#ifdef __ALCYON__`, which can only work if the compiler predefines it.

Added `dinstall("__ALCYON__", (const char *)0)` beside the other built-ins
(a NULL definition means the usual value 1).

Why it matters here: resource-editor exports pick their compiler-specific
spelling from it. ORCS's `.RSH` chooses

    #ifdef __ALCYON__
    #  define C_UNION(x) x

and otherwise falls back to `#define C_UNION(x) (_LONG_PTR)(x)` — a CAST,
which Alcyon cannot evaluate inside a static initializer ("illegal structure
operation" on every OBJECT row). With the define in place `src/RSTEST.RSH`
compiles as the editor emitted it.

Byte-neutral: it only adds a preprocessor symbol. Verified by rebuilding all
14 modules after the change.

## D. `SSIZE` 8 -> 32 — identifier length (byte-neutral, deliberate)

`cpp/preproc.h`, `parser/icode.h`, `cgen/icode.h`.

Stock Alcyon truncates **all** identifiers to 8 characters, including locals and
struct members, and a collision only prints "redeclaration" while generating
**wrong code** (two locals silently sharing one frame slot). Raising the
compiler-internal limit lets locals, parameters and struct fields carry the full
descriptive names from the ANSI reference. Verified byte-neutral: the whole
corpus still builds byte-identical.

This does **not** lift the limit on external symbols: the DRI object format has
an 8-byte symbol name field and `c168` emits `_` + identifier, so external names
still get only **7 significant characters**, and `as68` truncates them silently
with no error. Externals must therefore be unique within 7 characters.

---

## E. What was NOT patched, and why it matters

Two problems that looked like compiler bugs were not:

- **The library member order** (575 bytes in `0x1b963..0x1c00d`) was the wrong
  **linker**: our `ALN.PRG` is dated Nov 1990, the game is a 1987 build, and ALN
  emitted the AESBIND members in exactly the reverse order. The fix was to use
  the 1985 CP/M-68K chain the devkit itself documents — `LINK68` + `RELMOD` —
  which produces an exact text segment. No compiler change involved.
- **The BSS layout** is decided by `LINK68`'s common-symbol allocator: a
  32-bucket chained hash table, `bucket = ((sum of the 8 name bytes) & 62) >> 1`,
  chains in insertion order. That makes the BSS layout depend on the *spelling*
  of identifiers — a property of the linker, not the compiler.
