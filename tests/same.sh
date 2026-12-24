#!/bin/bash
# same.sh DIR DIR: did two runs of scenes.sh give the same worlds, pictures, saves and sound? (Sound may differ by one step of 65536: what the compiler
# works out beforehand is rounded differently from what the program works out.)
bad=0; n=0
for t in a b m1 m2 s p j; do
  diff <(grep "^part\|world\|audio\|^monkey\|^save\|^exit" "$1/$t.txt") <(grep "^part\|world\|audio\|^monkey\|^save\|^exit" "$2/$t.txt") || { echo "the state differs in $t"; bad=1; }
  grep -q "^exit 0" "$2/$t.txt" || { echo "$t failed"; bad=1; }
done
for f in "$1"/*/*.png "$1"/*/save.txt; do
  if cmp -s "$f" "$2/${f#$1/}"; then n=$((n + 1)); else echo "differs: ${f#$1/}"; bad=1; fi
done
python3 - "$1/s/x.wav" "$2/s/x.wav" <<'E2' || { echo "the sound differs"; bad=1; }
import array, sys, wave
a, b = (array.array('h', wave.open(f).readframes(10 ** 9)) for f in sys.argv[1:])
sys.exit(len(a) != len(b) or len(a) < 1000 or max(abs(x - y) for x, y in zip(a, b)) > 1)
E2
[ $bad = 0 ] && echo "same: $n files, $(cat "$1"/*.txt | grep -c world) states of the world, sound, $(cat "$1"/p/parts.txt | wc -l) parts"
exit $bad
