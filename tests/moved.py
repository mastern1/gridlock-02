#!/usr/bin/env python3
"""moved.py REPO [BASE]: which statements of REPO differ from the commit BASE (default: HEAD) apart from having moved, being indented or wrapped differently.
Prints the statements that are gone and the ones that are new; everything not printed is the same text somewhere else."""
import re, subprocess, sys, collections
R = sys.argv[1]; B = sys.argv[2] if len(sys.argv) > 2 else 'HEAD'
g = lambda *a: subprocess.run(['git', '-C', R, *a], capture_output=True, text=True).stdout
T = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'|//[^\n]*|/\*.*?\*/|[A-Za-z_]\w*|[0-9][\w.]*|\.\d\w*|\S', re.S)
def statements(t):
    out, cur, depth = [], [], 0
    for m in T.finditer(re.sub(r'"\s*\n\s*"', '', t)):
        k = m.group(0)
        if k.startswith(('//', '/*')): out.append(re.sub(r'\s+', ' ', k).strip()); continue
        cur.append(k)
        if k == '(': depth += 1
        elif k == ')': depth -= 1
        if (k == ';' and depth <= 0) or k in '{}': out.append(' '.join(cur)); cur = []; depth = 0 if k == '{' else depth
        if depth < 0: depth = 0
    if cur: out.append(' '.join(cur))
    return out
files = g('diff', '--name-only', B, '--', 'src').split()
a, b = collections.Counter(), collections.Counter()
for f in files:
    a.update(statements(g('show', f'{B}:{f}')))
    try: b.update(statements(open(f'{R}/{f}').read()))
    except FileNotFoundError: pass
gone, new = a - b, b - a
trivial = lambda s: s in ('}', '{', ';', '} ;', 'else {') or s.startswith('# include')
print(f'{len(files)} files, {sum(a.values())} statements before; gone {sum(n for s, n in gone.items() if not trivial(s))}, new {sum(n for s, n in new.items() if not trivial(s))}')
for t, c in (('-', gone), ('+', new)):
    for s, n in c.items():
        if not trivial(s): print(t, f'({n}x) ' if n > 1 else '', s[:400], sep='')
