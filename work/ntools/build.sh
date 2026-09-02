#!/bin/bash
# Rebuild the native (macOS) Alcyon cross-toolchain from the patched sources in
# ntools/src.  These are the portable Alcyon sources from
#   Compiler/Alcyon/alcyon/{cpp,parser,cgen,as,optimize}
# with 9 patches applied that restore the 1986-era code generation MIDI Maze was
# built with (see midimaze-native-toolchain memory / CONVENTIONS.md).
#
# Usage: ./ntools/build.sh      -> writes build/bin/{cp68,c068,c168,as68,optimize}
# (all generated output lives under build/; ntools/src is the persistent source)
set -e
cd "$(dirname "$0")"
SRC=src
OUT=../build/bin
mkdir -p "$OUT"

CFLAGS="-O -w -I. -include compat.h -D_va_alist=,... -D_va_dcl="

echo "building cp68 (preprocessor)"
(cd $SRC/cpp && cc $CFLAGS -o ../../$OUT/cp68 cexpr.c lex.c macro.c main.c)

echo "building c068 (parser)"
(cd $SRC/parser && cc $CFLAGS -o ../../$OUT/c068 \
    decl.c expr.c icode.c init.c interf.c lex.c main.c misc.c node.c \
    putexpr.c stmt.c symt.c tabl.c tree.c klib.c)

echo "building c168 (code generator)"
(cd $SRC/cgen && cc $CFLAGS -o ../../$OUT/c168 \
    interf.c main.c codegen.c canon.c optab.c putexpr.c smatch.c cskels.c \
    sucomp.c tabl.c util.c)

echo "building as68 (assembler)"
(cd $SRC/as68build && cc $CFLAGS -o ../../$OUT/as68 \
    dir.c expr.c list.c main.c misc.c pass1a.c pass2.c symt.c aes.c \
    putchd.c libput.c libget.c)

echo "building optimize (peephole; NOT used for the game build)"
(cd $SRC/optimize && cc -O -w -I. -o ../../$OUT/optimize optimize.c) || true

echo
echo "done. Pipeline:"
echo "  cp68 X.C X.I ; c068 X.I X.1 X.2 X.3 -f ; c168 X.1 X.2 X.S ; as68 -a -n -u X.S"
