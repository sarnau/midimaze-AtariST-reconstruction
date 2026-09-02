#!/bin/bash
# Headless Hatari runner. Expects build/drive/BUILD.TXT to be prepared.
# The GEMDOS drive is assembled under build/ so nothing generated lands
# in the persistent tree (lib/ holds the read-only inputs).
# Usage: ./build.sh [max_seconds]
cd "$(dirname "$0")"
MAX=${1:-120}
TOS=$(/bin/ls /opt/homebrew/Cellar/hatari/*/Hatari.app/Contents/Resources/tos.img | head -1)
rm -f build/drive/DONE build/drive/BUILD.RES
hatari --harddrive build/drive --tos "$TOS" --conout 2 --sound off --fast-forward on \
       --confirm-quit false --statusbar false --screenshot-dir /tmp \
       > build/hatari.log 2>&1 &
HPID=$!
for i in $(seq 1 $((MAX*10))); do
    [ -f build/drive/DONE ] && break
    sleep 0.1
done
kill $HPID 2>/dev/null; wait $HPID 2>/dev/null
if [ ! -f build/drive/DONE ]; then echo "TIMEOUT: no DONE sentinel"; exit 1; fi
python3 - << 'EOF'
import struct
try:
    d = open('build/drive/BUILD.RES','rb').read()
    codes = [struct.unpack('>l', d[i:i+4])[0] for i in range(0, len(d), 4)]
    print('Pexec results:', codes)
    exit(1 if any(c != 0 for c in codes) else 0)
except FileNotFoundError:
    print('no BUILD.RES'); exit(1)
EOF
