#!/bin/bash
# scenes.sh HARNESS DIR: plays everything the test program can play and puts pictures, sound, the save file and the state of the world into DIR.
# Takes about three minutes and 5 GB of memory. same.sh compares two such folders.
[ -x "$1" ] && [ -n "$2" ] || { echo "usage: scenes.sh HARNESS DIR"; exit 1; }
P=$(realpath "$1"); D=$(realpath -m "$2"); mkdir -p "$D"/{a,b,m1,m2,s,p,j}
# SOFT=1: drawn by the processor (Mesa llvmpipe) instead of the graphics card: a few minutes, but the same picture to the last bit in every run.
[ -n "$SOFT" ] && export __EGL_VENDOR_LIBRARY_FILENAMES=/usr/share/glvnd/egl_vendor.d/50_mesa.json LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe
export LP_NUM_THREADS=$([ -n "$SOFT" ] && echo $(( $(nproc) / 5 + 1 )) || echo 1) SDL_AUDIO_DRIVER=dummy XDG_DATA_HOME="$D/xdg"
S="--size 480x270"
{ "$P" --out "$D/a" $S title skate ollie walk drive crash > "$D/a.txt" 2>&1; echo "exit $?" >> "$D/a.txt"; } &
{ "$P" --out "$D/b" $S night moto bridge replay pause map > "$D/b.txt" 2>&1; echo "exit $?" >> "$D/b.txt"; } &
{ "$P" --out "$D/m1" --no-draw --monkey 300 --seed 1 > "$D/m1.txt" 2>&1; echo "exit $?" >> "$D/m1.txt"
  "$P" --out "$D/s" --no-draw --audio "$D/s/x.wav" title > "$D/s.txt" 2>&1; echo "exit $?" >> "$D/s.txt"; } &
{ "$P" --out "$D/m2" --no-draw --monkey 300 --seed 2 > "$D/m2.txt" 2>&1; echo "exit $?" >> "$D/m2.txt"
  "$P" --out "$D/j" --no-draw --jobs > "$D/j.txt" 2>&1; echo "exit $?" >> "$D/j.txt"
  "$P" --out "$D/p" --size 480x270 --parts > "$D/p.txt" 2>&1; echo "exit $?" >> "$D/p.txt"; } &
wait
bad=0
for t in a b m1 m2 s p j; do grep -q '^exit 0' "$D/$t.txt" || { echo "$t failed, see $D/$t.txt"; bad=1; }; done
exit $bad
