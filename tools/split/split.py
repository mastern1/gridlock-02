#!/usr/bin/env python3
"""Cuts gridlock.cpp into modules without retyping a line of code.

  split.py IN.cpp IN.pkl REPO CUT      everything before line CUT (of IN.cpp; 0 = all) goes to REPO/src, the rest stays in REPO/gridlock.cpp

analyse.py has asked Clang where every declaration begins and ends and what it uses. From that follows what a module must show to others (its header) and
what stays private (static, in its .cpp). Bodies are copied as they are; only `static`, default arguments and the class name in front of a method change.
"""
import sys, re, pickle, bisect, os, collections, subprocess
from config import UNITS, FORCE, ANON, HOME, DROP, KEEP_INLINE, GL_H, MANUAL
IN, PKL, REPO, CUT = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
raw = open(IN, 'rb').read()
src = raw.decode('latin-1')          # offsets are bytes; latin-1 keeps them
P = pickle.load(open(PKL, 'rb'))
nl = [0] + [m.end() for m in re.finditer('\n', src)]
line = lambda o: bisect.bisect_right(nl, o)
TOK = re.compile(r'//[^\n]*|/\*.*?\*/|R"(\w*)\(.*?\)\1"|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'', re.S)
def blank(t):                        # the same text with comments and strings blanked out
    return TOK.sub(lambda m: re.sub(r'[^\n]', ' ', m.group(0)), t)
code = blank(src)
MAX_IN_CLASS, MAX_INLINE, MAX_TABLE = 3, 6, 14
ulines = [u[0] for u in UNITS]
if CUT == 0: CUT = 10 ** 9
REST = '@rest'
def unit_at(l): return REST if l >= CUT else UNITS[bisect.bisect_right(ulines, l) - 1][1]
order = {}
for i, u in enumerate(UNITS): order.setdefault(u[1], i)

# ---- top-level pieces ----
class Chunk: pass
chunks = []
for d in P['decls']:
    if chunks and d['a'] < chunks[-1].b:
        c = chunks[-1]; c.d.append(d); c.a = min(c.a, d['a']); c.b = max(c.b, d['b']); continue
    if d['name'] in DROP: continue
    c = Chunk(); c.d = [d]; c.a, c.b = d['a'], d['b']; chunks.append(c)
for c in chunks:
    m = re.search(r'\[\[\w+\]\]\s*$', code[max(0, c.a - 40):c.a])
    if m: c.a -= len(m.group(0))
FUNC = {'FUNCTION_DECL', 'CXX_METHOD', 'CONSTRUCTOR', 'DESTRUCTOR', 'CONVERSION_FUNCTION', 'FUNCTION_TEMPLATE'}
CLASS = {'STRUCT_DECL', 'CLASS_DECL', 'UNION_DECL'}
def tail(o):                         # to the end of the line, with the comment there and its continuation
    e = src.find('\n', o)
    while True:
        n = src.find('\n', e + 1); l = src[e + 1:n]
        if re.match(r'\s{2,}//', l) and not re.match(r'\s*//\s*----', l): e = n
        else: return e
prev = 0
for i, c in enumerate(chunks):
    k = c.d[-1]['kind']
    c.main = next((d for d in c.d if d['kind'] in FUNC), None) or next((d for d in c.d if d['kind'] == 'VAR_DECL'), c.d[0])
    e = c.b
    if c.main['kind'] not in FUNC or not c.main.get('body'):
        m = re.compile(r'\s*;').match(code, e)
        if m: e = m.end()
        elif c.d[0]['kind'] == 'VAR_DECL' and src[c.a:c.a + 4] == 'SAY(': pass
        else: raise SystemExit(f'no ; after line {line(c.a)} {c.main["name"]}')
    else:
        m = re.compile(r'[ ]*;').match(code, e)
        if m: e = m.end()
    c.stop = tail(e)
    assert not code[e:c.stop].strip(), (line(c.a), code[e:c.stop][:80])
    c.lead = src[prev:c.a]
    for n in DROP: c.lead = re.sub(r'\nstatic \w+ ' + n + r'\b[^;]*;', '', c.lead)
    c.i = i
    prev = c.stop
    c.l = line(c.a)
    c.unit = unit_at(c.l)
    c.names = [d['name'] for d in c.d]
    c.unit = HOME.get(c.names[-1], c.unit) if c.unit != REST else REST
    c.kind = 'func' if c.main['kind'] in FUNC else 'var' if c.main['kind'] == 'VAR_DECL' else 'type'
    c.lines = src.count('\n', c.a, c.b) + 1
    c.hdr = False
last_text = src[prev:]
for c in chunks:                      # what is between two pieces may only be comments and preprocessor lines
    for l in blank(c.lead).replace('\\\n', '').split('\n'): assert not l.strip() or l.startswith('#'), (c.l, l)
for a, b in zip(chunks, chunks[1:]):  # an #undef belongs to what came before
    m = re.match(r'\n((?:#undef [^\n]*\n)+)', b.lead)
    a.after = ''
    if m: a.after = '\n' + m.group(1).rstrip(); b.lead = b.lead[m.end() - 1:]
chunks[-1].after = ''
chunks[0].lead = '\n' + chunks[0].lead[chunks[0].lead.rindex('// ====') + 80:].lstrip('=\n')
starts = [c.a for c in chunks]
def chunk_at(o):
    i = bisect.bisect_right(starts, o) - 1
    return chunks[i] if i >= 0 and o < max(chunks[i].stop, chunks[i].b) else None
cls = {c.main['name']: c for c in chunks if c.kind == 'type' and c.main['isdef'] and c.main['kind'] in CLASS}
for c in chunks:                      # the one object of a class stands beside the class, wherever its last method ended up
    t = cls.get(c.main.get('type', '').strip()) if c.kind == 'var' and len(c.d) == 1 and c.lines < 3 else None
    if t and t.unit != c.unit and REST not in (t.unit, c.unit) and t.unit.split('/')[0] == c.unit.split('/')[0]: c.unit = t.unit
# macros that make declarations: all pieces made with one go the same way
macro_of = {}
for c in chunks:
    m = re.match(r'(SAY)\(', src[c.a:c.a + 8]) or re.search(r'\b(CLIP)\(', src[c.a:c.b] if c.kind == 'var' else '')
    if m: macro_of[c.i] = m.group(1)

# ---- functions declared before they are written ----
fwd = {}
defs = {}
for c in chunks:
    if c.main['kind'] == 'FUNCTION_DECL' and c.main['isdef']: defs[(c.main['name'], c.main['type'])] = c
for c in chunks:
    c.fwd_of = None
    if c.main['kind'] == 'FUNCTION_DECL' and not c.main['isdef']:
        t = defs.get((c.main['name'], c.main['type']))
        assert t, ('declared, never written', c.main['name'])
        c.fwd_of = t; t.first = c; fwd[c.i] = t

# ---- class members, nested ones too ----
class Member: pass
members = []
def sig_end(d):
    o = d['loc']
    m = re.compile(r'operator\s*\(\s*\)|operator\s*[^\s(\w]+|operator\s*[\w:]+[\s*&]*|~?\w+').match(code, o)
    o = code.index('(', m.end()); depth = 0
    while True:
        if code[o] == '(': depth += 1
        elif code[o] == ')':
            depth -= 1
            if not depth: break
        o += 1
    m = re.compile(r'[^{:;]*').match(code, o + 1)
    e = m.end()
    while src[e - 1].isspace(): e -= 1
    # a comment between the signature and the body is not part of it
    return o + 1 + len(code[o + 1:e].rstrip())
def collect(c, d, path):
    for k in d['kids']:
        if k['kind'] in FUNC and k['kind'] != 'FUNCTION_TEMPLATE' and k.get('body'):
            m = Member(); m.d = k; m.c = c; m.path = path; m.a, m.b = k['a'], k['b']; m.sig = sig_end(k); m.body = k['body']
            m.lines = src.count('\n', m.a, m.b) + 1; m.unit = unit_at(line(m.a)); m.out = False
            members.append(m); c.members.append(m)
        elif k['kind'] in CLASS and not k['anon']: collect(c, k, path + [k['name']])
for c in chunks:
    c.members = []
    if c.kind == 'type' and c.main['kind'] in CLASS and c.main['isdef']: collect(c, c.main, [c.main['name']])
    if c.kind == 'func' and c.main.get('body') and c.main['kind'] != 'FUNCTION_TEMPLATE': c.sig = sig_end(c.main)
types_in = {}                         # nested types: where declared -> names around it
def nested(d, path):
    for k in d['kids']:
        if k['kind'] in CLASS or k['kind'] in ('ENUM_DECL', 'TYPEDEF_DECL', 'TYPE_ALIAS_DECL'):
            types_in[k['loc']] = path
            if k['kind'] in CLASS: nested(k, path + [k['name']])
for c in chunks:
    for d in c.d:
        if d['kind'] in CLASS: nested(d, [d['name']])

# ---- who uses what ----
uses = collections.defaultdict(list)  # piece -> [(offset, target piece, really a function written later)]
for o, t, k in P['refs']:
    a, b = chunk_at(o), chunk_at(t)
    if a is None or b is None or a is b: continue
    late = False
    if b.fwd_of: b, late = b.fwd_of, b.fwd_of.i > a.i
    elif b.i > a.i:
        if b.main['name'] not in ('Snap',): late = True
    if a is b: continue
    uses[a.i].append((o, b, late))
for u in uses.values(): u.sort(key=lambda x: x[0])
def used(c, a, b): return [(o, t, late) for o, t, late in uses[c.i] if a <= o < b]

# ---- what goes into headers ----
for m in members:
    late = any(l for o, t, l in used(m.c, m.body[0], m.b))
    m.out = (m.lines > MAX_IN_CLASS or late) and m.c.main['name'] not in KEEP_INLINE and m.c.unit not in KEEP_INLINE
def func_inline(c):
    if c.main['kind'] == 'FUNCTION_TEMPLATE': return True
    if hasattr(c, 'first'): return False  # its default arguments stand in the first declaration
    if any(l for o, t, l in used(c, c.sig, c.b)): return False
    return c.lines <= MAX_INLINE or c.unit in KEEP_INLINE
def var_extern(c):
    d = c.main
    return len(c.d) == 1 and c.lines > MAX_TABLE and re.match(r'const char \*', d['type']) is not None
def header_uses(c):                   # what the part of the piece that stands in the header uses
    if c.kind == 'func':
        if not c.main.get('body'): return used(c, c.a, c.b)
        return used(c, c.a, c.b) if func_inline(c) else used(c, c.a, c.sig)
    if c.kind == 'var' and var_extern(c): return used(c, c.a, c.main['loc'])
    gone = [(m.body[0] if m.d['kind'] != 'CONSTRUCTOR' else m.sig, m.b) for m in c.members if m.out]
    return [x for x in used(c, c.a, c.stop) if not any(a <= x[0] < b for a, b in gone)]
moved = [c for c in chunks if c.unit != REST]
queue = []
def show(c):
    if not c.hdr and c.unit != REST: c.hdr = True; queue.append(c)
for c in chunks:
    for o, t, late in uses[c.i]:
        m = next((m for m in c.members if m.a <= o < m.b), None) if c.members else None
        u = m.unit if m and m.out else c.unit
        if t.unit != u: show(t)
        if t.first_unit != t.unit if hasattr(t, 'first_unit') else False: show(t)
for c in chunks:
    if set(c.names) & FORCE: show(c)
    if c.members and len({m.unit for m in c.members}) > 1: show(c)
    if c.kind == 'type' and any(x.main['kind'] == 'CXX_METHOD' and x.main['scope'][:1] == [c.main['name']] and x.unit != c.unit for x in chunks): show(c)
    if c.fwd_of is None and c.kind == 'type' and not c.main['isdef']: show(c)  # struct Snap;
while queue:
    c = queue.pop()
    for o, t, late in header_uses(c): show(t)
    if c.i in macro_of:
        for x in chunks:
            if macro_of.get(x.i) == macro_of[c.i]: show(x)
# methods written outside their class need the class in a header only if that is another file
later = [c for c in moved if c.hdr and c.fwd_of is None and any(late for o, t, late in header_uses(c))]
for c in later: print('NOTE header part uses something later:', c.l, c.names, [(t.names[0]) for o, t, l in header_uses(c) if l][:4])

# ---- making text ----
def strip_static(t): return re.sub(r'^((?:template\s*<[^>]*>\s*|\[\[\w+\]\]\s*)?)static\s+', r'\1', t)
def strip_both(t): return re.sub(r'^inline\s+', '', strip_static(t))
def clean_lead(t):
    t = re.sub(r'// =+\n//  \d+\. [^\n]*\n(?://[^\n]*\n)*?// =+\n?', '', t)
    t = re.sub(r'^#(?:ifndef GAME_TEST|endif)[^\n]*\n?', '', t, flags=re.M)
    t = re.sub(r'^(?:#ifndef __linux__\n#error[^\n]*\n#endif\n|#define GL_GLEXT_PROTOTYPES\n|#include [^\n]*\n?)', '', t, flags=re.M)
    return t
def section_marks(t): return [l.strip() for l in t.split('\n') if re.match(r'\s*// -{2,}.*', l)]
def no_defaults(d, a, b):             # source from a to b without the default arguments of d
    out, p = '', a
    for x, y, n in d['parms']:
        dep = 0
        for o in range(x, y):
            ch = code[o]
            if ch in '([{<': dep += 1
            elif ch in ')]}>': dep -= 1
            elif ch == '=' and dep == 0:
                e = o
                while src[e - 1].isspace(): e -= 1
                out += src[p:e]; p = y
                break
    return out + src[p:b]
def body_note(o, e):                  # a comment right behind the opening brace speaks about the function: it goes with the declaration
    m = re.compile(r'\{( *//[^\n]*)').match(src, o)
    if not m: return '', o + 1
    stop, note = m.end(), m.group(1).strip()
    n = src.find('\n', stop + 1); nxt = src[stop + 1:n]
    col = m.start(1) + 2 - (src.rfind('\n', 0, m.start(1)) + 1)
    while True:
        n = src.find('\n', stop + 1); l = src[stop + 1:n]
        q = re.match(r'( *)//', l)
        if q and abs(len(q.group(1)) - col) <= 1 and n < e: note += '\n' + l.strip(); stop = n
        else: break
    return note, stop
refs_type = [(o, t) for o, t, k in P['refs'] if k in ('TYPE_REF', 'TEMPLATE_REF')]
refs_type.sort(); rt = [o for o, t in refs_type]
def define_method(m):
    d = m.d
    pre = src[m.a:d['loc']]
    ins = []
    for i in range(bisect.bisect_left(rt, m.a), bisect.bisect_left(rt, d['loc'])):
        o, t = refs_type[i]
        if t in types_in and not code[m.a:o].rstrip().endswith('::'): ins.append((o - m.a, '::'.join(types_in[t]) + '::'))
    for o, q in sorted(set(ins), reverse=True): pre = pre[:o] + q + pre[o:]
    pre = re.sub(r'\b(static|inline|explicit|virtual)\s+', '', pre)
    note, bo = body_note(m.body[0], m.b)
    sig = re.sub(r'\s+(override|final)\b', '', no_defaults(d, d['loc'], m.sig))
    return pre + '::'.join(m.path) + '::' + sig + ' ' + src[m.sig:m.body[0]].strip() + ' {' + src[bo:m.b]
def class_text(c):                    # the class with the long bodies taken out
    if not any(m.out for m in c.members): return src[c.a:c.stop]
    out, p = '', c.a
    for m in sorted(c.members, key=lambda m: m.a):
        if not m.out: continue
        note, bo = body_note(m.body[0], m.b)
        out += src[p:m.sig] + ';'
        e = m.b
        rest = re.compile(r'[ ]*;?([ ]*//)?').match(src, e)
        if src[e:e + 1] == ';': e += 1
        if note: out += '  ' + note + ('\n' if rest.group(1) else '')
        p = e
    return out + src[p:c.stop]
files = collections.defaultdict(list)  # name -> [(position, text, piece, a, b)]
def put(name, pos, text, spans): files[name].append((pos, text, spans))
for c in moved:
    H, C = c.unit + '.h', c.unit + '.cpp'
    lead = clean_lead(c.lead)
    if c.fwd_of:                      # the header of the module that writes it says so, once that module exists
        t = c.fwd_of
        if t.unit == REST: t.hdr_late = True; put(H, c.a, lead + strip_static(src[c.a:c.stop]), [(c, c.a, c.stop)])
        elif t.unit == c.unit and not t.hdr: put(C, c.a, lead + src[c.a:c.stop], [(c, c.a, c.stop)])
        elif lead.strip(): put(C, c.a, lead, [])
        continue
    if not c.hdr:
        t = src[c.a:c.stop]
        if c.kind == 'func' and hasattr(c, 'first') and c.first.unit != c.unit: t = strip_static(t)
        if c.main['scope']: t = strip_both(t)
        put(C, c.a, lead + t + c.after, [(c, c.a, c.stop)]); continue
    if c.kind == 'type':
        put(H, c.a, lead + class_text(c) + c.after, [('H', c)])
        for m in c.members:
            if m.out:
                g = max([c.a] + [x.b for x in c.members if x.b <= m.a])
                put(m.unit + '.cpp', m.a, ''.join(x + '\n' for x in section_marks(src[g:m.a])) + define_method(m) + '\n', [(c, m.a, m.b)])
    elif c.kind == 'var':
        t = src[c.a:c.stop]
        if macro_of.get(c.i) == 'SAY': lead = lead.replace('  static const', '  inline const')
        elif var_extern(c):
            decl = src[c.a:c.main['loc']] + c.main['name']
            put(H, c.a, lead + 'extern ' + strip_static(decl) + ('[]' if code[c.main['loc'] + len(c.main['name'])] == '[' else '') + ';', [('H', c)])
            put(C, c.a, '\n' + strip_static(t) + c.after, [(c, c.main['loc'], c.stop)]); continue
        elif c.main['isdef']:
            if any(d.get('anon') for d in c.d):
                if c.names[-1] not in ANON: print('NOTE unnamed type in a header:', c.l, c.names)
                t = re.sub(r'\bstruct \{', 'struct ' + ANON.get(c.names[-1], '') + ' {', t, count=1)
            t = 'inline ' + strip_static(t)
        put(H, c.a, lead + t + c.after, [('H', c)])
    elif c.main['scope']:             # a method of a class above, written here
        put(C, c.a, lead + strip_both(src[c.a:c.stop]), [(c, c.a, c.stop)])
    elif not c.main.get('body'): put(H, c.a, lead + src[c.a:c.stop], [('H', c)])
    elif func_inline(c):
        t = strip_static(src[c.a:c.stop])
        put(H, c.a, lead + ('' if t.startswith(('template', 'inline')) else 'inline ') + t, [('H', c)])
    else:
        d = getattr(c, 'first', None)
        note, bo = body_note(c.main['body'][0], c.b)
        after = src[c.b:c.stop].strip()
        decl = src[d.a:d.b] if d else src[c.a:c.sig]
        put(H, c.a, lead + strip_both(decl) + ';' + ('  ' + note if note else '') + ('  ' + after if after and not note else ''), [('H', c)])
        put(C, c.a, ''.join(x + '\n' for x in section_marks(c.lead)) + strip_both(no_defaults(c.main, c.a, c.sig)) + ' {' + src[bo:c.b] + '\n', [(c, c.a, c.b)])

# ---- includes ----
STD = {'memory_order_acq_rel': 'atomic', 'milli': 'ratio', 'binary_search': 'algorithm', 'future_status': 'future', 'launch': 'future', 'vector': 'vector', 'string': 'string', 'to_string': 'string', 'function': 'functional', 'thread': 'thread', 'mutex': 'mutex', 'lock_guard': 'mutex', 'unique_lock': 'mutex',
       'atomic': 'atomic', 'condition_variable': 'condition_variable', 'array': 'array', 'deque': 'deque', 'future': 'future', 'async': 'future', 'unique_ptr': 'memory',
       'shared_ptr': 'memory', 'make_unique': 'memory', 'make_shared': 'memory', 'pair': 'utility', 'move': 'utility', 'swap': 'utility', 'exchange': 'utility', 'forward': 'utility',
       'tuple': 'tuple', 'initializer_list': 'initializer_list', 'chrono': 'chrono', 'sort': 'algorithm', 'min': 'algorithm', 'max': 'algorithm', 'find': 'algorithm',
       'find_if': 'algorithm', 'stable_sort': 'algorithm', 'reverse': 'algorithm', 'copy': 'algorithm', 'fill': 'algorithm', 'count_if': 'algorithm', 'any_of': 'algorithm',
       'all_of': 'algorithm', 'none_of': 'algorithm', 'remove_if': 'algorithm', 'remove': 'algorithm', 'nth_element': 'algorithm', 'lower_bound': 'algorithm', 'upper_bound': 'algorithm',
       'unique': 'algorithm', 'rotate': 'algorithm', 'max_element': 'algorithm', 'min_element': 'algorithm', 'copy_n': 'algorithm', 'fill_n': 'algorithm', 'partial_sort': 'algorithm',
       'clamp': 'algorithm', 'push_heap': 'algorithm', 'pop_heap': 'algorithm', 'make_heap': 'algorithm', 'iota': 'numeric', 'accumulate': 'numeric', 'isfinite': 'cmath', 'isnan': 'cmath',
       'begin': 'iterator', 'end': 'iterator', 'size': 'iterator', 'greater': 'functional', 'numeric_limits': 'limits', 'memory_order_relaxed': 'atomic', 'memory_order_acquire': 'atomic',
       'memory_order_release': 'atomic', 'priority_queue': 'queue', 'unordered_map': 'unordered_map', 'map': 'map', 'set': 'set', 'size_t': 'cstddef', 'ref': 'functional', 'cref': 'functional',
       'back_inserter': 'iterator', 'make_pair': 'utility', 'abs': 'cstdlib', 'floor': 'cmath', 'sqrt': 'cmath', 'pow': 'cmath', 'this_thread': 'thread', 'is_sorted': 'algorithm', 'replace': 'algorithm',
       'random_shuffle': 'algorithm', 'shuffle': 'algorithm', 'optional': 'optional', 'variant': 'variant', 'nullptr_t': 'cstddef', 'decay_t': 'type_traits', 'enable_if_t': 'type_traits', 'count': 'algorithm'}
CFUN = [(r'\b(?:memcpy|memset|memmove|memcmp|strlen|strcmp|strncmp|strcpy|strncpy|strchr|strrchr|strstr|strcat|strncat|strerror)\b', 'cstring'),
        (r'\b(?:printf|fprintf|snprintf|vsnprintf|sscanf|fopen|fclose|fread|fwrite|stderr|stdout|fflush|remove|FILE)\b', 'cstdio'),
        (r'\b(?:getenv|exit|atoi|atof|strtod|strtol|strtoul|strtoull|malloc|free|abs|_Exit|atexit)\s*\(', 'cstdlib'),
        (r'\b(?:sinf|cosf|tanf|sqrtf|powf|fabsf|floorf|ceilf|fmodf|atan2f|expf|exp2f|logf|log2f|asinf|acosf|atanf|roundf|lroundf|hypotf|copysignf|tanhf|truncf|sin|cos|sqrt|pow|floor|ceil|fmod|exp|exp2|log|log2|log10|log10f|fabs|round|lround|atan2|tanh|sinhf|coshf|cbrtf|INFINITY|M_PI|fminf|fmaxf|fmin|fmax|isfinite|isnan)\b', 'cmath'),
        (r'\bu?int(?:8|16|32|64)_t\b', 'cstdint'), (r'\bva_(?:start|list|end)\b', 'cstdarg'), (r'\berrno\b|\bE(?:INTR|EXIST)\b', 'cerrno'),
        (r'\b(?:time_t|time|localtime|strftime|localtime_r)\s*\(', 'ctime'), (r'\b(?:O_WRONLY|O_CREAT)\b', 'fcntl.h'), (r'\bgetpwuid\b', 'pwd.h'),
        (r'\bstruct stat\b|\bmkdir\s*\(', 'sys/stat.h'), (r'\b(?:unlink|getuid|getpid|fsync|usleep)\s*\(', 'unistd.h'), (r'\b(?:mmap|mprotect|munmap)\s*\(', 'sys/mman.h'), (r'\bsize_t\b', 'cstddef')]
def externals(t):
    s, third = set(), set()
    t = blank(t)
    for n in re.findall(r'\bstd::(\w+)', t):
        if n in STD: s.add(STD[n])
        else: print('NOTE std name without a header:', n)
    for r, h in CFUN:
        if re.search(r, t): s.add(h)
    if re.search(r'\bcairo_|\bCAIRO_', t): third.add('cairo.h')
    if re.search(r'\bSDL_', t): third.add('SDL3/SDL.h')
    if re.search(r'\bFT_', t): third.add('FT')
    if re.search(r'\bGL_[A-Z]|\bGL(?:uint|int|enum|sizei|float|char|bitfield|sync|intptr|sizeiptr|ubyte)\b|\bgl[A-Z]\w+\s*\(', t): third.add('gl.h')
    return s, third
def deps(name):
    out = set()
    for pos, t, spans in files[name]:
        for s in spans:
            us = header_uses(s[1]) if s[0] == 'H' else used(s[0], s[1], s[2])
            if s[0] != 'H' and s[0].members and s[0].hdr: out.add(s[0].unit)
            if s[0] != 'H' and s[0].main['scope']: out |= {c.unit for c in chunks if c.kind == 'type' and c.main['name'] == s[0].main['scope'][0] and c.main['isdef']}
            for o, u, late in us:
                if u.unit == REST:
                    if hasattr(u, 'first') and u.first.unit != REST: out.add(u.first.unit)
                elif u.hdr: out.add(u.unit)
    return {u for u in out if u + '.h' in files}
desc = {}
for l, u, d in UNITS:
    if d: desc.setdefault(u, d)
heads = {n[:-2] for n in files if n.endswith('.h')}
hdeps = {n: deps(n + '.h') - {n} for n in heads}
# no circles
state = {}
def visit(n, path):
    if state.get(n) == 2: return
    if state.get(n) == 1: print('CIRCLE', ' -> '.join(path[path.index(n):] + [n])); return
    state[n] = 1
    for x in sorted(hdeps[n]): visit(x, path + [n])
    state[n] = 2
for n in heads: visit(n, [])
info = {}
def wrap(t, w=158):
    out = []
    for para in t.split('\n'):
        cur = ''
        for word in para.split():
            if cur and len(cur) + 1 + len(word) > w - 3: out.append(cur); cur = word
            else: cur = (cur + ' ' + word).strip()
        out.append(cur)
    return ''.join('// ' + l + '\n' for l in out)
result = {}
for name in sorted(files, key=lambda n: n.endswith('.cpp')):
    unit, ext = os.path.splitext(name)
    parts = sorted(files[name], key=lambda x: x[0])
    body = ''.join(('\n' if not p[1].startswith('\n') else '') + p[1] for p in parts)
    std, third = externals(body)
    own = unit in heads and ext == '.cpp'
    need = deps(name) - {unit}
    if own: s0, t0, d0 = info[unit]; std -= s0; third -= t0; need -= d0
    if ext == '.h': info[unit] = (std, third, need)
    t = wrap(desc.get(unit, '')) if desc.get(unit) and (ext == '.h' or unit not in heads) else ''
    if ext == '.h': t += '#pragma once\n'
    if t: t += '\n'
    if own: t += f'#include "{unit}.h"\n\n'
    if third & {'cairo.h', 'SDL3/SDL.h', 'FT'}:
        t += ''.join(f'#include <{h}>\n' for h in sorted(third - {'FT', 'gl.h'}, key=str.lower))
        if 'FT' in third: t += '#include <ft2build.h>\n#include FT_FREETYPE_H\n#include FT_OUTLINE_H\n#include FT_BBOX_H\n'
        t += '\n'
    sysh = sorted(h for h in std if h.endswith('.h'))
    if sysh: t += ''.join(f'#include <{h}>\n' for h in sysh) + '\n'
    if std - set(sysh): t += ''.join(f'#include <{h}>\n' for h in sorted(std - set(sysh))) + '\n'
    loc = {u + '.h' for u in need} | ({'render/gl.h'} if 'gl.h' in third else set())
    if loc: t += ''.join(f'#include "{h}"\n' for h in sorted(loc)) + '\n'
    result[name] = t + body.lstrip('\n').rstrip() + '\n'
# ---- write ----
os.makedirs(REPO + '/src', exist_ok=True)
for r, _, fs in os.walk(REPO + '/src'):
    for f in fs: os.remove(os.path.join(r, f))
if result: result['render/gl.h'] = GL_H
for n, t in result.items():
    p = f'{REPO}/src/{n}'; os.makedirs(os.path.dirname(p), exist_ok=True)
    for a, b in MANUAL.get(n, []):
        if a not in t: print('NOTE manual change does not fit any more:', n, a[:60])
        t = t.replace(a, b, 1)
    open(p, 'wb').write(t.encode('latin-1'))
rest = [c for c in chunks if c.unit == REST]
G = REPO + '/gridlock.cpp'
if rest:
    first = rest[0]
    head = src[:src.index('\n// ====', src.index('#include <vector>'))]
    body = ''
    for c in rest:
        t = src[c.a:c.stop]
        if c.kind == 'func' and (c.main['scope'] or hasattr(c, 'first') and c.first.unit != REST): t = strip_both(t)  # modules may call it
        body += c.lead + t + c.after
    inc = ''.join(f'#include "{h}.h"\n' for h in sorted(heads))
    open(G, 'wb').write((head + '\n' + inc + body + last_text).encode('latin-1'))
elif os.path.exists(G): os.remove(G)
names = [f'{REPO}/src/{n}' for n in result]
subprocess.run(['xargs', '-P', '4', '-n', '8', 'clang-format-18', '-i', '--style={BasedOnStyle: Google, ColumnLimit: 160, IncludeBlocks: Preserve, SortIncludes: Never}'], input='\n'.join(names), text=True, check=True)
tot = collections.Counter()
for n in sorted(result):
    k = open(f'{REPO}/src/{n}', 'rb').read().count(b'\n'); tot[n[-2:]] += k
    if '-v' in sys.argv: print(f'{k:6d} {n}')
print('files', len(result), dict(tot), 'rest', len(rest))
