# Reads the one-file game with libclang and writes down what is declared where and what uses what (byte offsets into the file) as a pickle.
import sys, pickle, time, clang.cindex as ci
from clang.cindex import CursorKind as K
ci.Config.set_library_file('/usr/lib/llvm-18/lib/libclang-18.so.18') if False else None
src, out = sys.argv[1], sys.argv[2]
sys.setrecursionlimit(100000)
t0 = time.time()
args = ['-std=c++17', '-x', 'c++'] + sys.argv[3:]
import subprocess
inc = subprocess.run(['clang++-18', '-E', '-x', 'c++', '-', '-v'], input='', capture_output=True, text=True).stderr
for l in inc.split('#include <...> search starts here:')[1].split('End of search list')[0].split('\n'):
    if l.strip(): args += ['-isystem', l.strip()]
tu = ci.Index.create().parse(src, args=args, options=ci.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD)
bad = [d for d in tu.diagnostics if d.severity >= 3]
print('parsed', round(time.time() - t0), 's, errors', len(bad), [str(d) for d in bad[:5]])
F = src
def inmain(c):
    f = c.location.file
    return f is not None and f.name == F
FUNC = {K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.CONVERSION_FUNCTION, K.FUNCTION_TEMPLATE}
CLASS = {K.STRUCT_DECL, K.CLASS_DECL, K.UNION_DECL, K.CLASS_TEMPLATE, K.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION}
decls = []   # top level and class members, nested: dict
macros = []
refs = []    # (from offset, to offset of the declaration, kind)
def qual(c):
    n = []
    p = c.semantic_parent
    while p is not None and p.kind in CLASS:
        n.append(p.spelling); p = p.semantic_parent
    return n[::-1]
def info(c, depth):
    e = c.extent
    d = dict(kind=c.kind.name, name=c.spelling, a=e.start.offset, b=e.end.offset, loc=c.location.offset, depth=depth, isdef=c.is_definition(), static=c.storage_class.name,
             scope=qual(c), kids=[], type=c.type.spelling)
    if c.kind in FUNC:
        d['body'] = None
        d['parms'] = []
        for k in c.get_children():
            if k.kind == K.COMPOUND_STMT: d['body'] = (k.extent.start.offset, k.extent.end.offset)
            if k.kind == K.CXX_TRY_STMT: d['body'] = (k.extent.start.offset, k.extent.end.offset)
            if k.kind == K.PARM_DECL: d['parms'].append((k.extent.start.offset, k.extent.end.offset, k.spelling))
        d['result'] = c.result_type.spelling
        can = c.canonical
        d['first'] = can.extent.start.offset if inmain(can) else None
        d['method_static'] = c.is_static_method() if c.kind == K.CXX_METHOD else False
    if c.kind == K.VAR_DECL or c.kind == K.FIELD_DECL:
        d['constq'] = c.type.is_const_qualified() or (c.type.kind.name == 'CONSTANTARRAY' and c.type.get_array_element_type().is_const_qualified())
    if c.kind in CLASS or c.kind == K.ENUM_DECL:
        d['anon'] = c.is_anonymous() or not c.spelling or '(' in c.spelling
        if c.kind in CLASS:
            for k in c.get_children():
                if inmain(k) and (k.kind in FUNC or k.kind in CLASS or k.kind in (K.ENUM_DECL, K.VAR_DECL, K.FIELD_DECL, K.TYPEDEF_DECL, K.TYPE_ALIAS_DECL, K.FRIEND_DECL)):
                    d['kids'].append(info(k, depth + 1))
    return d
n = 0
def walk(c):
    global n
    stack = [c]
    while stack:
        x = stack.pop()
        n += 1
        try: kind = x.kind
        except ValueError: kind = None
        if kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR, K.TYPE_REF, K.TEMPLATE_REF, K.MEMBER_REF, K.OVERLOADED_DECL_REF, K.CALL_EXPR, K.VARIABLE_REF, K.NAMESPACE_REF):
            r = x.referenced
            if kind == K.OVERLOADED_DECL_REF:
                pass
            if r is not None and r.location.file is not None and r.location.file.name == F:
                if r.kind not in (K.PARM_DECL,):
                    refs.append((x.location.offset, r.location.offset, kind.name))
        stack.extend(x.get_children())
for c in tu.cursor.get_children():
    if not inmain(c): continue
    if c.kind in (K.MACRO_DEFINITION,):
        macros.append(('def', c.spelling, c.extent.start.offset, c.extent.end.offset)); continue
    if c.kind in (K.MACRO_INSTANTIATION,):
        macros.append(('use', c.spelling, c.extent.start.offset, c.extent.end.offset)); continue
    if c.kind == K.INCLUSION_DIRECTIVE: continue
    decls.append(info(c, 0))
    walk(c)
print('walked', n, 'cursors', round(time.time() - t0), 's; top', len(decls), 'refs', len(refs), 'macros', len(macros))
pickle.dump(dict(decls=decls, refs=refs, macros=macros), open(out, 'wb'))
