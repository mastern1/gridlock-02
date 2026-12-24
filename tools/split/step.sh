#!/bin/bash
# step.sh N: moves the sections 1..N of phase 1's gridlock.cpp into src/, builds, and compares with phase 1: every function's machine code, pictures, worlds, sound
set -e
N=$1; R=$(cd "$(dirname "$0")/../.." && pwd); W=${WORK:?where to put temporary files}; T=$R/tools/split; BASE=a1879ca
FL="-std=c++17 -O0 -S -w -Xclang -disable-llvm-passes -fno-pic -fno-exceptions -fno-threadsafe-statics -fno-ident $(pkg-config --cflags sdl3 cairo freetype2)"
mkdir -p $W
if [ ! -f $W/base.pkl ]; then
  git -C $R show $BASE:gridlock.cpp > $W/base.cpp
  python3 $T/analyse.py $W/base.cpp $W/base.pkl $(pkg-config --cflags cairo freetype2) > /dev/null & clang++-18 $FL $W/base.cpp -o $W/base.s & wait
fi
CUT=$(python3 -c "import sys; sys.path.insert(0, '$T'); from config import SECTIONS as S; print(next((l for l, n, t in S if n == $N + 1), 0))")
python3 $T/split.py $W/base.cpp $W/base.pkl $R $CUT
[ -d $W/ref ] || { echo "no reference in $W/ref"; exit 1; }
cd $R; rm -rf $W/asm $W/now; mkdir -p $W/asm
F="$FL -I$R/src"
compare() {
  (find src -name '*.cpp'; ls gridlock.cpp 2>/dev/null || true) | xargs -P 2 -I{} sh -c "ccache clang++-18 $F {} -o $W/asm/\$(echo {} | tr / _).s" || return 1
  python3 $T/asmcmp.py $W/base.s $W/asm/*.s > $W/asm.txt || true; cat $W/asm.txt; grep -q "different 0, missing 0" $W/asm.txt
}
compare & C=$!
cmake -B build -G Ninja -DGRIDLOCK_TESTS=ON -DCMAKE_CXX_COMPILER_LAUNCHER=ccache > /dev/null; ninja -j3 -C build > $W/build.txt || { grep -A5 "error" $W/build.txt | head -40; exit 1; }
if grep -q "warning:" $W/build.txt; then grep "warning:" $W/build.txt | sort | uniq -c | head; fi
wait $C || { echo "the machine code differs"; exit 1; }
exec 9> ${LOCK:-$W/lock}; flock 9; tests/scenes.sh build/harness $W/now; flock -u 9; tests/same.sh $W/ref $W/now
