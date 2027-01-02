# What the main character wears: jeans, tee and long sleeves are cut out of a shell around the body, made wide and dropped onto it by Blender's cloth
# simulation, so that the folds are those of falling cloth. Skate shoes and the beanie are built from curves.
import bpy, bmesh, math
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from hero_body import J, mesh, coords, compact

sm = lambda a, b, x: (lambda t: t*t*(3-2*t))(np.clip((np.asarray(x, float)-a)/(b-a), 0, 1))

def curve(t, x): return np.interp(x, [p[0] for p in t], [p[1] for p in t])
def dress(o, n):
    m = o.modifiers.new("s", "SUBSURF"); m.levels = m.render_levels = n; m.boundary_smooth = "PRESERVE_CORNERS"; bpy.context.view_layer.objects.active = o; bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.ops.object.modifier_apply(modifier="s")

def panels(o, cls):
    "UV: the cloth cut along the lines where the class of the faces changes, laid flat before it is worn"
    bpy.context.view_layer.objects.active = o; bpy.ops.object.select_all(action="DESELECT"); o.select_set(True)
    bm = bmesh.new(); bm.from_mesh(o.data)
    for e in bm.edges: e.seam = len(e.link_faces) < 2 or cls[e.link_faces[0].index] != cls[e.link_faces[1].index]
    bm.to_mesh(o.data); bm.free(); a = o.data.attributes.new("panel", "INT", "FACE"); a.data.foreach_set("value", np.asarray(cls, np.int32))
    if not o.data.uv_layers: o.data.uv_layers.new(name="UV")
    bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.uv.select_all(action="SELECT"); bpy.ops.uv.unwrap(method="CONFORMAL", margin=.0); bpy.ops.uv.average_islands_scale(); bpy.ops.object.mode_set(mode="OBJECT")
    # every panel upright: its uv axis that runs with -z of the cloth points down
    m = o.data; uv = np.zeros(len(m.loops)*2); m.uv_layers[0].data.foreach_get("uv", uv); uv = uv.reshape(-1, 2); co = coords(o); lv = np.zeros(len(m.loops), int); m.loops.foreach_get("vertex_index", lv)
    pl = np.concatenate([[p.material_index*0+cls[p.index]]*p.loop_total for p in m.polygons]); p3 = co[lv]
    for c in np.unique(pl):
        k = pl == c; u = uv[k]-uv[k].mean(0); z = p3[k][:, 2]-p3[k][:, 2].mean()
        A = np.linalg.lstsq(u, z, rcond=None)[0]; a = math.atan2(A[0], A[1]); R = np.array([[math.cos(a), -math.sin(a)], [math.sin(a), math.cos(a)]]); u = u@R.T
        L = np.linalg.norm(np.diff(p3[k], axis=0), axis=1); l2 = np.linalg.norm(np.diff(u, axis=0), axis=1); s = L.sum()/l2.sum(); uv[k] = u*s   # metres
    return uv, pl
def remember(o):
    c = coords(o); m = o.data; v = np.zeros(len(m.loops), int); m.loops.foreach_get("vertex_index", v)
    for n, a in (("R1", c[:, :2]), ("R2", c[:, 1:])): l = m.uv_layers.new(name=n); l.data.foreach_set("uv", a[v].astype(np.float32).ravel())
def shelve(uv, pl, box, gap=.012):
    "puts the panels side by side into box (x0 y0 x1 y1 of the picture) with one scale for all; returns the scale: picture per metre"
    ids = list(np.unique(pl)); size = {c: np.ptp(uv[pl == c], axis=0) for c in ids}; W, H = box[2]-box[0], box[3]-box[1]
    best = 0
    for s in np.linspace(.2, 6, 2000):
        x = y = row = 0; ok = True
        for c in sorted(ids, key=lambda c: -size[c][1]):
            w, h = size[c]*s+gap
            if x+w > W+1e-6: x = 0; y += row; row = 0
            if w > W or y+h > H: ok = False; break
            row = max(row, h); x += w
        if ok: best = s
    x = y = row = 0; out = uv.copy()
    for c in sorted(ids, key=lambda c: -size[c][1]):
        w, h = size[c]*best+gap
        if x+w > W+1e-6: x = 0; y += row; row = 0
        k = pl == c; out[k] = (uv[k]-uv[k].min(0))*best+gap/2+[box[0]+x, box[1]+y]; row = max(row, h); x += w
    return out, best

def drop(o, pins, solid, frames, grow, stiff=(8, 1.2), mass=.25, press=0):
    "cloth simulation; pins: weight for every vertex, solid: objects it falls onto"
    g = o.vertex_groups.new(name="pin")
    for i, w in enumerate(pins):
        if w > .001: g.add([i], float(w), "REPLACE")
    for s in solid:
        if not any(m.type == "COLLISION" for m in s.modifiers): s.modifiers.new("c", "COLLISION")
        s.collision.thickness_outer = .004; s.collision.cloth_friction = 12; s.collision.use_culling = True
    m = o.modifiers.new("cloth", "CLOTH"); c = m.settings; c.quality = 7; c.mass = mass; c.tension_stiffness = c.compression_stiffness = stiff[0]; c.shear_stiffness = stiff[0]*.5; c.bending_stiffness = stiff[1]; c.air_damping = 2
    c.tension_damping = c.compression_damping = 5; c.vertex_group_mass = "pin"; c.pin_stiffness = 1; c.shrink_min = -grow; m.collision_settings.distance_min = .004; m.collision_settings.collision_quality = 3; m.collision_settings.use_self_collision = False
    m.point_cache.frame_end = frames
    s = bpy.context.scene; s.frame_start = 1; s.frame_end = frames
    for f in range(1, frames+1): s.frame_set(f)
    p = coords(o, True); o.modifiers.remove(m); s.frame_set(1); o.data.vertices.foreach_set("co", p.ravel()); o.data.update()
def relax(co, faces, n, k=.5, w=None):
    e = np.array(sorted({tuple(sorted((f[i], f[(i+1) % len(f)]))) for f in faces for i in range(len(f))})); d = np.zeros(len(co)); np.add.at(d, e[:, 0], 1); np.add.at(d, e[:, 1], 1)
    for _ in range(n):
        s = np.zeros_like(co); np.add.at(s, e[:, 0], co[e[:, 1]]); np.add.at(s, e[:, 1], co[e[:, 0]]); q = co+(s/d[:, None]-co)*k; co = q if w is None else co+(q-co)*w[:, None]
    return co

def legx(z):  # middle of a leg at height z: hip, knee, ankle
    h, k, a = J["hip_l"], J["kn_l"], J["an_l"]; return np.stack([np.interp(z, [a[2], k[2], h[2]], [a[i], k[i], h[i]]) for i in (0, 1)], -1)

def jeans(b, solid):
    f, _ = b.part("helper-tights"); W = b.W; arm = W[:, [i for i, n in enumerate(b.names) if n.split("_")[0] in ("upperarm", "lowerarm", "hand", "clavicle")]].sum(1); co = b.co
    top, low = 1.015, .115; f = [q for q in f if all(low < co[v][2] < top and arm[v] < .3 for v in q)]; ix, p, f = compact(co, f)
    s = np.sign(p[:, 0]); z = p[:, 2]; ax = legx(z); ax[:, 0] *= s; r = p[:, :2]-ax; n = np.linalg.norm(r, axis=1); leg = sm(.86, .74, z)
    want = curve([(.05, .097), (.12, .096), (.22, .084), (.45, .075), (.62, .080), (.80, .092)], z); new = r/np.maximum(n, 1e-6)[:, None]*np.maximum(n+.012, want)[:, None]; q = p.copy(); q[:, :2] = ax+new
    mid = np.abs(q[:, 0]) < .006; q[mid & (z < .80), 0] = (s*.006)[mid & (z < .80)]; bad = np.sign(q[:, 0]) != s; q[bad, 0] = s[bad]*.006
    o0 = mesh("n", p, f); nn = np.zeros(len(p)*3); o0.data.vertices.foreach_get("normal", nn); nn = nn.reshape(-1, 3); bpy.data.objects.remove(o0); p = q*leg[:, None]+(p+nn*.013)*(1-leg)[:, None]
    # the legs reach down over the shoes: two more rows
    bm = bmesh.new(); vs = [bm.verts.new(c) for c in p]; [bm.faces.new([vs[i] for i in q]) for q in f]; bm.edges.index_update()
    ring = [e for e in bm.edges if len(e.link_faces) == 1 and max(v.co.z for v in e.verts) < .3]
    for z1, wide in ((.080, 1.0), (.034, 1.03)):
        g = bmesh.ops.extrude_edge_only(bm, edges=ring)["geom"]; ring = [e for e in g if isinstance(e, bmesh.types.BMEdge)]
        for v in {v for e in ring for v in e.verts}: c = legx(np.array([z1]))[0]; c[0] *= math.copysign(1, v.co.x); d = Vector((v.co.x-c[0], v.co.y-c[1]+.012)); d = d.normalized()*(.095*wide); v.co = Vector((c[0]+d.x, c[1]-.012+d.y*1.08, z1))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); m = bpy.data.meshes.new("jeans"); bm.to_mesh(m); bm.free(); o = bpy.data.objects.new("jeans", m); bpy.context.scene.collection.objects.link(o); m.polygons.foreach_set("use_smooth", [True]*len(m.polygons))
    if sum(p.normal.x*(p.center.x-math.copysign(.12, p.center.x)) for p in m.polygons if p.center.z < .5) < 0: m.flip_normals()
    dress(o, 1); cls = [(1 if p.center.x > 0 else 0)*2+(1 if p.normal.y < 0 else 0) for p in o.data.polygons]; tidy(o, cls); uv, pl = panels(o, cls); remember(o); c = coords(o); drop(o, sm(.955, .985, c[:, 2]), solid, 40, .045, (12, 1.6)); q = coords(o); o.data.vertices.foreach_set("co", relax(q, [tuple(p.vertices) for p in o.data.polygons], 14, .5, sm(.16, .08, c[:, 2])).ravel()); o.data.update(); return o, uv, pl
def tidy(o, cls):
    "lonely faces join the class around them, so that the seams run straight"
    bm = bmesh.new(); bm.from_mesh(o.data); bm.faces.ensure_lookup_table()
    for _ in range(6):
        new = list(cls)
        for f in bm.faces:
            n = [cls[g.index] for e in f.edges for g in e.link_faces if g is not f]
            if n and max(set(n), key=n.count) != cls[f.index] and n.count(cls[f.index]) < 2: new[f.index] = max(set(n), key=n.count)
        cls[:] = new
    bm.free()

def armt(p, q):  # 0 shoulder, 1 elbow, 2 wrist, and the distance from the bone
    a, e, h = J["sh_"+q], J["el_"+q], J["ha_"+q]; t1 = (p-a)@(e-a)/((e-a)@(e-a)); t2 = (p-e)@(h-e)/((h-e)@(h-e)); up = t1 < 1; t = np.where(up, np.minimum(t1, 1), 1+np.maximum(t2, 0)); c = np.where(up[:, None], a+(e-a)*t1[:, None], e+(h-e)*t2[:, None]); return t, p-c

def sleeves(b, solid):
    f, _ = b.part("helper-tights"); T = []; P = []; co = b.co; out = np.zeros(len(co)) 
    side = np.where(co[:, 0] > 0, 1, 0); t = np.zeros(len(co)); r = np.zeros_like(co)
    for k, q in ((1, "l"), (0, "r")): i = side == k; t[i], r[i] = armt(co[i], q)
    arm = b.W[:, [i for i, n in enumerate(b.names) if n.split("_")[0] in ("upperarm", "lowerarm", "hand")]].sum(1); f = [q for q in f if all(t[v] > .30 and arm[v] > .6 for v in q)]; ix, p, f = compact(co, f); tt = t[ix]; rr = r[ix]; n = np.linalg.norm(rr, axis=1)
    want = curve([(.3, .045), (.9, .045), (1.4, .041), (1.85, .035), (2.0, .033)], tt); p = p+rr/n[:, None]*(np.maximum(want, n+.006)-n)[:, None]
    o = mesh("sleeves", p, f); dress(o, 1); c = coords(o); s = c[:, 0] > 0; tt = np.where(s, armt(c, "l")[0], armt(c, "r")[0])
    cls = [(2 if p.center.x > 0 else 0)+(1 if p.normal.y < 0 else 0) for p in o.data.polygons]; tidy(o, cls); uv, pl = panels(o, cls); remember(o); drop(o, np.maximum(sm(.5, .4, tt), sm(1.90, 1.95, tt)), solid, 30, .085, (8, .6)); return o, uv, pl

HEM = .765                                                    # where the tee ends; the same number is in art/hero_paint.py
def crew(a, k=0):
    "the neckline: a = angle around the neck, 0 in front; k from 0, the seam of the ribbed collar, to 1, its upper edge close to the neck"
    c, s = np.cos(a), np.sin(a); up = 1-((1+c)/2)**2; f = .5+.5*c
    return np.stack([s*(.080-.019*k), -.018-c*(.071+.010*f-(.012+.001*f)*k), 1.447+.045*up+(.017-.003*f)*k], -1)
def tee(b, solid):
    "oversize: straight from the armpits down over the hips, wide sleeves nearly to the elbow, a ribbed crew neck"
    f, _ = b.part("helper-tights"); co = b.co; W = b.W; neck = W[:, b.names.index("neck_01")]+W[:, b.names.index("head")]; side = co[:, 0] > 0; t = np.where(side, armt(co, "l")[0], armt(co, "r")[0]); arm = W[:, [i for i, n in enumerate(b.names) if n.split("_")[0] in ("upperarm", "lowerarm", "hand")]].sum(1)
    fb, _ = b.part("body"); skin = BVHTree.FromPolygons([tuple(c) for c in co], fb)
    def off(p, k, gap):                                        # not closer to the skin than gap
        for i in np.nonzero(k)[0]:
            q, n, _, _ = skin.find_nearest(Vector(p[i])); d = (Vector(p[i])-q).dot(n)
            if d < gap: p[i] = np.array(q+n*gap)
        return p
    f = [q for q in f if all(co[v][2] > 1.03 and (arm[v] < .5 or t[v] < .93) and neck[v] < .62 for v in q)]; ix, p, f = compact(co, f); arm, t = arm[ix], t[ix]
    o0 = mesh("n", p, f); nn = np.zeros(len(p)*3); o0.data.vertices.foreach_get("normal", nn); nn = nn.reshape(-1, 3); bpy.data.objects.remove(o0)
    rim = {}
    for q in f:
        for i in range(len(q)): e = tuple(sorted((q[i], q[(i+1) % len(q)]))); rim[e] = rim.get(e, 0)+1
    neckv = sorted({v for e, n in rim.items() if n == 1 for v in e if p[v][2] > 1.38 and abs(p[v][0]) < .20})
    up = sm(1.40, 1.36, p[:, 2]); loose = .005+.012*up*(1-arm)+.026*sm(.30, .8, t)*arm; p = p+nn*loose[:, None]
    wide = lambda z: np.stack([np.interp(z, [HEM, .90, 1.05, 1.25], [.200, .194, .180, .166]), np.interp(z, [HEM, .90, 1.05, 1.25], [.138, .134, .116, .104])], -1)      # half width and half depth it hangs with
    w = wide(p[:, 2]); q = np.stack([p[:, 0]/w[:, 0], (p[:, 1]+.018)/w[:, 1]], -1); r = np.maximum(np.linalg.norm(q, axis=1), 1e-6); k = 1+(np.maximum(1/r, 1)-1)*sm(1.33, 1.22, p[:, 2])*(1-np.clip(arm*2, 0, 1)); p[:, 0] *= k; p[:, 1] = (p[:, 1]+.018)*k-.018
    A = np.arange(96)/96*2*np.pi; table = {}
    def line(a, k):                                            # the neckline laid on the skin as one even curve
        if k not in table:
            c = off(crew(A, k), np.ones(96, bool), .007 if k < 1 else .0045)
            for _ in range(40): c = c*.5+(np.roll(c, 1, 0)+np.roll(c, -1, 0))*.25
            table[k] = off(c, np.ones(96, bool), .004)
        return np.array([np.interp(a % (2*np.pi), np.append(A, 2*np.pi), np.append(table[k][:, i], table[k][0, i])) for i in range(3)])
    nxt = {}
    for (u, v), n in rim.items():
        if n == 1 and u in neckv and v in neckv: nxt.setdefault(u, []).append(v); nxt.setdefault(v, []).append(u)
    loop = [min(neckv, key=lambda v: p[v][1]+abs(p[v][0]))]; loop.append(max(nxt[loop[0]], key=lambda v: p[v][0]))      # once around, to his left first
    while True:
        n = [v for v in nxt[loop[-1]] if v != loop[-2]]
        if not n or n[0] == loop[0]: break
        loop.append(n[0])
    raw = np.unwrap([math.atan2(p[v][0], -(p[v][1]+.018)) for v in loop]); even = raw[0]+np.arange(len(loop))/len(loop)*2*np.pi; print("neckline", len(loop), "of", len(neckv), "corners")
    for v, a in zip(loop, raw*.25+even*.75): p[v] = line(a, 0)
    fixed = np.zeros(len(p), bool); fixed[neckv] = True; rho = np.hypot(p[:, 0]/.080, (p[:, 1]+.018)/.076); near_ = (rho < 2.8) & (p[:, 2] > 1.30) & ~fixed
    for _ in range(8): p = relax(p, f, 6, .5, np.where(fixed, 0, sm(2.8, 1.6, rho)*sm(1.30, 1.36, p[:, 2]))); p = off(p, near_, .007)      # the cloth around the neck lies evenly
    bm = bmesh.new(); vs = [bm.verts.new(c) for c in p]; [bm.faces.new([vs[i] for i in q]) for q in f]; bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.0005); neck = [e for e in bm.edges if len(e.link_faces) == 1 and min(v.co.z for v in e.verts) > 1.38 and max(abs(v.co.x) for v in e.verts) < .20]; print("neckline", len(neck), "edges")
    rib = bm.verts.layers.deform.verify()
    for k in (.10, .55, 1):
        g = bmesh.ops.extrude_edge_only(bm, edges=neck)["geom"]; neck = [e for e in g if isinstance(e, bmesh.types.BMEdge)]
        for v in {v for e in neck for v in e.verts}: v.co = Vector(line(math.atan2(v.co.x, -(v.co.y+.018)), k)); v[rib][0] = k
    ring = [e for e in bm.edges if len(e.link_faces) == 1 and max(v.co.z for v in e.verts) < 1.12 and max(abs(v.co.x) for v in e.verts) < .22]
    def hang(vs, z):
        for v in vs: d = Vector((v.co.x/.185, (v.co.y+.018)/.130)).normalized(); w = wide(z); v.co = Vector((d.x*w[0], d.y*w[1]-.018, z))
    hang({v for e in ring for v in e.verts}, 1.035)
    for z1 in (.990, .945, .900, .855, .810, HEM):
        g = bmesh.ops.extrude_edge_only(bm, edges=ring)["geom"]; ring = [e for e in g if isinstance(e, bmesh.types.BMEdge)]; hang({v for e in ring for v in e.verts}, z1)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); m = bpy.data.meshes.new("tee"); bm.to_mesh(m); bm.free(); o = bpy.data.objects.new("tee", m); bpy.context.scene.collection.objects.link(o); m.polygons.foreach_set("use_smooth", [True]*len(m.polygons)); o.vertex_groups.new(name="rib")
    if sum(p.normal.x*p.center.x for p in m.polygons if p.center.z < 1.2) < 0: m.flip_normals()
    dress(o, 2); c = coords(o); band = np.array([next((g.weight for g in v.groups if g.group == 0), 0) for v in o.data.vertices]); c = off(c, (c[:, 2] > 1.38) & (np.abs(c[:, 0]) < .16) & (band < .001), .005); o.data.vertices.foreach_set("co", c.ravel()); o.data.update()
    cen = np.array([p.center for p in o.data.polygons]); nor = np.array([p.normal for p in o.data.polygons]); (tl, rl), (tr, rr) = armt(cen, "l"), armt(cen, "r"); s = cen[:, 0] > 0; ta = np.where(s, tl, tr); ra = np.linalg.norm(np.where(s[:, None], rl, rr), axis=1); isarm = (ta > .24) & (ra < .095) & (np.abs(cen[:, 0]) > .19)
    cls = [int((2 if x[0] > 0 else 4) if k else 0)+(1 if n[1] < 0 else 0) for x, n, k in zip(cen, nor, isarm)]; tidy(o, cls)
    for p in o.data.polygons:                                  # the collar is a strip of its own, joined at the shoulders
        if band[list(p.vertices)].mean() > .07: cls[p.index] = 6 if p.center.y < -.018 else 7
    uv, pl = panels(o, cls); remember(o)
    v = np.zeros(len(o.data.loops), int); o.data.loops.foreach_get("vertex_index", v); l = o.data.uv_layers["R2"].data; l.foreach_set("uv", np.stack([band[v], c[v, 2]], -1).astype(np.float32).ravel())      # for the paint: how far up the collar
    rho = np.hypot(c[:, 0]/.080, (c[:, 1]+.018)/.076); pin = np.maximum(sm(1.55, 1.12, rho)*(c[:, 2] > 1.40), band > .01); drop(o, pin, solid, 34, .045, (9, .35)); q = coords(o)
    s = q[:, 0] > 0; away = np.where(s, armt(q, "l")[0], armt(q, "r")[0]); w = np.maximum(.15+.85*sm(.35, .65, away)*(np.abs(c[:, 0]) > .205), sm(1.30, 1.36, c[:, 2])*(np.abs(c[:, 0]) < .13))*(1-pin); F = [tuple(p.vertices) for p in o.data.polygons]; q = relax(q, F, 14, .5, w)
    yoke = sm(2.6, 1.8, rho)*sm(1.28, 1.36, c[:, 2])*(band < .001)
    for _ in range(5): q = off(relax(q, F, 12, .5, yoke), yoke > .01, .005)                       # no crumbs where the collar is sewn on
    o.data.vertices.foreach_set("co", q.ravel()); o.data.update(); return o, uv, pl

def shoe():
    "left skate shoe of 2002: fat tongue, thick laces, cup sole. Ankle at 0, toe towards -y, sole at -.082. Returns objects with a class for the paint"
    out = []; X = np.linspace(0, 1, 49)
    L0, L1 = -.082, .203                                     # heel, toe
    half = [(-.082, .012), (-.078, .024), (-.066, .034), (-.04, .040), (0, .0415), (.05, .046), (.10, .0525), (.14, .0515), (.17, .044), (.19, .030), (.200, .014), (.203, .004)]
    lean = lambda x: .006*np.sin(np.clip((x+.02)/.2, 0, 1)*np.pi)       # the inner side is straighter
    def grid(P, nu, nv, name, closed=True):
        v = np.array([[P(i/nu, j/nv) for i in range(nu if closed else nu+1)] for j in range(nv+1)]); n1 = v.shape[1]; f = [(j*n1+i, j*n1+(i+1) % n1, (j+1)*n1+(i+1) % n1, (j+1)*n1+i) for j in range(nv) for i in range(nu if closed else nu)]
        uv = [];  [uv.extend([(i/nu, j/nv), ((i+1)/nu, j/nv), ((i+1)/nu, (j+1)/nv), (i/nu, (j+1)/nv)]) for j in range(nv) for i in range(nu)]
        return mesh(name, v.reshape(-1, 3), f, uv)
    B = lambda x, y, z: (y, -x, z)                          # shoe directions (ahead, to his left, up) to Blender's
    ring = lambda u: .0605+.1425*np.sign(np.cos(u*2*np.pi))*abs(np.cos(u*2*np.pi))**.88
    def sole(u, v):
        x = ring(u); s = np.sin(u*2*np.pi); w = float(np.interp(x, [p[0] for p in half], [p[1] for p in half]))+.0045; prof = [(0, 0, -.082), (.96, 1, -.082), (1, 1, -.078), (1.0, 1, -.070), (1.01, 1, -.058), (.995, 1, -.050), (.93, 1, -.047)]; k = v*(len(prof)-1); i = min(len(prof)-2, int(k)); g = k-i
        r = prof[i][0]*(1-g)+prof[i+1][0]*g; z = prof[i][2]*(1-g)+prof[i+1][2]*g; z += .010*max(0, (x-.15)/.05)**2*(1 if z < -.06 else .8)  # the toe turns up
        side = np.sign(s)*abs(s)**.75 if abs(s) < 1 else s; return B(.0605+(x-.0605)*r*1.01, side*w*r+lean(x), z)
    out.append(grid(sole, 64, 18, "sole"))
    top = [(-.082, -.045), (-.080, .010), (-.070, .022), (-.05, .028), (-.02, .030), (.02, .026), (.05, .008), (.08, -.010), (.11, -.021), (.14, -.027), (.17, -.031), (.19, -.034), (.200, -.038), (.203, -.044)]
    def upper(u, v):
        x = L0+.002+(L1-L0-.004)*(.5-.5*np.cos(v*np.pi)); a = (u-.25)*2*np.pi; w = float(np.interp(x, [p[0] for p in half], [p[1] for p in half])); h = float(np.interp(x, [p[0] for p in top], [p[1] for p in top])); c, s = np.cos(a), np.sin(a); lo = -.056+.008*max(0, (x-.15)/.05)**2
        z = (h+lo)/2+(h-lo)/2*np.sign(s)*abs(s)**(.72 if s > 0 else .3); narrow = 1-.40*sm(-.03, .035, z)*(1 if x < .06 else 0)*sm(.07, .03, x); y = np.sign(c)*abs(c)**.70*w*narrow
        return B(x-(.012*sm(-.03, .02, z) if x < -.05 else 0)*-1, y+lean(x), z)
    out.append(grid(upper, 56, 44, "upper"))
    def tongue(u, v):
        t = v; a = u*2*np.pi; c = np.array([.052-.040*t, 0, -.004+.066*t]); w, th = .029*(1-.12*t)*(1 if t < .92 else .8), .010*(1 if t < .92 else .6); return B(c[0]+np.sin(a)*th*.8, np.cos(a)*w, c[2]+np.sin(a)*th*.55)
    out.append(grid(tongue, 24, 14, "tongue"))
    def collar(u, v):
        a = u*2*np.pi; k = v*2*np.pi; cx = -.020+.044*np.cos(a); r = .0075; z = .026-.004*np.cos(a); return B(cx+np.cos(a)*np.cos(k)*r, np.sin(a)*(.027+np.cos(k)*r), z+np.sin(k)*r*1.2)
    out.append(grid(collar, 32, 9, "collar"))
    lv, lf, luv = [], [], []
    for i in range(6):                                       # laces, wide and flat, crossing over the tongue
        x = .028+.0155*i; h = float(np.interp(x, [p[0] for p in top], [p[1] for p in top])); K = 9
        for k in range(K+1):
            s = k/K*2-1; y = s*(.026+.0008*i); z = h+.0075-.010*abs(s)**3; dx = .004*s*(1 if i % 2 else -1)
            for e in range(6): a = e/6*2*np.pi; lv.append(B(x+dx+np.cos(a)*.0052, y, z+np.sin(a)*.0026+.45*0))
        b0 = i*(K+1)*6
        for k in range(K):
            for e in range(6): lf.append((b0+k*6+e, b0+k*6+(e+1) % 6, b0+(k+1)*6+(e+1) % 6, b0+(k+1)*6+e)); luv += [(k/K, e/6), (k/K, (e+1)/6), ((k+1)/K, (e+1)/6), ((k+1)/K, e/6)]
    out.append(mesh("laces", np.array(lv), lf, luv))
    for o in out:
        me = o.data; bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free(); c = coords(o)+J["an_l"]; me.vertices.foreach_set("co", c.ravel()); me.update()
    return out

def beanie(b):
    "knitted cap with a folded brim, laid around the skull"
    f, _ = b.part("body"); t = BVHTree.FromPolygons([tuple(c) for c in b.co], f); c0 = J["head"]+np.array([0, .012, 0]); NU, prof = 96, []
    tilt = .55                                               # lower at the nape than over the brow
    rows = [(.040, .002, 1), (.039, .009, 1), (.044, .0125, 1), (.062, .0140, 1), (.082, .0135, 1), (.089, .011, 1), (.090, .0070, 1), (.097, .0080, 1), (.108, .0095, 1), (.118, .0105, 1)]
    crown = [(.134, .945), (.150, .84), (.164, .67), (.173, .46), (.178, .22), (.179, .0)]
    def ray(a, z):
        d = Vector((math.sin(a), -math.cos(a), 0)); o = Vector(c0)+Vector((0, 0, z)); h = t.ray_cast(o+d*.4, -d, .5); return (h[0]-o).length if h[0] else 0
    R = {}
    V = []; ref = None
    for z, off, k in rows:
        row = []
        for i in range(NU):
            a = i/NU*2*math.pi; zz = min(z+tilt*.09*math.cos(a)*.38, .085); r = max(ray(a, zz), .05); row.append(r)
        row = np.array(row); 
        for _ in range(8): row = (np.roll(row, 1)+np.roll(row, -1)+row*2)/4
        if ref is None: ref = row.copy()
        row = np.maximum(row, ref*(.985 if z < .1 else .95)); last = row; V.append([(c0[0]+math.sin(a)*(r+off), c0[1]-math.cos(a)*(r+off), c0[2]+z+tilt*.09*math.cos(a)*.38) for a, r in zip(np.arange(NU)/NU*2*math.pi, row)])
    for z, k in crown: V.append([(c0[0]+math.sin(a)*(r+.013)*k, c0[1]+.020*(1-k)-math.cos(a)*(r+.013)*k, c0[2]+z+tilt*.09*math.cos(a)*.38*k) for a, r in zip(np.arange(NU)/NU*2*math.pi, last)])
    n = len(V); v = np.array(V).reshape(-1, 3); h = np.concatenate([[0], np.cumsum([np.linalg.norm(np.array(V[i+1][24])-np.array(V[i][24])) for i in range(n-1)])]); fs, uv = [], []
    for j in range(n-1):
        for i in range(NU): fs.append((j*NU+i, j*NU+(i+1) % NU, (j+1)*NU+(i+1) % NU, (j+1)*NU+i)); uv += [(i/NU, h[j]/h[-1]), ((i+1)/NU, h[j]/h[-1]), ((i+1)/NU, h[j+1]/h[-1]), (i/NU, h[j+1]/h[-1])]
    o = mesh("beanie", v, fs, uv); return o, h[-1]
