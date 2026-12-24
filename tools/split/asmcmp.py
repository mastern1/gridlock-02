#!/usr/bin/env python3
"""Is every function still the same machine code? asmcmp.py ONE.s SPLIT.s...   (all made with clang -S -O0)
Names of labels, strings and constants differ from file to file, so they are replaced by what they stand for."""
import sys, re, subprocess, collections, hashlib, os
from concurrent.futures import ProcessPoolExecutor
def parse(f):
    lab, fun, cur, name = {}, {}, None, None   # label -> data lines, function -> code lines
    code = False
    for l in open(f, encoding='latin-1'):
        l = l.rstrip('\n')
        m = re.match(r'([.\w$"@][^\s:]*):', l)
        s = l.strip()
        if m and not l.startswith(('.LBB', '.Ltmp', '.Lfunc', '.LFB')):
            n = m.group(1)
            if code and not n.startswith('.'): name = n; cur = fun.setdefault(n, [])
            else: cur = lab.setdefault(n, []); name = None
            continue
        if s.startswith('.section') or s in ('.text', '.data', '.bss'): code = '.text' in s; cur = None if not code else cur; continue
        if s.startswith('.type') and '@function' in s: code = True; continue
        if cur is None or s.startswith(('#', '.p2align', '.globl', '.weak', '.size', '.type', '.hidden', '.cfi', '.Lfunc', '.Ltmp', '.addrsig', '.ident', '.local', '.comm')) or not s:
            if not re.match(r'\.LBB', l): continue
        cur.append(re.sub(r'\s*#.*', '', s) if '"' not in s else s)
    memo = {}
    def data(n, d=0):
        if n not in memo:
            memo[n] = '?'
            memo[n] = '{' + hashlib.md5('|'.join(fix(x, d + 1) for x in lab.get(n, ['none']) if re.match(r'\.(ascii|asciz|string|long|quad|byte|short|word|zero|value|octa)', x)).encode()).hexdigest()[:10] + '}'
        return memo[n]
    def fix(x, d=0):
        x = re.sub(r'\.LBB\d+_', '.LBB_', x)
        x = re.sub(r'\.L(?!BB)[\w.$]+|(?<![\w.])__const\.[\w.$]+|(?<![\w.])\.L[\w.]+', lambda m: data(m.group(0), d) if m.group(0) in lab else m.group(0), x)
        x = re.sub(r'\b(__cxx_global_var_init|__cxx_global_array_dtor|\w+\.init|switch\.table[\w.]*)(\.\d+)+', r'\1', x)
        x = re.sub(r'(_Z\w+?)\.\d+\b', r'\1', x).replace('$_Z', '$ _Z')
        return x
    out = {}
    for n, b in fun.items(): out.setdefault(re.sub(r'(\.\d+)+$', '', n), []).append('\n'.join(fix(x) for x in b))
    return out
def dem(texts):
    p = subprocess.run(['c++filt'], input='\n\x01\n'.join(texts), text=True, capture_output=True).stdout
    return p.split('\n\x01\n')
def load(fs):
    r = collections.defaultdict(set)
    with ProcessPoolExecutor(4) as ex:
        for o in ex.map(one, fs):
            for n, b in o: r[n].add(b)
    return r
def one(f):
    o = parse(f); L = [(n, b) for n, bs in o.items() for b in bs]
    t = dem([n + '\n' + b for n, b in L])
    return [tuple(norm(x).split('\n', 1)) if '\n' in x else (norm(x), '') for x in t]
def norm(t):
    t = t.replace('\n\n', '\n').replace(' [clone .isra.0]', '')
    t = re.sub(r'_ZNSt5tupleI[\w$]+', '_ZNSt5tuple', t)   # too long for c++filt
    t = re.sub(r'\{unnamed type#\d+\}', 'LAMBDA', t.replace('[abi:cxx11]', '').replace('$ ', '$').replace("'lambda'", '{lambda}'))
    # a helper without a name is called {lambda(types)#1} in a class and $_0 outside of one
    out, i = '', 0
    while True:
        j = t.find('{lambda(', i)
        if j < 0: return re.sub(r'LAMBDA::~\w+\(', 'LAMBDA::~(', re.sub(r'LAMBDA::(\w+)\(', lambda m: 'LAMBDA::(' if m.group(1) != 'operator' else m.group(0), re.sub(r'\$_\d+', 'LAMBDA', out + t[i:])))
        k = t.find('#', j); d = 0
        for k in range(j, len(t)):
            d += (t[k] == '{') - (t[k] == '}')
            if not d: break
        out += t[i:j] + 'LAMBDA'; i = k + 1
if __name__ == '__main__':
    A, B = load([sys.argv[1]]), load(sys.argv[2:])
    skip = re.compile(r'^(__cxx_global|_GLOBAL__|std::|__gnu|main$|__clang|void std::|bool std::|decltype|.* std::)')
    gone = [n for n in A if n not in B and not skip.match(n)]; diff = [n for n in A if n in B and not A[n] & B[n]]; extra = [n for n in B if n not in A and not skip.match(n)]
    mixed = [n for n in A if n in B and A[n] != B[n] and n not in diff and not skip.match(n)]
    codes = {}
    for n in extra: codes.setdefault(frozenset(B[n]), []).append(n)
    for n in list(gone):              # the same code under another name
        for k, v in codes.items():
            if A[n] <= k: gone.remove(n); extra.remove(v[0]); break
    print(f'{len(A)} functions in one file, {len(B)} in the modules; same {sum(1 for n in A if n in B and A[n] == B[n])}, different {len(diff)}, missing {len(gone)}, new {len(extra)}, ambiguous {len(mixed)}')
    for t, L in (('DIFFERENT', diff), ('MISSING', gone), ('NEW', extra), ('AMBIGUOUS', mixed)):
        for n in L[:int(os.environ.get('N', 12))]: print(' ', t, n[:150])
    for n in diff[:int(os.environ.get('SHOW', 0))]:
        import difflib
        print('-----', n)
        for l in list(difflib.unified_diff(sorted(A[n])[0].split('\n'), sorted(B[n])[0].split('\n'), lineterm='', n=0))[:14]: print('   ', l[:170])
    sys.exit(bool(diff or gone or extra))
