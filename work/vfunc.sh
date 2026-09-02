#!/bin/bash
# Verify a standalone function file: compile natively, masked-diff vs game text.
# Usage: ./vfunc.sh SRC.C 0xGAMEOFF   (SRC.C in src/; artifacts in build/obj/<base>/)
set -e
cd "$(dirname "$0")"
NT=$(pwd)/build/bin
SRC=$1; OFF=$2
BASE=$(basename "$SRC" .C)
rm -rf build/obj/$BASE
mkdir -p build/obj/$BASE
cp "src/$SRC" build/obj/$BASE/M.C
cp src/*.H src/*.HRD build/obj/$BASE/ 2>/dev/null || true   # game headers
cp include/*.H build/obj/$BASE/ 2>/dev/null || true   # Atari DK system headers
cd build/obj/$BASE
$NT/cp68 M.C M.I
$NT/c068 M.I M.1 M.2 M.3 -f
$NT/c168 M.1 M.2 M.S
$NT/as68 -a -n -u M.S
cd ../../..
python3 objcmp.py build/obj/$BASE/M.O "$OFF"
