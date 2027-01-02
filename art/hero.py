# Run by art/hero.sh. Builds the main character in Blender and writes what art/hero_paint.py turns into assets/models/hero.man and assets/surfaces/17-20.
#   Blender 5.3 with the add-on MPFB 2.0.18 (extensions.blender.org). DATA: folder with the pack "makehuman system assets" (CC0), only eyes, eyebrows, skins
#   flatpak run org.blender.Blender --background --python "$PWD/art/hero.py" -- DATA OUT.npz [picture folder]
# hero_body.py: the body in the game's measures. hero_clothes.py: jeans, tee, sleeves (cloth simulation), shoes, beanie.
import bpy, sys, os, math, time
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
DATA, OUT = sys.argv[sys.argv.index("--")+1:][:2]; PICS = (sys.argv[sys.argv.index("--")+3:] or [None])[0]
bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.preferences.addon_enable(module="bl_ext.user_default.mpfb")
from hero_body import *; import hero_clothes as H
T0 = time.time(); say = lambda *a: print("%.1f s" % (time.time()-T0), *a)
sm = H.sm; b = Body(); b.o.hide_viewport = True
BONES = ["PELVIS", "SPINE", "CHEST", "NECK", "HEAD"]+[n+s for s in "LR" for n in ("CLAV", "UA", "UB", "FA", "FB", "HAND", "TA", "TB", "SA", "SB", "FOOT", "TOE")]; BI = {n: i for i, n in enumerate(BONES)}
OBJ = {}                                                       # name -> dict(high, low meshes as arrays)

# ---- weights: MakeHuman's bones to the ones characters/hero.cpp works out from the 23 joints
def tobones(co, W):
    o = np.zeros((len(co), len(BONES)), np.float32); at = {n: i for i, n in enumerate(b.names)}; g = lambda *n: sum(W[:, at[k]] for k in n if k in at)
    t = (co[:, 2]-J["pelvis"][2])/.36; tr = g("pelvis", "spine_01", "spine_02", "spine_03", "Root"); a = np.clip(1-t*2, 0, 1); c = np.clip(t*2-1, 0, 1); o[:, 0] = tr*a; o[:, 2] = tr*c; o[:, 1] = tr*(1-a-c)
    o[:, 3] = g("neck_01"); o[:, 4] = g("head")
    for q, s in (("l", "L"), ("r", "R")):
        ax = lambda p0, p1: np.clip((co-J[p0+q])@(J[p1+q]-J[p0+q])/((J[p1+q]-J[p0+q])@(J[p1+q]-J[p0+q])), 0, 1)
        o[:, BI["CLAV"+s]] = g("clavicle_"+q)
        for n, (x, y), p0, p1 in (("upperarm_", ("UA", "UB"), "sh_", "el_"), ("lowerarm_", ("FA", "FB"), "el_", "ha_"), ("thigh_", ("TA", "TB"), "hip_", "kn_"), ("calf_", ("SA", "SB"), "kn_", "an_")):
            w = g(n+q); k = ax(p0, p1); o[:, BI[y+s]] = w*k; o[:, BI[x+s]] = w*(1-k)
        o[:, BI["HAND"+s]] = g("hand_"+q)+sum(W[:, i] for n, i in at.items() if n.endswith("_"+q) and n.split("_")[0] in ("index", "middle", "ring", "pinky", "thumb"))
        o[:, BI["FOOT"+s]] = g("foot_"+q); o[:, BI["TOE"+s]] = g("ball_"+q)
    return o/np.maximum(o.sum(1, keepdims=True), 1e-6)
tf, _ = b.part("helper-tights"); TREE = BVHTree.FromPolygons([tuple(c) for c in b.co], tf)
def near(co):                                                  # weights of the body surface closest to each point
    W = np.zeros((len(co), len(b.names)), np.float32)
    for i, c in enumerate(co):
        p, _, k, _ = TREE.find_nearest(Vector(c)); v = list(tf[k]); d = 1/(np.linalg.norm(b.co[v]-np.array(p), axis=1)+1e-4)**2; W[i] = (b.W[v]*d[:, None]).sum(0)/d.sum()
    return W
def smooth_w(W, tris, n):
    e = np.unique(np.sort(np.concatenate([tris[:, [0, 1]], tris[:, [1, 2]], tris[:, [2, 0]]]), 1), axis=0); d = np.bincount(e.ravel(), minlength=len(W)).astype(float)
    for _ in range(n): s = np.zeros_like(W); np.add.at(s, e[:, 0], W[e[:, 1]]); np.add.at(s, e[:, 1], W[e[:, 0]]); W = W*.4+.6*s/np.maximum(d, 1)[:, None]
    return W

# ---- meshes to arrays
def arrays(o, uvs):
    "triangles with positions, normals and uv for every corner"
    m = o.data; m.calc_loop_triangles(); n = len(m.loop_triangles); lt = np.zeros(n*3, int); m.loop_triangles.foreach_get("loops", lt); vt = np.zeros(n*3, int); m.loop_triangles.foreach_get("vertices", vt); no = np.zeros(len(m.vertices)*3); m.vertices.foreach_get("normal", no)
    out = dict(co=coords(o), no=no.reshape(-1, 3), tri=vt.reshape(-1, 3))
    for k in uvs: a = np.zeros(len(m.loops)*2); m.uv_layers[k].data.foreach_get("uv", a); out[k] = a.reshape(-1, 2)[lt].reshape(-1, 3, 2)
    if "panel" in m.attributes: a = np.zeros(len(m.polygons), np.int32); m.attributes["panel"].data.foreach_get("value", a); q = np.zeros(n, int); m.loop_triangles.foreach_get("polygon_index", q); out["panel"] = a[q]
    return out
def setuv(o, name, uv):
    l = o.data.uv_layers.get(name) or o.data.uv_layers.new(name=name); l.data.foreach_set("uv", np.asarray(uv, np.float32).ravel())
def light(o, ratio):
    q = o.copy(); q.data = o.data.copy(); q.modifiers.clear(); bpy.context.scene.collection.objects.link(q)
    if ratio < 1:
        m = q.modifiers.new("d", "DECIMATE"); m.ratio = ratio; m.use_collapse_triangulate = True;
        if "rib" in q.vertex_groups: m.vertex_group = "rib"; m.invert_vertex_group = True; m.vertex_group_factor = 4        # the collar keeps its round line
        bpy.context.view_layer.objects.active = q; bpy.ops.object.select_all(action="DESELECT"); q.select_set(True); bpy.ops.object.modifier_apply(modifier="d")
    q.hide_render = q.hide_viewport = True; return q
def add(name, o, layer, ratios, weight, high=1, uvs=("UV", "M")):
    if "R1" in o.data.uv_layers: uvs = uvs+("R1", "R2")
    if high:
        h = light(o, 1); h.hide_viewport = False; H.dress(h, high); hi = arrays(h, uvs); bpy.data.objects.remove(h)
    else: hi = arrays(o, uvs)
    OBJ[name] = dict(layer=layer, high=hi, low=[])
    for r in ratios: a = arrays(light(o, r), uvs); a["W"] = weight(a); OBJ[name]["low"].append(a)
    say(name, "high", len(hi["tri"]), "low", [len(a["tri"]) for a in OBJ[name]["low"]])

# ---- clothes
f, _ = b.part("body"); t3 = [q for q in tf if all(b.co[v][2] > .12 for v in q)]; _, p3, f3 = compact(b.co, t3); hull = mesh("hull", p3, f3)
floor = mesh("floor", np.array([[-1, -1, .004], [1, -1, .004], [1, 1, .004], [-1, 1, .004]]), [(0, 1, 2, 3)])
def mirror(o):
    m = o.data.copy(); m.vertices.foreach_set("co", (coords(o)*[-1, 1, 1]).ravel()); m.flip_normals(); q = bpy.data.objects.new(o.name.split(".")[0]+"_r", m); bpy.context.scene.collection.objects.link(q); return q
shoes = H.shoe(); shoes += [mirror(o) for o in shoes]
je, uj, pj = H.jeans(b, [hull, floor]+[o for o in shoes if o.name[:3] in ("upp", "sol", "ton", "lac", "col")]); say("jeans"); sl, us, ps = H.sleeves(b, [hull]); say("sleeves"); te, ut, pt = H.tee(b, [hull, je, sl]); say("tee")
def cloth(name, o, uv, pl, layer, box, ratios, n, soften=0):
    if soften: c = H.relax(coords(o), [tuple(p.vertices) for p in o.data.polygons], soften, .4); o.data.vertices.foreach_set("co", c.ravel()); o.data.update()
    a, s = H.shelve(uv, pl, box); setuv(o, "UV", a); setuv(o, "M", uv); say(name, "%.0f pixels per metre" % (s*1024))
    def w(a):
        W = near(a["co"]); at = {n: i for i, n in enumerate(b.names)}
        if name == "jeans":
            for q in "lr": W[:, at["calf_"+q]] += W[:, at["foot_"+q]]+W[:, at["ball_"+q]]; W[:, [at["foot_"+q], at["ball_"+q]]] = 0
            low = a["co"][:, 2] < .80; left = a["co"][:, 0] > 0
            for q, k in (("l", low & left), ("r", low & ~left)): o_ = "r" if q == "l" else "l"; W[np.ix_(k, [at["thigh_"+q], at["calf_"+q]])] += W[np.ix_(k, [at["thigh_"+o_], at["calf_"+o_]])]; W[np.ix_(k, [at["thigh_"+o_], at["calf_"+o_]])] = 0
        W = smooth_w(W, a["tri"], n); return tobones(a["co"], W)
    add(name, o, layer, ratios, w, 0 if name == "tee" else 1)
cloth("jeans", je, uj, pj, 1, (0, 0, 1, 1), (.55, .12), 6, 1); cloth("tee", te, ut, pt, 2, (0, .40, 1, 1), (.17, .028), 8, 1); cloth("sleeves", sl, us, ps, 2, (0, 0, 1, .39), (.55, .10), 4, 1)

# ---- skin: head, neck and hands of the body; the rest is under the clothes
me = b.o.data; su = np.zeros(len(me.loops)*2); me.uv_layers[0].data.foreach_get("uv", su); su = su.reshape(-1, 2)
hw = b.W[:, [i for i, n in enumerate(b.names) if n.split("_")[0] in ("hand", "index", "middle", "ring", "pinky", "thumb")]].sum(1); nw = b.W[:, b.names.index("neck_01")]+b.W[:, b.names.index("head")]; rel = b.co-J["head"]
wr = np.minimum(np.linalg.norm(b.co-J["ha_l"], axis=1), np.linalg.norm(b.co-J["ha_r"], axis=1)); body = set(b.group["body"])
def islands(P):
    "number of the island of the picture that every face lies on"
    up = {}
    def root(k):
        while up.setdefault(k, k) != k: up[k] = up[up[k]]; k = up[k]
        return k
    for p in P:
        c = [(v,)+tuple(np.round(su[l], 4)) for v, l in zip(p.vertices, p.loop_indices)]
        for k in c[1:]: up[root(k)] = root(c[0])
    r = [root((p.vertices[0],)+tuple(np.round(su[p.loop_start], 4))) for p in P]; n = {k: i for i, k in enumerate(dict.fromkeys(r))}; return np.array([n[k] for k in r])
def skin(name, keep, layer, ratios, box, big):
    P = [p for p in me.polygons if all(v in body and keep[v] for v in p.vertices)]; I = islands(P); size = np.bincount(I); show = big(P, I); P = [p for p, i in zip(P, I) if i in show]; I = np.array([i for i in I if i in show]); ix, p, fs = compact(b.co, [tuple(q.vertices) for q in P]); uv = np.concatenate([su[list(q.loop_indices)] for q in P])
    il = np.repeat(I, [len(q.vertices) for q in P]); at = uv.copy()
    for i, k in show.items(): at[il == i] *= k
    at, k = H.shelve(at, il, box, .01); o = mesh(name, p, fs); setuv(o, "UV", at); setuv(o, "M", uv); say(name, "islands", {int(i): int((I == i).sum()) for i in show}, "enlarged", round(k, 2))
    KD = __import__("mathutils").kdtree.KDTree(len(p)); [KD.insert(Vector(c), i) for i, c in enumerate(p)]; KD.balance()
    def w(a):
        i = np.array([KD.find(Vector(c))[1] for c in a["co"]]); W = tobones(a["co"], b.W[ix[i]])
        if name == "hands": a["curl"] = FIST[ix[i]]-b.co[ix[i]]; a["relax"] = REST[ix[i]]-b.co[ix[i]]
        return W
    add(name, o, layer, ratios, w, high=1); return o
REST = b.curl("l", (.22, .35, .2), (.05, .1, .1)); REST = np.where((b.co[:, 0] > 0)[:, None], REST, b.curl("r", (.22, .35, .2), (.05, .1, .1)))
FIST = b.curl("l", (1.05, 1.35, .8), (.45, .5, .6)); FIST = np.where((b.co[:, 0] > 0)[:, None], FIST, b.curl("r", (1.05, 1.35, .8), (.45, .5, .6)))
def face(P, I):                                                # the face, and the neck half as fine; not the inside of the mouth
    c = np.array([b.co[list(p.vertices)].mean(0) for p in P])-J["head"]; top = np.bincount(I).argmax(); return {i: 1 if i == top else .55 for i in np.unique(I) if i == top or c[I == i][:, 2].min() < -.12}
skull = skin("head", (((nw > .35) | ((np.abs(b.co[:, 0]) < .12) & (b.co[:, 2] > 1.38) & (hw < .1))) & (rel[:, 2]+.2*rel[:, 1] < .084)), 0, (.80, .16), (0, 0, 1, 1), face)
hands = skin("hands", (hw > .5) | (wr < .055), 3, (.62, .10), (0, .27, .62, .545), lambda P, I: {i: 1 for i, n in enumerate(np.bincount(I)) if n > 20})

# ---- eyes and brows of the pack, fitted by MPFB to the body as it was, then moved along with the head
from bl_ext.user_default.mpfb.services.humanservice import HumanService
off = b.M["head"][2]
def asset(path, kind):
    before = set(bpy.data.objects); HumanService.add_mhclo_asset(path, b.o, asset_type=kind, subdiv_levels=0, material_type="MAKESKIN", set_up_rigging=False, interpolate_weights=False, import_subrig=False, import_weights=False)
    o = next(x for x in bpy.data.objects if x not in before and x.type == "MESH"); c = coords(o)+np.array(o.matrix_world.translation)-(0 if o.parent is None else 0); a = arrays(o, [o.data.uv_layers[0].name]); a["co"] = c+off; a["M"] = a.pop(o.data.uv_layers[0].name); o.hide_render = o.hide_viewport = True; return a
e = asset(DATA+"/eyes/low-poly/low-poly.mhclo", "Eyes"); br = asset(DATA+"/eyebrows/eyebrow001/eyebrow001.mhclo", "Eyebrows"); say("eyes", len(e["tri"]), e["co"].mean(0).round(3), J["head"].round(3))
e["UV"] = e["M"]*.24+[.63, .28]; W = np.zeros((len(e["co"]), len(BONES)), np.float32); W[:, BI["HEAD"]] = 1; e["W"] = W; OBJ["eyes"] = dict(layer=3, high=e, low=[e, e])
OBJ["brows"] = dict(layer=-1, high=br, low=[])

# ---- shoes and beanie
BOX = dict(sole=(0, 0, .5, .12), upper=(0, .125, .5, .262), tongue=(.51, 0, .70, .12), collar=(.51, .125, .70, .19), laces=(.51, .195, .70, .262))
def shoew(s):
    def w(a):
        W = np.zeros((len(a["co"]), len(BONES)), np.float32); x = -(a["co"][:, 1]-J["an_l"][1]); t = sm(.095, .145, x); W[:, BI["TOE"+s]] = t; W[:, BI["FOOT"+s]] = 1-t; return W
    return w
for o in shoes:
    n = o.name.split("_")[0].split(".")[0]; u = np.zeros(len(o.data.loops)*2); o.data.uv_layers[0].data.foreach_get("uv", u); u = u.reshape(-1, 2); x0, y0, x1, y1 = BOX[n]; setuv(o, "M", u); setuv(o, "UV", u*[x1-x0, y1-y0]+[x0, y0]); r = dict(sole=(.45, .12), upper=(.45, .10), tongue=(.6, .15), collar=(.5, .2), laces=(1, .0)); s = "R" if o.name.endswith("_r") else "L"
    add(n+s, o, 3, r[n][:1] if n == "laces" else r[n], shoew(s), high=0)
be, tall = H.beanie(b); u = np.zeros(len(be.data.loops)*2); be.data.uv_layers[0].data.foreach_get("uv", u); u = u.reshape(-1, 2); setuv(be, "M", u); setuv(be, "UV", u*[.996, .44]+[.002, .555])
def bw(a): W = np.zeros((len(a["co"]), len(BONES)), np.float32); W[:, BI["HEAD"]] = 1; return W
add("beanie", be, 3, (.9, .20), bw, high=1)

# ---- how much sky every corner of the fine meshes sees
bvh = []
for o in [je, te, sl, skull, hands, be]+shoes: bvh.append(BVHTree.FromPolygons([tuple(c) for c in coords(o)], [tuple(p.vertices) for p in o.data.polygons]))
R = 40; g = np.pi*(3-5**.5); D = np.array([[math.cos(i*g)*math.sqrt(1-((i+.5)/R)), math.sin(i*g)*math.sqrt(1-((i+.5)/R)), math.sqrt((i+.5)/R)] for i in range(R)])
def sky(co, no):
    out = np.ones(len(co), np.float32)
    for i, (c, n) in enumerate(zip(co, no)):
        n = Vector(n).normalized(); q = Vector((0, 0, 1)).rotation_difference(n).to_matrix(); s = Vector(c)+n*.004; hit = 0
        for d in D:
            v = q@Vector(d)
            for t in bvh:
                h = t.ray_cast(s, v, .30)
                if h[0]: hit += 1-h[3]/.30; break
        out[i] = 1-hit/R
    return out
for n, o in OBJ.items():
    h = o["high"]
    if n in ("eyes", "brows") or n.endswith("R"): h["ao"] = np.ones(len(h["co"]), np.float32); continue
    step = max(1, len(h["co"])//5000); pick = np.arange(0, len(h["co"]), step); a = sky(h["co"][pick], h["no"][pick])
    if step > 1:
        KD = __import__("mathutils").kdtree.KDTree(len(pick)); [KD.insert(Vector(h["co"][i]), k) for k, i in enumerate(pick)]; KD.balance(); q = np.zeros(len(h["co"]), np.float32)
        for i, c in enumerate(h["co"]): r = KD.find_n(Vector(c), 3); w = [1/(x[2]+1e-4) for x in r]; q[i] = sum(a[x[1]]*k for x, k in zip(r, w))/sum(w)
        a = q
    h["ao"] = a
say("sky")
d = dict(joints=np.array([J[k] for k in ("pelvis", "chest", "neck", "head", "sh_l", "el_l", "ha_l", "sh_r", "el_r", "ha_r", "hip_l", "kn_l", "an_l", "hip_r", "kn_r", "an_r", "toe_l", "toe_r", "palm_l", "palm_r")]), bones=np.array(BONES), names=np.array(list(OBJ)), layer=np.array([o["layer"] for o in OBJ.values()]))
for n, o in OBJ.items():
    for k, v in o["high"].items(): d["%s/high/%s" % (n, k)] = v
    for i, a in enumerate(o["low"]):
        for k, v in a.items(): d["%s/%d/%s" % (n, i, k)] = v
np.savez(OUT, **d); say("written")
if PICS: bpy.ops.wm.save_as_mainfile(filepath=PICS+"/hero.blend")
