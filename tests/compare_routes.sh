#!/bin/bash
# Compare two tests/route90.sh outputs: count lines, ATRAC errors and frames (identical or how many pixels differ).
a=$1; b=$2
echo "count lines differing: $(diff <(grep 'vblank [0-9]* lists' "$a/run.log") <(grep 'vblank [0-9]* lists' "$b/run.log") | grep -c '^<')"
echo "ATRAC decode errors: $(grep -c 'Sound Unit' "$a/run.log") vs $(grep -c 'Sound Unit' "$b/run.log"); refused adds: $(grep -c 'refused' "$a/run.log") vs $(grep -c 'refused' "$b/run.log")"
same=0; diffn=0
for f in $(ls "$a/shots"); do if cmp -s "$a/shots/$f" "$b/shots/$f"; then same=$((same+1)); else diffn=$((diffn+1)); echo "  differs: $f"; fi; done
echo "frames identical $same, differing $diffn"
