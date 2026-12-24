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
cd $R; rm -rf $W/asm; mkdir -p $W/asm
F="$FL -I$R/src"
(find src -name '*.cpp'; ls gridlock.cpp 2>/dev/null || true) | xargs -P 4 -I{} sh -c "CCACHE_NOHASHDIR=1 ccache clang++-18 $F {} -o $W/asm/\$(echo {} | tr / _).s"
python3 $T/asmcmp.py $W/base.s $W/asm/*.s | tee $W/asm.txt; [ ${PIPESTATUS[0]} = 0 ] || grep -q "different 0, missing 0" $W/asm.txt
cmake -B build -G Ninja -DGRIDLOCK_TESTS=ON -DCMAKE_CXX_COMPILER_LAUNCHER=ccache > /dev/null; ninja -C build | tail -1
[ -d $W/ref ] || { echo "no reference in $W/ref"; exit 1; }
rm -rf $W/now; tests/scenes.sh build/harness $W/now; tests/same.sh $W/ref $W/now
