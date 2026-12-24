#!/bin/bash
# all.sh FROM TO: one section after the other, each committed and pushed when all checks passed
cd /home/user/gridlock-02; export WORK=/tmp/claude-0/s/181549046015/scratchpad/step LOCK=/tmp/claude-0/s/181549046015/scratchpad/full.lock
for N in $(seq $1 $2); do
  t0=$(date +%s); echo "=== section $N"
  if ! tools/split/step.sh $N > $WORK/log$N.txt 2>&1; then echo "STOPPED at $N"; tail -30 $WORK/log$N.txt; exit 1; fi
  grep "^files\|functions in\|NOTE\|CIRCLE\|warning:\|^same" $WORK/log$N.txt
  T=$(python3 -c "import sys; sys.path.insert(0,'tools/split'); from config import SECTIONS as S; print(next(t for l,n,t in S if n==$N).lower())")
  python3 - $N "$T" <<'E2'
import re,sys
n=int(sys.argv[1]); p='.claude/progress.md'; s=open(p).read()
s=re.sub(r'- Sections moved:.*', f'- Sections moved: 1 to {n} of 24 (last: {sys.argv[2]}); every step compared with phase 1, all the same.', s)
s=re.sub(r'- \*\*Next step:\*\*.*', f'- **Next step:** section {n+1}.' if n<24 else '- **Next step:** remove the tool, tidy build file, README and the map in CLAUDE.md.', s)
open(p,'w').write(s)
E2
  rm -rf tools/split/__pycache__; git add -A
  NEW=$(git diff --cached --name-status | awk '$1=="A"{print $2}' | sed 's#^src/##; s#\.[a-z]*$##' | sort -u | tr '\n' ' ' | fold -s -w 100)
  git commit -qF - <<E3
Move section $N ($T) out of gridlock.cpp

New modules: $NEW
Code unchanged: same machine code per function, pictures, worlds and sound as phase 1.

Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_0177L7DFw19HaLdZm5skFYnc
E3
  for i in 1 2 3 4; do git push -q origin claude/phase-2-modules 2>/dev/null && break; sleep $((2**i)); done
  echo "committed $(git log --oneline | head -1) after $(( $(date +%s) - t0 )) s, gridlock.cpp $(wc -l < gridlock.cpp 2>/dev/null) lines"
done
