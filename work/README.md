# MIDI Maze — byte-identical source reconstruction

`./ntools/build.sh && ./verify_all.sh && ./link68.sh`
produces `hd/MM.PRG`, byte-for-byte identical to the shipped `MIDIMAZE.PRG`
(132496 bytes, sha256 77d321b2…fd19).

## Layout
    src/            the reconstruction: 11 C modules + 2 assembler modules
                    PLAYER.H   the shared 132-byte per-player record, included
                    by the 7 modules that touch player_data[].  Field OFFSETS
                    are load-bearing (they are what the binary addresses);
                    field NAMES never reach the object file and are free.
                    The header declares NO variables on purpose - .bss layout
                    depends on per-module declaration order (see BSS.NOTES).
                    M1 DRAW2D DRONE AESINIT RSCMAZE DRAWWALL FASTMATH
                    HAPPYIND DRAW3D DRAWSHAP GAMELOGI  +  PLOT.S COPYPROT.S ASM2.S
                    BSS.NOTES  — REQUIRED READING before editing any global:
                    LINK68 allocates .bss by hashing identifier NAMES, so most
                    common names were perturbed to hit their bucket. The
                    authoritative name is the trailing comment on each
                    declaration. Renaming a global changes the .bss layout and
                    breaks byte-identity. It also lists the few symbols whose
                    identity is unrecoverable.
    ntools/src/     the patched period Alcyon toolchain (SOURCE only)
                    cpp parser cgen as68build (+ optimize, unused)
    lib/            read-only link inputs: LINK68 + RELMOD (1985), APSTART.O,
                    OSBIND.O, the AESBIND/VDIBIND/GEMLIB/LIBF libraries, and
                    AUTO/RUNNER.PRG which drives them headless under Hatari
    modules.txt     module -> game text address (drives every script)

    build/          EVERYTHING GENERATED - safe to delete at any time
                    bin/     the built cp68/c068/c168/as68
                    obj/     one directory per module, with its .O
                    drive/   throwaway GEMDOS drive (a copy of lib/ plus the
                             numbered objects and the linker command file)
                    MM.PRG   the result: byte-identical to MIDIMAZE.PRG
                    hatari.log

## Scripts
    ntools/build.sh   rebuild cp68/c068/c168/as68 from ntools/src
    vfunc.sh F.C ADDR compile one C module, diff its text against the game
    verify_asm.sh F.S ADDR   same for an assembler module
    verify_all.sh     every module in modules.txt   -> must say 0 diffs
    linkcheck.py      cross-module symbol consistency (unresolved names,
                      7-char collisions, split globals, .globl without a
                      definition) — catches what verify_all cannot
    link68.sh         full link with the 1985 chain, then diff vs the original
    objcmp.py O ADDR [--data]   masked text/data diff of one object
    mkprg.py          wraps runner.s into lib/AUTO/RUNNER.PRG (the AUTO-folder
                      batch runner that drives LINK68/RELMOD inside Hatari)

## Reference data (do not delete — the build depends on it)
    ../MIDIMAZE.PRG   the shipped binary: the one and only diff target.
                      objcmp.py slices its text/data segments out of the PRG
                      header at run time, so there is no second copy to go
                      stale.
    modules.txt       module -> load address; the build order and the
                      per-module addresses every check compares against
    runner.s          source of lib/AUTO/RUNNER.PRG (via mkprg.py)

## Documents
    BUGS.md              defects in the ORIGINAL game, reproduced not fixed
    LAYOUT.md            how the binary's segments are ordered, how module
                         boundaries were derived, and the two linker facts that
                         decide byte-exactness
    CONVENTIONS.md       Alcyon C codegen reference: what an instruction shape
                         implies about the C that produced it
    COMPILER-PATCHES.md  every toolchain change and why (verified complete)
    REFERENCE-TREE.md    what the ANSI-C reconstruction may and may not be
                         trusted for; the 7-char external-name limit
    src/BSS.NOTES        how the .bss layout was made byte-exact

## Notes
- The shipped PRG is NOT packed, and it is a CRACKED release: the RMP
  fuzzy-bit floppy check at 0x1c016 has its prologue replaced by `st d0; rts`.
- Alcyon C is pre-ANSI (K&R only). External identifiers have 7 significant
  characters; the DRI object format truncates silently past that.
- Do not link with ALN (1990) — it orders library members in reverse of the
  1987 build. Use LINK68 + RELMOD as link68.sh does.

## Headers

    src/M1.H       every cross-module global (M1.C owns all 111 bss commons;
                   the other modules only reference them).  Pulls in PLAYER.H
                   and the two DK headers below.
    src/PLAYER.H   struct PLAYER_DATA, plydaar[] and the game constants
    src/RSTEST.RSH the compiled-in GEM resource, exactly as the RSC editor
                   exports it: rs_strings, rs_frstr, rs_bitblk, rs_frimg,
                   rs_iconblk, rs_tedinfo, rs_object, rs_trindex, rs_imdope,
                   pname.  #included by AESINIT.C -- it must land in that
                   module's data segment, at that position, or the layout
                   moves.  Needs BYTE/WORD/LONG (defined at the include site,
                   not via PORTAB.H, whose DEFAULT collides with the AES
                   object flag) and __ALCYON__, which cp68 predefines.
    src/RSTEST.H   symbolic indices into it, following the editor's rstest.h
    src/PLOT.H     the tables PLOT.S exports to C  (bwfillp, scroffa)
    src/ASM2.H     the table ASM2.S exports to C   (colsetc)

    include/       Atari Developer Kit system headers, used VERBATIM -- do not
                   edit.  OBDEFS.H (OBJECT, TEDINFO, G_*, SELECTED...),
                   GEMDEFS.H (FDB, MFORM, MU_*, WF_*, ARROW...), OSBIND.H
                   (Bconout/Physbase/Fopen... and the bios/xbios/gemdos
                   externs), TOSDEFS.H (CON, MIDI, IKBD, E_CRC...) and
                   VDIBIND.H (the VDI binding declarations).

NOT used, deliberately:

  * GEMBIND.H is the DK's "do-it-yourself GEM binding kit" -- AES opcode
    numbers plus int_in[]/addr_in[] aliases for hand-rolling aes() calls.  Its
    own banner says it is unsupported and recommends the binding libraries,
    which is what the game does: it calls form_alert(), objc_draw(), ... and
    links AESBIND.  Adopting GEMBIND.H would mean rewriting every AES call as
    control-array pokes, which changes the generated code.  There is no
    AESBIND.H anywhere in the kit -- the AES entry points are simply undeclared
    (K&R default int), as they were in 1987.
  * VDIBIND.H (1985) predates v_opnvwk/v_clsvwk/vro_cpyfm; those three are
    declared next to its #include in M1.C and AESINIT.C, with a note.

M1.C must NOT include M1.H: it defines those globals as raw sized byte blobs to
pin the bss layout, while M1.H declares the semantic types the code uses.
See src/BSS.NOTES.
