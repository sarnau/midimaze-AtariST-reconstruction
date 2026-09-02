#!/bin/bash
# Link with the PERIOD-CORRECT 1985 toolchain: LINK68 + RELMOD, per the devkit's
# own LINKAP.BAT ("link68 [u] X.68k=apstart,X,vdibind,aesbind ; relmod X").
#
# Why: our ALN.PRG is dated Nov-1990 but MIDI Maze is a 1987 build. ALN emits
# the AESBIND members in exactly the REVERSE order of the original binary, which
# is the entire remaining text difference (575 bytes in 0x1b963..0x1c00d).
# LINK68 is the linker the game was almost certainly built with.
set -e
cd "$(dirname "$0")"

# assemble a throwaway GEMDOS drive under build/ from the read-only lib/
rm -rf build/drive && mkdir -p build/drive
cp -R lib/. build/drive/
LIST=""; TAIL=""
while read -r name off; do
    [ -z "$name" ] && continue
    case "$name" in \#*) continue;; esac
    if [ -f "src/$name.S" ]; then ./verify_asm.sh "$name.S" "$off" > /dev/null
    else ./vfunc.sh "$name.C" "$off" > /dev/null; fi
    printf '%d %s build/obj/%s/M.O\n' "$((off))" "$name" "$name"
done < modules.txt | sort -n > /tmp/objorder68.txt

i=0
while read -r off name obj; do
    tgt=$(printf 'L%03d.O' "$i")
    cp "$obj" "build/drive/$tgt"
    base=${tgt%.O}
    # modules at/after 0x1c016 sit AFTER the libraries in the original
    # layout, so they go on the tail of the link line (address order).
    if [ "$off" -ge 114710 ]; then TAIL="$TAIL,$base"; else LIST="$LIST,$base"; fi
    i=$((i+1))
done < /tmp/objorder68.txt
echo "linking $i objects with LINK68"

# LINK68 syntax: [options] output=in1,in2,...   (no .O extension needed)
CMD="[u] MM.68K=APSTART${LIST},OSBIND,AESBIND,VDIBIND,GEMLIB,LIBF${TAIL}"
echo "cmd (${#CMD} chars): $CMD"
if [ ${#CMD} -gt 126 ]; then echo "WARNING: over the 128-byte GEMDOS limit"; fi
printf 'C:\\LINK68.PRG|%s\r\nC:\\RELMOD.PRG|MM\r\n' "$CMD" > build/drive/BUILD.TXT
./build.sh 300 || true
cp -f build/drive/MM.PRG build/MM.PRG 2>/dev/null || true
ls -la build/MM.PRG 2>/dev/null || true
python3 - << 'EOF'
import struct, os
if not os.path.exists('build/MM.PRG'):
    print('no MM.PRG produced'); raise SystemExit(0)
def load(p):
    d=open(p,'rb').read()
    t,da,b,s=struct.unpack('>LLLL',d[2:18])
    text=d[28:28+t]; data=d[28+t:28+t+da]; rel=d[28+t+da+s:]
    off=struct.unpack('>L',rel[:4])[0]; R=[]
    if off or rel[:4]!=b'\0\0\0\0':
        R.append(off); i=4
        while i<len(rel):
            bb=rel[i]; i+=1
            if bb==0: break
            if bb==1: off+=254
            else: off+=bb; R.append(off)
    return text,data,R,(t,da,b)
at,ad,ar,ah=load('build/MM.PRG'); gt,gd,gr,gh=load('MIDIMAZE_ORIG.PRG')
print(f'linked: text={ah[0]} data={ah[1]} bss={ah[2]}')
print(f'game  : text={gh[0]} data={gh[1]} bss={gh[2]}')
m=bytearray(len(gt))
for r in set(ar)|set(gr):
    if r+4<=len(m): m[r:r+4]=b'\1\1\1\1'
d1=[i for i in range(min(len(at),len(gt))) if not m[i] and at[i]!=gt[i]]
print(f'TEXT outside relocs: {len(d1)}' + (f'  {hex(d1[0])}..{hex(d1[-1])}' if d1 else '  == EXACT =='))
EOF
