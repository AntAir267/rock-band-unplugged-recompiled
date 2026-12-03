#!/bin/sh
# The 90 s Quickplay check: build against a toolkit tree and run the scripted route headless, frames every 60 vblanks.
#   tests/route90.sh TOOLKIT_DIR OUT_DIR       e.g. tests/route90.sh third_party/antstation work/route-pinned
# Fresh save each time; keys: autosave yes, logos, title, How to Play, Quickplay, "Learn to play? No", song list,
# difficulty, the song (a random pick, so compare runs of the same build settings only). Compare two OUT_DIRs with
# tests/compare_routes.sh.
set -e
tk=$1; out=$2
[ -d "$tk/psp" ] || { echo "no toolkit at $tk"; exit 2; }
mkdir -p "$out/shots"
rm -f gen/stamp                         # regenerate with this toolkit's translator
make --no-print-directory ANTSTATION="$tk" O="$out/build" JOBS="${T7_JOBS:-4}" > "$out/make.log" 2>&1
keys="200:4000,208:0,500:4000,508:0,800:4000,808:0,1100:4000,1108:0,1400:4000,1408:0,1600:4000,1608:0,1800:40,1808:0,1830:4000,1838:0,2100:4000,2108:0,2400:4000,2408:0,2700:4000,2708:0"
rm -rf "$out/user"
RBU_KEYS="$keys" RBU_ATRAC_DEBUG=1 timeout 600 "$out/build/rbu" --test --headless --secs 90 --hang 580 --shot-every 60 "$out/shots" --user "$out/user" > "$out/run.log" 2>&1 || true
echo "$out: $(ls "$out/shots" | wc -l) frames, $(grep -c 'vblank [0-9]* lists' "$out/run.log") count lines, $(grep -c 'Sound Unit' "$out/run.log") ATRAC decode errors"
