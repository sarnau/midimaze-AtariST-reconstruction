#!/bin/bash
# Verify an AS68 assembler module: assemble natively, masked-diff vs game text.
# Usage: ./verify_asm.sh SRC.S 0xGAMEOFF
set -e
cd "$(dirname "$0")"
SRC=$1; OFF=$2
BASE=$(basename "$SRC" .S)
rm -rf build/obj/$BASE
mkdir -p build/obj/$BASE
cp "src/$SRC" build/obj/$BASE/M.S
cp src/*.H build/obj/$BASE/ 2>/dev/null || true   # shared headers
(cd build/obj/$BASE && ../../../build/bin/as68 -a -n -u M.S)
python3 objcmp.py build/obj/$BASE/M.O "$OFF"
