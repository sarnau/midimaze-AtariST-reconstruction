#!/bin/bash
# Re-verify every reconstructed module against the game binary.
# Usage: ./verify_all.sh   (reads MODULES table below)
cd "$(dirname "$0")"
PASS=0; FAIL=0; TOTAL=0
while read -r name off; do
    [ -z "$name" ] && continue
    case "$name" in \#*) continue;; esac
    if [ -f "src/$name.S" ]; then
        out=$(./verify_asm.sh "$name.S" "$off" 2>&1 | tail -1)
    elif [ -f "src/$name.C" ]; then
        out=$(./vfunc.sh "$name.C" "$off" 2>&1 | tail -1)
    else
        echo "MISSING src/$name"; continue
    fi
    n=$(echo "$out" | sed -n 's/.*: \([0-9]*\) diff bytes.*/\1/p')
    sz=$(echo "$out" | sed -n 's/.*text \([0-9]*\) bytes.*/\1/p')
    TOTAL=$((TOTAL + ${sz:-0}))
    if [ "$n" = "0" ]; then PASS=$((PASS+1)); printf 'OK   %-8s %6s  %s bytes\n' "$name" "$off" "$sz"
    else FAIL=$((FAIL+1)); printf 'DIFF %-8s %6s  %s\n' "$name" "$off" "$out"; fi
done < modules.txt
echo "----"
echo "$PASS modules byte-exact, $FAIL with diffs; $TOTAL bytes of text verified"
