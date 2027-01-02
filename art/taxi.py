# Builds the 2002 New York taxi (long Ford Crown Victoria) in Blender 5.3. Metres; x forward, y left, z up; the ground is z = 0.
# Run inside Blender: exec(compile(open(PATH).read(), PATH, 'exec')). It hides earlier taxis and replaces its own collection.
import bpy, bmesh, math
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
from mathutils.interpolate import poly_3d_calc

LOD = globals().get("LOD", 0)  # 0: everything; 1: the light version for cars farther off
NAME = "Taxi 2002" if not LOD else "Taxi 2002 light"
STEP = 2. if LOD else 1.
LIFT = .014 if LOD else 0.  # the light shells are coarser: what lies on them needs more room
if bpy.context.mode != 'OBJECT': bpy.ops.object.mode_set(mode='OBJECT')
SC, VL = bpy.context.scene, bpy.context.view_layer
if NAME in bpy.data.collections:
    c = bpy.data.collections[NAME]
    for o in list(c.objects): bpy.data.objects.remove(o)
    bpy.data.collections.remove(c)
for block in (bpy.data.meshes, bpy.data.curves, bpy.data.materials):
    for d in list(block):
        if d.name.startswith("T02 ") and d.users == 0: block.remove(d)
for lc in VL.layer_collection.children:
    if lc.name in ("Taxi first version", "NYC Taxi 2002"): lc.exclude = True
col = bpy.data.collections.new(NAME); SC.collection.children.link(col)

# ------------------------------------------------------------------ materials
def bsdf(m): return next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
def mat(name, c, rough=.4, metal=0., emit=0., coat=0., alpha=1.):
    m = bpy.data.materials.new("T02 " + name); m.diffuse_color = (*c, alpha); m.roughness = rough; m.metallic = metal
    if m.node_tree is None: m.use_nodes = True
    b = bsdf(m); I = b.inputs
    I["Base Color"].default_value = (*c, 1); I["Roughness"].default_value = rough; I["Metallic"].default_value = metal
    if emit: I["Emission Color"].default_value = (*c, 1); I["Emission Strength"].default_value = emit
    if coat: I["Coat Weight"].default_value = coat; I["Coat Roughness"].default_value = .04
    if alpha < 1: I["Alpha"].default_value = alpha; m.surface_render_method = 'BLENDED'; m.use_transparency_overlap = False
    return m
YEL = mat("Paint", (.86, .37, .003), .38, coat=.8)
BLK = mat("Black Plastic", (.014, .014, .015), .45)
GAP = mat("Dark Trim", (.022, .022, .024), .75)
RUB = mat("Tyre", (.02, .02, .02), .85)
STL = mat("Black Steel", (.03, .03, .032), .42)
CHR = mat("Chrome", (.78, .78, .80), .14, 1.)
SIL = mat("Reflector", (.42, .43, .45), .16, 1.)
GLS = mat("Glass", (.012, .018, .018), .03, alpha=.42)
CLR = mat("Clear Lens", (.75, .78, .8), .04, alpha=.10)
RED = mat("Red Lens", (.33, .003, .006), .08, coat=.6)
AMB = mat("Amber Lens", (.85, .20, .008), .12, coat=.5)
WHT = mat("White", (.82, .82, .80), .4)
NVY = mat("Plate Blue", (.01, .03, .18), .5)
FAR = mat("Fare Yellow", (.93, .74, .03), .5)
SGN = mat("Sign White", (.95, .92, .82), .5, emit=.8)
VIN = mat("Black Vinyl", (.028, .028, .032), .55)
LIN = mat("Headliner", (.33, .32, .30), .9)
DSH = mat("Dashboard", (.05, .05, .055), .6)
LED = mat("Meter Red", (.9, .02, .01), .5, emit=3)

def dirty(m):  # road dust along the sills, fading upwards
    nt = m.node_tree; b = bsdf(m); N = nt.nodes; L = nt.links
    co = N.new('ShaderNodeTexCoord'); sep = N.new('ShaderNodeSeparateXYZ'); L.new(co.outputs['Object'], sep.inputs[0])
    ns = N.new('ShaderNodeTexNoise'); ns.inputs['Scale'].default_value = 7; ns.inputs['Detail'].default_value = 8; L.new(co.outputs['Object'], ns.inputs['Vector'])
    mr = N.new('ShaderNodeMapRange'); L.new(sep.outputs['Z'], mr.inputs['Value'])
    for k, v in (('From Min', .22), ('From Max', .62), ('To Min', .75), ('To Max', 0.)): mr.inputs[k].default_value = v
    mu = N.new('ShaderNodeMath'); mu.operation = 'MULTIPLY'; L.new(mr.outputs['Result'], mu.inputs[0]); L.new(ns.outputs[0], mu.inputs[1])
    mx = N.new('ShaderNodeMix'); mx.data_type = 'RGBA'
    ca = [s for s in mx.inputs if s.type == 'RGBA']; ca[0].default_value = b.inputs["Base Color"].default_value; ca[1].default_value = (.10, .075, .05, 1)
    L.new(mu.outputs[0], mx.inputs[0]); L.new(next(s for s in mx.outputs if s.type == 'RGBA'), b.inputs["Base Color"])
    ro = N.new('ShaderNodeMath'); ro.operation = 'ADD'; ro.inputs[1].default_value = b.inputs["Roughness"].default_value
    L.new(mu.outputs[0], ro.inputs[0]); L.new(ro.outputs[0], b.inputs["Roughness"])
dirty(YEL)

# ------------------------------------------------------------------ groups: moving parts hang on an empty at their hinge
GR = {}
def group(name, at=(0, 0, 0), parent=None):
    e = bpy.data.objects.new(name, None); e.empty_display_size = .12; e.location = at
    col.objects.link(e); GR[name] = e
    if parent: e.parent = GR[parent]
    return name
ROOT = group(NAME)
for d, s in (('L', 1), ('R', -1)):
    group("Front Door " + d, (1.12, s*.94, .6), NAME); group("Rear Door " + d, (-.03, s*.96, .6), NAME)
group("Hood", (1.05, 0, .98), NAME); group("Trunk", (-1.98, 0, 1.0), NAME)
cur = NAME
def place(o):
    col.objects.link(o); o.parent = GR[cur]; w = GR[cur].location if cur != NAME else Vector()
    o.matrix_parent_inverse = Matrix.Translation(-Vector(w)); return o
def add(name, me, *ms):
    me.name = "T02 " + name
    for m in ms: me.materials.append(m)
    return place(bpy.data.objects.new("T02 " + name, me))
def raw(V, F, merge=0, bevel=0, seg=2, tri=False):
    if LOD: bevel = 0 if bevel < .03 else bevel; seg = 1
    me = bpy.data.meshes.new("T02 raw"); me.from_pydata([tuple(v) for v in V], [], F)
    bm = bmesh.new(); bm.from_mesh(me)
    if merge: bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=merge); bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=1e-6)
    if bevel: bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel, segments=seg, profile=.5, affect='EDGES')
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if tri: bmesh.ops.triangulate(bm, faces=bm.faces)
    bm.to_mesh(me); bm.free(); return me
def smooth(me, a=35): me.shade_smooth(); me.set_sharp_from_angle(angle=math.radians(a)); return me
def box(name, c, s, m, bevel=.01, seg=2, tilt=0.):
    R = Matrix.Rotation(tilt, 3, 'Y')
    V = [Vector(c)+R @ Vector((x*s[0], y*s[1], z*s[2])) for x in (-.5, .5) for y in (-.5, .5) for z in (-.5, .5)]
    return add(name, smooth(raw(V, [(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)], bevel=bevel, seg=seg), 50), m)
def lathe(prof, seg=40, caps=False):
    if LOD: seg = max(8, seg//3)
    n = len(prof); V = []; F = []
    for i in range(seg):
        a = 2*math.pi*i/seg; V += [(r*math.cos(a), y, r*math.sin(a)) for r, y in prof]
    for i in range(seg):
        k = (i+1) % seg; F += [(i*n+j, i*n+j+1, k*n+j+1, k*n+j) for j in range(n-1)]
    if caps: F += [tuple(i*n for i in range(seg)), tuple(i*n+n-1 for i in range(seg))]
    return raw(V, F, merge=1e-5)

# ------------------------------------------------------------------ curves and outlines
def interp(tab, x):  # smooth, without overshooting
    tab = sorted(tab); n = len(tab)
    if x <= tab[0][0]: return tab[0][1]
    if x >= tab[-1][0]: return tab[-1][1]
    d = [(tab[i+1][1]-tab[i][1])/(tab[i+1][0]-tab[i][0]) for i in range(n-1)]
    sl = lambda k: d[0] if k == 0 else d[-1] if k == n-1 else 0 if d[k-1]*d[k] <= 0 else 2*d[k-1]*d[k]/(d[k-1]+d[k])
    i = next(i for i in range(n-1) if x <= tab[i+1][0]); h = tab[i+1][0]-tab[i][0]; t = (x-tab[i][0])/h
    return tab[i][1]*(2*t**3-3*t*t+1)+sl(i)*h*(t**3-2*t*t+t)+tab[i+1][1]*(3*t*t-2*t**3)+sl(i+1)*h*(t**3-t*t)
def sm(a, b, x): t = max(0., min(1., (x-a)/(b-a))); return t*t*(3-2*t)
def oval(a, w, e, q):  # 4q points, exactly symmetric
    P = [(a*math.cos(t)**(2/e) if i < 400 else 0., w*math.sin(t)**(2/e)) for i in range(401) for t in (math.pi/2*i/400,)]
    L = [0]
    for p, r in zip(P, P[1:]): L.append(L[-1]+math.dist(p, r))
    Q = []; j = 0
    for i in range(q):
        d = L[-1]*i/q
        while L[j+1] < d: j += 1
        f = (d-L[j])/max(1e-9, L[j+1]-L[j]); Q.append((P[j][0]+f*(P[j+1][0]-P[j][0]), P[j][1]+f*(P[j+1][1]-P[j][1])))
    Q.append((0., w))
    return Q[:q]+[(-x, y) for x, y in reversed(Q[1:])]+[(-x, -y) for x, y in Q[:q]]+[(x, -y) for x, y in reversed(Q[1:])]
def rnd(P, r, k=5):
    if LOD: k = 2
    O = []
    for i, p in enumerate(P):
        rr = r[i] if isinstance(r, list) else r
        p = Vector(p); a = Vector(P[i-1])-p; b = Vector(P[(i+1) % len(P)])-p; q = min(rr, a.length*.49, b.length*.49)
        a = p+a.normalized()*q; b = p+b.normalized()*q
        O += [tuple((1-t)**2*a+2*t*(1-t)*p+t*t*b) for t in (j/k for j in range(k+1))]
    return O
def corner(k, s, P):  # outline round a corner: ('y', y, z) lies on the front or rear, ('x', x, z) on the side
    d = k+('L' if s > 0 else 'R'); O = []
    for ax, v, z in P: h = proj(k, s*v, z) if ax == 'y' else proj(d[1], v, z); O.append((h.dot(ACROSS[d]), z))
    return O
def grow(P, d):  # outline moved outwards by d
    ar = sum(P[i-1][0]*P[i][1]-P[i][0]*P[i-1][1] for i in range(len(P))); g = 1 if ar > 0 else -1; O = []
    for i in range(len(P)):
        a, p, b = (Vector(P[j]) for j in (i-1, i, (i+1) % len(P)))
        u = (p-a).normalized(); v = (b-p).normalized(); n = Vector((u.y+v.y, -u.x-v.x))
        n = n.normalized() if n.length > 1e-6 else Vector((u.y, -u.x))
        O.append(tuple(p+n*g*d/max(.4, n.dot(Vector((u.y, -u.x))))))
    return O
def mir(P, s): return [(a*s, b) for a, b in P]

# ------------------------------------------------------------------ the two shells
XC, A, W = -.10, 2.735, .985
TOP = [(-2.87,.93),(-2.75,.975),(-2.4,1.0),(-1.8,1.005),(-1.0,.99),(0,.97),(1.1,.955),(1.6,.918),(2.1,.862),(2.45,.808),(2.67,.75)]
INS = [(0,.12),(.05,.06),(.16,.024),(.32,.006),(.5,0),(.68,.003),(.80,.015),(.88,.03),(.94,.052),(1,.10)]
Tt = [0,.03,.07,.12,.17,.22,.30,.38,.44,.485,.51,.535,.575,.63,.70,.77,.83,.88,.92,.955,.98,1]
if LOD: Tt = [0,.07,.17,.30,.485,.535,.70,.83,.92,1]
Q = 14 if LOD else 34; N = 4*Q
def ztop(x, y): return interp(TOP, x)+.042*(1-min(1, abs(y)/W)**2.6)
def shell_body():
    base = oval(A, W, 5, Q); V = []; rings = 0
    for t in Tt:
        ins = interp(INS, t)
        for bx, by in base:
            x = XC+bx*(1-ins/A); y = by*(1-ins/W); zb = .19+.05*sm(1.9, 2.6, abs(x)); z = zb+t*(ztop(x, y)-zb)
            out = .045*sm(1.97, 2.25, x)*sm(.27, .33, z)*(1-sm(.52, .55, z))+.05*sm(1.90, 2.2, -x)*sm(.29, .35, z)*(1-sm(.60, .63, z))
            V.append((x+out*bx/A, y+out*by/W, z))
        rings += 1
    for d in ((.17,.32,.60,W) if LOD else (.14,.19,.26,.36,.48,.62,.78,.92,W)):
        for bx, by in base: x = XC+bx*(1-d/A); y = by*(1-d/W); V.append((x, y, ztop(x, y)))
        rings += 1
    F = [(r*N+i, r*N+(i+1) % N, (r+1)*N+(i+1) % N, (r+1)*N+i) for r in range(rings-1) for i in range(N)]
    F.append(tuple(range(N))); return raw(V, F, merge=1e-4, tri=True)
XF = [(.90,1.27),(1.0,1.09),(1.15,.79),(1.30,.47),(1.385,.24),(1.43,.02),(1.465,-.25),(1.481,-.52)]
XR = [(.90,-2.02),(1.0,-1.88),(1.15,-1.69),(1.30,-1.50),(1.385,-1.36),(1.43,-1.22),(1.465,-.95),(1.481,-.62)]
HW = [(.90,.90),(1.0,.875),(1.15,.82),(1.30,.752),(1.385,.70),(1.43,.63),(1.465,.44),(1.481,.0)]
def shell_cabin():
    zs = [.90,.95,1.0,1.06,1.12,1.18,1.24,1.30,1.345,1.385]+[1.385+.096*(1-(1-i/9)**2) for i in range(1, 10)]; V = []; q = 9 if LOD else 22; n = 4*q
    if LOD: zs = [.90,1.0,1.12,1.24,1.345,1.40,1.45,1.481]
    for z in zs:
        f, r, w = interp(XF, z), interp(XR, z), interp(HW, z); V += [((f+r)/2+x, y, z) for x, y in oval((f-r)/2, max(w, 1e-9), 5.5, q)]
    F = [(r*n+i, r*n+(i+1) % n, (r+1)*n+(i+1) % n, (r+1)*n+i) for r in range(len(zs)-1) for i in range(n)]
    return raw(V, F, merge=1e-4, tri=True)

class Skin:  # a shell as it was before cutting: gives positions and smooth normals
    def __init__(s, me):
        s.v = [v.co.copy() for v in me.vertices]; s.n = [v.normal.copy() for v in me.vertices]; s.f = [tuple(p.vertices) for p in me.polygons]
        s.t = BVHTree.FromPolygons(s.v, s.f)
    def normal(s, i, p):
        f = s.f[i]; w = poly_3d_calc([s.v[k] for k in f], p); n = Vector()
        for k, q in zip(f, w): n += s.n[k]*q
        return n.normalized()
bodyM, cabM = shell_body(), shell_cabin()
SB, SCb = Skin(bodyM), Skin(cabM)
DIR = {'L':(0,1,0),'R':(0,-1,0),'F':(1,0,0),'B':(-1,0,0),'T':(0,0,1)}
H2 = math.sqrt(.5); ACROSS = {}  # the four corners of the car, seen diagonally; their first axis runs from the middle outwards and is the same on both sides
for f, k in (('F', 1), ('B', -1)):
    for d, g in (('L', 1), ('R', -1)): DIR[f+d] = (k*H2, g*H2, 0); ACROSS[f+d] = Vector((-k*H2, g*H2, 0))
misses = []
def flat(d, a, b):
    if d in ACROSS: return ACROSS[d]*a+Vector((0, 0, b))
    return Vector((a,0,b)) if d in 'LR' else Vector((0,a,b)) if d in 'FB' else Vector((a,b,0))
def proj(d, a, b, off=0., skins=(SB, SCb)):
    n = Vector(DIR[d]); p = flat(d, a, b)+n*6; best = None
    for s in skins:
        h, _, i, ds = s.t.ray_cast(p, -n)
        if h and (best is None or ds < best[1]): best = (h, ds)
    if not best: misses.append((d, round(a, 3), round(b, 3))); return p-n*5.1
    return best[0]+n*off

# ------------------------------------------------------------------ cutting
def prism(d, P, lo, hi, step=0):  # an outline pulled along d; lo and hi are distances or functions of the outline's two axes
    bm = bmesh.new(); bm.faces.new([bm.verts.new((a, b, 0)) for a, b in P])
    if step:
        a0 = min(p[0] for p in P); a1 = max(p[0] for p in P); k = a0+step
        while k < a1-1e-3: bmesh.ops.bisect_plane(bm, geom=bm.verts[:]+bm.edges[:]+bm.faces[:], plane_co=(k,0,0), plane_no=(1,0,0), dist=1e-6); k += step
    n = Vector(DIR[d]); g = lambda q, a, b: q(a, b) if callable(q) else q
    bm.verts.index_update(); src = [(v.co.x, v.co.y) for v in bm.verts]; k = len(src)
    V = [flat(d, a, b)+n*g(lo, a, b) for a, b in src]+[flat(d, a, b)+n*g(hi, a, b) for a, b in src]
    F = [tuple(v.index for v in f.verts) for f in bm.faces]; F += [tuple(i+k for i in f) for f in F]
    F += [(e.verts[0].index, e.verts[1].index, e.verts[1].index+k, e.verts[0].index+k) for e in bm.edges if e.is_boundary]
    bm.free(); return raw(V, F)
def boolean(me, cuts, op):  # one cut at a time; the exact solver loses pieces in long chains, so it is only the fallback
    for c in cuts:
        for solver in ('MANIFOLD', 'EXACT'):
            o = bpy.data.objects.new("T02 tmp", me); k = bpy.data.objects.new("T02 cut", c)
            SC.collection.objects.link(o); SC.collection.objects.link(k)
            m = o.modifiers.new("b", 'BOOLEAN'); m.operation = op; m.object = k; m.solver = solver
            dg = bpy.context.evaluated_depsgraph_get(); dg.update(); r = bpy.data.meshes.new_from_object(o.evaluated_get(dg))
            bpy.data.objects.remove(o); bpy.data.objects.remove(k)
            if len(r.polygons) and (op == 'INTERSECT' or len(r.polygons) != len(me.polygons)): break
            fallbacks.append(solver)
        me = r
    return me
fallbacks = []
def finish(name, me, skin, inner=GAP, under=None):  # outside: paint with the uncut shell's smooth normals; every cut face: trim
    if not me.polygons: raise RuntimeError("empty piece " + name)
    me.materials.clear(); nor = [None]*len(me.loops); idx = []
    for p in me.polygons:
        co = [me.vertices[v].co for v in p.vertices]; hit = [skin.t.find_nearest(c) for c in co]; mid = skin.t.find_nearest(p.center)
        S = [skin.normal(h[2], h[0]) for h in hit]
        out = mid[3] < .02 and max(h[3] for h in hit) < .008 and p.normal.dot(skin.normal(mid[2], mid[0])) > .5
        for li, s in zip(p.loop_indices, S): nor[li] = s if out else p.normal.copy()
        idx.append(0 if out and not (under and p.center.z < under) else 1)
    me.shade_smooth(); me.polygons.foreach_set("material_index", idx); me.normals_split_custom_set(nor)
    return add(name, me, YEL, inner)

AX = {"Front": 1.60, "Rear": -1.47}
WS = rnd([(-.69,1.012),(.69,1.012),(.53,1.38),(-.53,1.38)], .06)
RW = rnd([(-.62,1.085),(.62,1.085),(.49,1.375),(-.49,1.375)], .07)
FW = rnd([(.84,1.012),(.42,1.235),(.17,1.345),(.035,1.365),(.035,1.012)], [.03,.25,.15,.03,.03])
BW = rnd([(-.065,1.012),(-.065,1.368),(-.72,1.365),(-1.08,1.295),(-1.28,1.012)], [.03,.03,.3,.2,.05])
FD = rnd([(-.010,.27),(1.13,.27),(1.155,.60),(1.13,.90),(.95,1.0),(.46,1.275),(.19,1.39),(-.010,1.405)], [.01,.05,.2,.1,.05,.2,.1,.01])
BD = rnd([(-.018,.27),(-.018,1.405),(-.74,1.405),(-1.13,1.335),(-1.345,1.05),(-1.375,.95),(-1.31,.80),(-1.11,.66),(-1.035,.45),(-1.02,.27)], [.01,.01,.2,.15,.1,.1,.15,.15,.1,.02])
HD = rnd([(1.17,-.78),(1.75,-.755),(2.38,-.60),(2.485,-.42),(2.485,.42),(2.38,.60),(1.75,.755),(1.17,.78)], [.05,.3,.2,.2,.2,.2,.3,.05])
TK = rnd([(-2.03,-.70),(-2.03,.70),(-2.62,.645),(-3.1,.645),(-3.1,-.645),(-2.62,-.645)], [.10,.10,.2,.01,.01,.2])
framelo = lambda x, z: .745-.4545*(z-1.0)  # inner side of the door frames, leaning in like the windows
hoodlo = lambda x, y: ztop(x, y)-.045  # underside of the hood
def trunklo(x, y): return ztop(max(x, -2.70), y)-.05-(.27*sm(2.70, 2.74, -x))

arches = []
for x in AX.values():
    for s in (-1, 1):
        c = lathe([(.385,-.26),(.385,.26)], 48, True); c.transform(Matrix.Translation((x, s*.88, .35))); arches.append(c)
boxm = lambda x0, x1, w, z0, z1: prism('T', [(x0,-w),(x1,-w),(x1,w),(x0,w)], z0, z1, .15 if callable(z1) else 0)
hull = boolean(bodyM, arches, 'DIFFERENCE')
hull = boolean(hull, [boxm(-1.0, 1.165, .80, .26, .86), boxm(1.23, 2.36, .60, .32, hoodlo), boxm(-2.66, -1.93, .60, .42, trunklo), prism('T', [(-.395+x, y) for x, y in oval(1.43, .825, 5.5, 12) if x < 1.345], .765, 1.4)], 'DIFFERENCE')
o = bpy.data.objects.new("T02 tmp", cabM); SC.collection.objects.link(o)
m = o.modifiers.new("s", 'SOLIDIFY'); m.thickness = .028; m.offset = -1; m.use_even_offset = False
dg = bpy.context.evaluated_depsgraph_get(); dg.update(); roof = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); bpy.data.objects.remove(o)
roof = boolean(roof, [prism('F', WS, .15, 2), prism('B', RW, 1.25, 3)]+[prism(d, P, .4, 1.4) for d in 'LR' for P in (FW, BW)], 'DIFFERENCE')
for d in 'LR':
    for nm, P in (("Front", FD), ("Rear", BD)):
        cur = "%s Door %s" % (nm, d); c = lambda lo: prism(d, grow(P, -.0025), lo, 1.4)
        finish("%s Door Panel %s" % (nm, d), boolean(hull.copy(), [c(.78)], 'INTERSECT'), SB)
        finish("%s Door Frame %s" % (nm, d), boolean(roof.copy(), [c(framelo)], 'INTERSECT'), SCb, BLK)
cur = "Hood"; finish("Hood Panel", boolean(hull.copy(), [prism('T', grow(HD, -.003), hoodlo, 1.4, .12)], 'INTERSECT'), SB)
cur = "Trunk"; finish("Trunk Panel", boolean(hull.copy(), [prism('T', grow(TK, -.003), trunklo, 1.4, .04)], 'INTERSECT'), SB)
doors = lambda lo: [prism(d, grow(P, .0025), lo, 1.4) for d in 'LR' for P in (FD, BD)]
cur = NAME
finish("Body", boolean(hull, doors(.78)+[prism('T', grow(HD, .003), hoodlo, 1.4, .12), prism('T', grow(TK, .003), trunklo, 1.4, .04)], 'DIFFERENCE'), SB, GAP, .215)
finish("Roof", boolean(roof, doors(framelo), 'DIFFERENCE'), SCb, LIN)

# ------------------------------------------------------------------ things that lie on the shells
def patch(name, d, P, m, off=.003, thick=.008, step=.06, skins=(SB, SCb), rim=True):
    step *= STEP; off += LIFT if rim else 0; bm = bmesh.new(); bm.faces.new([bm.verts.new((a, b, 0)) for a, b in P])
    for ax in (0, 1):
        lo = min(p[ax] for p in P); hi = max(p[ax] for p in P); n = max(1, math.ceil((hi-lo)/step))
        for i in range(1, n):
            co = [0,0,0]; co[ax] = lo+(hi-lo)*i/n; no = [0,0,0]; no[ax] = 1
            bmesh.ops.bisect_plane(bm, geom=bm.verts[:]+bm.edges[:]+bm.faces[:], plane_co=co, plane_no=no, dist=1e-6)
    be = [e for e in bm.edges if e.is_boundary]; n = Vector(DIR[d])
    for v in bm.verts: v.co = proj(d, v.co.x, v.co.y, off, skins)
    if rim:
        for v in bmesh.ops.extrude_edge_only(bm, edges=be)["geom"]:
            if isinstance(v, bmesh.types.BMVert): v.co -= n*(thick+off)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); me = bpy.data.meshes.new("T02 raw"); bm.to_mesh(me); bm.free()
    if sum(p.normal.dot(n)*p.area for p in me.polygons) < 0: me.flip_normals()
    return add(name, smooth(me, 40), m)
def ribbon(name, d, P, m, w=.008, off=.004, closed=False, step=.07, skins=(SB, SCb)):  # a flat band along a line
    step *= STEP; off += LIFT*1.6; Qp = P+[P[0]] if closed else P; R = []
    for a, b in zip(Qp, Qp[1:]):
        k = max(1, round(math.dist(a, b)/step)); R += [Vector(a).lerp(Vector(b), i/k) for i in range(k)]
    if not closed: R.append(Vector(Qp[-1]))
    n = len(R); V = []
    for i, p in enumerate(R):
        a = R[i-1] if closed or i else p; b = R[(i+1) % n] if closed or i < n-1 else p; t = (b-a).normalized(); s = Vector((t.y, -t.x))*w/2
        V += [proj(d, *(p-s), off*.3, skins), proj(d, *p, off, skins), proj(d, *(p+s), off*.3, skins)]
    F = [(i*3+j, i*3+j+1, ((i+1) % n)*3+j+1, ((i+1) % n)*3+j) for i in range(n if closed else n-1) for j in (0, 1)]
    me = bpy.data.meshes.new("T02 raw"); me.from_pydata([tuple(v) for v in V], [], F); me.update()
    if sum(p.normal.dot(Vector(DIR[d]))*p.area for p in me.polygons) < 0: me.flip_normals()
    me.shade_smooth(); return add(name, me, m)
def text(name, s, size, d, a, b, m, off=.004, at=None, bold=.02, sx=1., res=2):
    off += LIFT*1.6
    cu = bpy.data.curves.new("T02 t", 'FONT'); cu.body = s; cu.size = size; cu.align_x = 'CENTER'; cu.align_y = 'CENTER'; cu.offset = size*bold; cu.resolution_u = 1 if LOD else res
    t = bpy.data.objects.new("T02 t", cu); SC.collection.objects.link(t); dg = bpy.context.evaluated_depsgraph_get(); dg.update()
    me = bpy.data.meshes.new_from_object(t.evaluated_get(dg)); bpy.data.objects.remove(t); bpy.data.curves.remove(cu)
    g = {'L':-1,'R':1,'F':1,'B':-1}[d]
    for v in me.vertices:
        u, w = a+g*v.co.x*sx, b+v.co.y
        v.co = proj(d, u, w, off) if at is None else (u, at, w) if d in 'LR' else (at, u, w)
    me.update(); me.materials.clear(); return add(name, me, m)

cur = NAME
patch("Windshield", 'F', grow(WS, .004), GLS, -.006, step=.15, rim=False, skins=(SCb,)); ribbon("Windshield Seal", 'F', WS, BLK, .024, .010, True, .04)
patch("Rear Window", 'B', grow(RW, .004), GLS, -.006, step=.15, rim=False, skins=(SCb,)); ribbon("Rear Window Seal", 'B', RW, BLK, .024, .010, True, .04)
patch("Cowl", 'T', [(.97,-.72),(1.03,-.70),(1.10,-.55),(1.135,-.30),(1.135,.30),(1.10,.55),(1.03,.70),(.97,.72)], BLK, .004, step=.10, skins=(SB,))
for i, y in enumerate((-.60,-.02)):
    ribbon("Wiper %d" % (i+1), 'F', [(y,1.03),(y+.52,1.085)], BLK, .016, .016); ribbon("Wiper Arm %d" % (i+1), 'F', [(y+.05,1.013),(y+.28,1.062)], BLK, .012, .024)
for d, s in (('L', 1), ('R', -1)):
    cur = "Front Door " + d
    patch("Front Glass "+d, d, grow(FW, .004), GLS, -.008, step=.15, rim=False); ribbon("Front Window Trim "+d, d, FW, CHR, .017, .006, True)
    patch("Front Moulding "+d, d, rnd([(1.12,.505),(1.12,.565),(.015,.565),(.015,.505)], .02, 3), YEL, .016, step=.08)
    box("Mirror Arm "+d, (.83, s*.895, 1.045), (.08,.13,.05), BLK, .015)
    box("Mirror "+d, (.84, s*1.035, 1.08), (.12,.21,.14), BLK, .04, 4); box("Mirror Glass "+d, (.779, s*1.035, 1.08), (.004,.15,.09), CHR, .001, 1)
    fx = .60; R4 = lambda h, z0, z1: [(fx-h,z0),(fx+h,z0),(fx+h,z1),(fx-h,z1)]
    patch("Fare Panel "+d, d, R4(.15,.60,.90), FAR, .006, .003, .06, rim=False); patch("Fare Header "+d, d, R4(.15,.846,.90), BLK, .010, step=.06, rim=False)
    text("Fare Title "+d, "TAXI FARE", .054, d, fx, .872, FAR, .014, sx=.88)
    for i, q in enumerate(("$2.00 INITIAL CHARGE","30c PER 1/5 MILE","20c STOPPED TRAFFIC","50c NIGHT CHARGE")): text("Fare Line %d %s" % (i+1, d), q, .024, d, fx, .80-i*.05, BLK, .010, bold=.01, sx=.85, res=1)
    cur = "Rear Door " + d
    patch("Rear Glass "+d, d, grow(BW, .004), GLS, -.008, step=.15, rim=False); ribbon("Rear Window Trim "+d, d, BW, CHR, .017, .006, True)
    ribbon("Rear Window Divider "+d, d, [(-.90,1.02),(-.875,1.335)], BLK, .024, .004)
    patch("Rear Moulding "+d, d, rnd([(-.045,.505),(-.045,.565),(-1.035,.565),(-1.02,.505)], .02, 3), YEL, .016, step=.08)
    text("NYC TAXI "+d, "N.Y.C. TAXI", .070, d, -.52, .885, BLK, .006, sx=.85); text("Door Number "+d, "GRID 02", .115, d, -.52, .765, BLK, .006, bold=.035, sx=.85)
    for nm, x in (("Front", .13), ("Rear", -1.14)):
        cur = "%s Door %s" % (nm, d)
        patch("%s Handle Cup %s" % (nm, d), d, rnd([(x-.105,.848),(x+.105,.848),(x+.105,.898),(x-.105,.898)], .024, 4), GAP, .002, .004)
        box("%s Handle %s" % (nm, d), proj(d, x-.005, .876, .012), (.175,.024,.024), BLK, .009, 2)
# front
cur = NAME
GRL = rnd([(-.36,.578),(.36,.578),(.425,.722),(-.425,.722)], .05); patch("Grille", 'F', GRL, GAP, .012, step=.06); ribbon("Grille Frame", 'F', GRL, BLK, .024, .026, True)
for i in range(1, 6): z = .578+.024*i; w = .355+.065*(z-.578)/.144; ribbon("Grille Bar %d" % i, 'F', [(-w,z),(w,z)], BLK, .006, .020, step=.07)
for i in range(-11, 12): ribbon("Grille Rib %02d" % (i+12), 'F', [(i*.0315,.588),(i*.0345,.712)], BLK, .005, .019, step=.07)
patch("Grille Badge", 'F', [(.055*math.cos(t*math.pi/10), .652+.024*math.sin(t*math.pi/10)) for t in range(20)], CHR, .026, step=.2)
SL = rnd([(-.60,.352),(.60,.352),(.54,.402),(-.54,.402)], .02); patch("Lower Intake", 'F', SL, GAP, .006, step=.05)
ribbon("Front Bumper Seam", 'F', [(-.88,.560),(.88,.560)], GAP, .009, .008, step=.03)
for d, s in (('L', 1), ('R', -1)):
    c = 'F'+d; HL = rnd(corner('F', s, [('y',.465,.588),('x',2.24,.592),('x',2.17,.690),('y',.455,.724)]), [.02,.03,.03,.02])
    patch("Headlight Housing "+d, c, HL, SIL, .007, .012, .05)
    patch("Headlight Well "+d, c, grow(HL, -.004), GAP, .002, step=.08, rim=False)
    for i, y in enumerate((.55, .70)):
        q = proj('F', s*y, .655, -.012); me = lathe([(.05,.0),(.042,.014),(.024,.026),(1e-6,.028)], 20); me.transform(Matrix.Translation(q) @ Matrix.Rotation(-math.pi/2+s*.25, 4, 'Z')); add("Headlight Bulb %s %d" % (d, i), smooth(me), CHR)
    patch("Corner Signal "+d, c, rnd(corner('F', s, [('y',.815,.604),('x',2.27,.604),('x',2.22,.672),('y',.815,.672)]), .01), AMB, .013, step=.04)
    ribbon("Headlight Divider "+d, 'F', [(s*.80,.592),(s*.80,.716)], GAP, .007, .012, step=.04)
    patch("Headlight Lens "+d, c, HL, CLR, .024, .018, .05); ribbon("Headlight Edge "+d, c, HL, GAP, .010, .008, True, .05)
    c = 'B'+d; TL = rnd(corner('B', s, [('y',.665,.672),('x',-2.60,.668),('x',-2.47,.80),('x',-2.56,.935),('y',.70,.945)]), [.03,.06,.12,.06,.05], 6)
    patch("Tail Light "+d, c, TL, RED, .012, .016, .045); ribbon("Tail Light Edge "+d, c, TL, GAP, .012, .008, True, .04)
    patch("Reverse Light "+d, 'B', mir(rnd([(.70,.70),(.785,.70),(.785,.745),(.70,.745)], .012), s), WHT, .018, .012, .04)
    ribbon("Fuel Door" if s < 0 else "Rear Side Seam", d, rnd([(-1.93,.80),(-1.93,.93),(-2.08,.93),(-2.08,.80)], .02) if s < 0 else [(-1.90,.62),(-2.1,.625)], GAP, .005, .001, s < 0)
ribbon("Rear Bumper Seam", 'B', [(-.88,.640),(.88,.640)], GAP, .009, .008, step=.03)
patch("Rear Bumper Strip", 'B', rnd([(-.80,.455),(.80,.455),(.80,.505),(-.80,.505)], .02), BLK, .012, step=.10)
cur = "Trunk"; patch("Trunk Trim", 'B', rnd([(-.625,.70),(.625,.70),(.635,.875),(-.635,.875)], .025), BLK, .007, step=.05)
def plate(nm, d, z, g):
    x = proj(d, 0, z).x+g*.018; box(nm+" Plate", (x,0,z), (.010,.31,.15), WHT, .003, 1); face = x+g*(.0085 if not LOD else .013)
    text(nm+" Plate Number", "GRID 02", .085, d, 0, z-.012, NVY, at=face, sx=.85); text(nm+" Plate State", "NEW YORK", .026, d, 0, z+.052, NVY, at=face, res=1)
    box(nm+" Plate Holder", (x-g*.008,0,z), (.012,.33,.17), BLK, .004, 1)
plate("Rear", 'B', .785, -1); cur = NAME; plate("Front", 'F', .462, 1)
for nm, x in (("Front", 2.50), ("Rear", -2.72)): box(nm+" Bumper Core", (x,0,.44), (.10,1.30,.16), GAP, .01, 1)
box("Exhaust", (-2.72,.52,.215), (.22,.055,.055), CHR, .02, 3)

# ------------------------------------------------------------------ wheels: one of each mesh, used four times
tyre = smooth(lathe([(.205,-.098),(.29,-.112),(.318,-.104),(.331,-.08),(.335,-.03),(.335,.03),(.331,.08),(.318,.104),(.29,.112),(.216,.100)], 48)); tyre.materials.append(RUB); tyre.name = "T02 Tyre"
rim = smooth(lathe([(.205,-.095),(.200,.02),(.218,.088),(.222,.104),(.212,.106),(.200,.080),(.188,.058),(.165,.052),(.135,.074),(.10,.082),(1e-6,.082)], 48), 40); rim.materials.append(STL); rim.name = "T02 Wheel"
hub = smooth(lathe([(.080,.080),(.079,.098),(.066,.110),(.040,.116),(.036,.128),(1e-6,.131)], 24)); hub.materials.append(CHR); hub.name = "T02 Hub Cap"
V = []; F = []
for k in range(12):
    a = 2*math.pi*k/12; c, s_ = math.cos(a), math.sin(a)
    for j in range(8):
        t = 2*math.pi*j/8; u, w = .150+.012*math.cos(t), .019*math.sin(t); V.append((u*c-w*s_, .0665+(.150-u)*.75, u*s_+w*c))
    F.append(tuple(range(k*8+7, k*8-1, -1)))
slot = raw(V, F); slot.materials.append(RUB); slot.name = "T02 Wheel Slots"
if slot.polygons[0].normal.y < 0: slot.flip_normals()
for nm, x in AX.items():
    for d, s in (('L', 1), ('R', -1)):
        cur = NAME; g = group("Wheel %s %s" % (nm, d), (x, s*.852, .335), NAME)
        if s < 0: GR[g].rotation_euler.z = math.pi
        for me in (tyre, rim, hub, slot):
            o = bpy.data.objects.new("%s %s %s" % (me.name, nm, d), me); col.objects.link(o); o.parent = GR[g]
cur = NAME

# ------------------------------------------------------------------ roof light
sx, zr = -.35, 1.481
box("Roof Light Base", (sx,0,zr+.004), (.12,.52,.03), BLK, .008); box("Roof Light", (sx,0,zr+.078), (.085,.42,.125), BLK, .008)
for s, d in ((1,'L'),(-1,'R')): box("Roof Light Amber "+d, (sx,s*.235,zr+.075), (.10,.055,.12), AMB, .014, 3)
for d, g in (('F',1),('B',-1)):
    X = sx+g*(.0468 if not LOD else .050); text("Roof Number "+d, "GRID 02", .085, d, 0, zr+.078, SGN, at=X, bold=.03, sx=.72)
    for s in (-1, 1):
        for w, z in (("OFF", .098), ("DUTY", .060)): text("Roof %s %s %d" % (w, d, s), w, .032, d, s*.172, zr+z, SGN, at=X, sx=.8, res=1)
me = lathe([(.0035,0),(.0018,.62)], 6); me.transform(Matrix.Translation((1.32,-.80,.93)) @ Matrix.Rotation(math.pi/2-.12, 4, 'X')); add("Antenna", smooth(me), BLK)

# ------------------------------------------------------------------ inside
for d, s in (('L', 1), ('R', -1)):
    box("Seat Cushion "+d, (.24,s*.37,.50), (.52,.56,.17), VIN, .05, 3, -.10); box("Seat Back "+d, (-.13,s*.37,.80), (.15,.54,.58), VIN, .05, 3, -.20); box("Headrest "+d, (-.22,s*.37,1.13), (.09,.27,.15), VIN, .035, 3, -.12)
    box("Seat Base "+d, (.22,s*.37,.34), (.44,.46,.18), GAP, .01, 1)
    cur = "Front Door "+d; box("Front Armrest "+d, (.45,s*.765,.74), (.55,.06,.07), DSH, .02); cur = "Rear Door "+d; box("Rear Armrest "+d, (-.50,s*.765,.74), (.45,.06,.07), DSH, .02); cur = NAME
box("Rear Seat Base", (-.82,0,.34), (.36,1.44,.18), GAP, .01, 1); box("Rear Cushion", (-.80,0,.50), (.50,1.46,.18), VIN, .05, 3, -.10); box("Rear Backrest", (-1.17,0,.85), (.15,1.44,.52), VIN, .05, 3, -.24)
box("Parcel Shelf", (-1.55,0,.985), (.62,1.52,.03), GAP, .008); box("Dashboard", (.90,0,.89), (.34,1.54,.22), DSH, .06, 3); box("Instrument Hood", (.80,.37,1.0), (.20,.42,.07), DSH, .03, 3)
box("Console", (.70,0,.66), (.28,.30,.34), DSH, .03); box("Meter", (.74,-.02,1.035), (.10,.17,.06), BLK, .01); text("Meter Digits", "2.00", .036, 'B', -.02, 1.035, LED, at=.6885, res=1)
def ring(name, c, R, r, tilt, m, n=28, k=6):
    V = [((R+r*math.cos(b))*math.cos(a), (R+r*math.cos(b))*math.sin(a), r*math.sin(b)) for i in range(n) for a in (2*math.pi*i/n,) for j in range(k) for b in (2*math.pi*j/k,)]
    F = [(i*k+j, ((i+1) % n)*k+j, ((i+1) % n)*k+(j+1) % k, i*k+(j+1) % k) for i in range(n) for j in range(k)]
    me = raw(V, F); me.transform(Matrix.Translation(c) @ Matrix.Rotation(tilt, 4, 'Y')); return add(name, smooth(me, 60), m)
ring("Steering Wheel", (.60,.37,.96), .185, .014, -1.15, BLK)
box("Steering Spoke", (.605,.37,.955), (.05,.35,.03), BLK, .01, 1, -1.15+math.pi/2); box("Steering Hub", (.61,.37,.95), (.05,.13,.10), BLK, .02, 2, -.42); box("Steering Column", (.72,.37,.90), (.24,.06,.06), DSH, .02, 1, .42)
box("Partition Lower", (-.33,0,.60), (.03,1.46,.66), VIN, .01); box("Partition Window", (-.33,0,1.13), (.008,1.30,.40), CLR, .002, 1)
for y in (-.66,0,.66): box("Partition Post %d" % round(y*100), (-.33,y,1.13), (.025,.025,.42), BLK, .005, 1)
me = raw([(.33,-.11,1.275),(.33,.11,1.275),(.35,.11,1.335),(.35,-.11,1.335),(.345,-.11,1.272),(.345,.11,1.272),(.365,.11,1.332),(.365,-.11,1.332)], [(0,1,2,3),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]); add("Inside Mirror", me, BLK)

# ------------------------------------------------------------------ report
VL.update(); dg = bpy.context.evaluated_depsgraph_get(); tri = {}
for o in col.objects:
    if o.type == 'MESH': o.data.calc_loop_triangles(); tri[o.name] = len(o.data.loop_triangles)
kind = {}
for k, n in tri.items():
    w = ' '.join(k.split()[1:3]); kind[w] = kind.get(w, 0)+n
result = {"triangles": sum(tri.values()), "objects": len(col.objects), "misses": misses[:8], "solver_fallbacks": len(fallbacks), "kinds": sorted(((n, k) for k, n in kind.items()), reverse=True)[:24]}
