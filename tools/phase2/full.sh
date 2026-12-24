#!/bin/bash
# full.sh X   (in the root of worktree wX): the full check, only one at a time on this machine; a run needs 5 GB of memory
X=$1; S=/tmp/claude-0/s/181549046015/scratchpad
exec 9> $S/full.lock; echo "waiting for the other runs"; flock 9
rm -rf $S/res$X; tests/scenes.sh build/harness $S/res$X; tests/same.sh $S/ref $S/res$X
