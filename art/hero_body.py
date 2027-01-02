# The body of the main character: a MakeHuman body (CC0) brought into the measures of the game's skeleton (THIGH, SHIN ... in characters/person.h).
# Needs the add-on MPFB in Blender, see art/hero.py. Everything here is in Blender's directions: front -y, up z, his left +x, metres, soles at 0.
import bpy, math
import numpy as np
from mathutils import Vector

BUILD = dict(gender=1., age=.44, muscle=.26, weight=.34, height=.5, proportions=.36)   # MakeHuman's sliders, .5 is the average man; proportions: 1 is the ideal of a statue
J = {}  # joints of the model, as characters/person.cpp would place them for somebody standing straight with his arms held away from the body
def joints():
    V = lambda *a: np.array(a, float)
    J.update(pelvis=V(0, 0, .955), chest=V(0, 0, 1.315), neck=V(0, 0, 1.46)); J["head"] = J["neck"]+.14*V(0, -.122, .9925)
    arm = V(math.cos(math.radians(56)), 0, -math.sin(math.radians(56)))
    for s, q in ((1, "l"), (-1, "r")):
        m = V(s, 1, 1); J["hip_"+q] = V(.095, 0, .925)*m; J["an_"+q] = V(.128, .004, .082)*m
        d = J["an_"+q]-J["hip_"+q]; L = np.linalg.norm(d); u = d/L; a = (.43**2-.42**2+L*L)/(2*L); h = math.sqrt(max(0, .43**2-a*a)); p = V(0, -1, 0); p = p-u*(p@u); p /= np.linalg.norm(p)
        J["kn_"+q] = J["hip_"+q]+u*a+p*h; J["toe_"+q] = J["an_"+q]+V(.012, -.1495, 0)*m
        J["sh_"+q] = V(.151, -.026, 1.384)*m;                 # 34 mm further in, 26 mm further ahead and 16 mm lower than the game has it (SHOULDER_IN, _AHEAD, _DOWN in hero_body.cpp): narrow, sloping shoulders
        J["el_"+q] = J["sh_"+q]+.28*arm*m; f = arm+V(0, -.20, 0); f /= np.linalg.norm(f); J["ha_"+q] = J["el_"+q]+.27*f*m
joints()

def shape(o):
    "coordinates of the mesh with its shape keys mixed in"
    k = o.data.shape_keys; n = len(o.data.vertices); a = np.zeros(n*3)
    if not k: o.data.vertices.foreach_get("co", a); return a.reshape(-1, 3)
    k.reference_key.data.foreach_get("co", a); base = a.copy(); out = a.copy()
    for b in k.key_blocks:
        if b != k.reference_key and b.value: b.data.foreach_get("co", a); out += (a-base)*b.value
    return out.reshape(-1, 3)

def turn(a, b): return np.array(Vector(a).rotation_difference(Vector(b)).to_matrix())

class Body:
    def __init__(self, **build):                              # build: other values for BUILD
        from bl_ext.user_default.mpfb.services.humanservice import HumanService
        from bl_ext.user_default.mpfb.services.targetservice import TargetService
        d = TargetService.get_default_macro_info_dict(); d.update({**BUILD, **build}); d["race"] = dict(caucasian=.62, african=.2, asian=.18)
        self.o = o = HumanService.create_human(macro_detail_dict=d, feet_on_ground=True); self.rig = rig = HumanService.add_builtin_rig(o, "game_engine"); bpy.context.view_layer.update()
        self.src = shape(o)+np.array(o.matrix_world.translation)
        self.bones = {b.name: (np.array(rig.matrix_world@b.head_local), np.array(rig.matrix_world@b.tail_local)) for b in rig.data.bones}
        self.names = [b for b in self.bones if b in o.vertex_groups]; g = {o.vertex_groups[n].index: i for i, n in enumerate(self.names)}
        self.W = np.zeros((len(self.src), len(self.names)), np.float32); self.group = {}
        inv = {v.index: v.name for v in o.vertex_groups}
        for v in o.data.vertices:
            for q in v.groups:
                if q.group in g: self.W[v.index, g[q.group]] = q.weight
                elif q.weight > .5: self.group.setdefault(inv[q.group], []).append(v.index)
        self.W /= np.maximum(self.W.sum(1, keepdims=True), 1e-6)
        self.maps(); self.co = self.flat(self.move(self.src, self.W))
    def maps(self):
        "bone -> (matrix, offset): from MakeHuman's stance into the one of the game"
        B = self.bones; M = self.M = {}
        def seg(n, hs, ts, ht, tt, stretch=True, R0=None):
            ds, dt = ts-hs, tt-ht; R = turn(ds, dt) if R0 is None else R0; k = np.linalg.norm(dt)/np.linalg.norm(ds) if stretch else 1; u = ds/np.linalg.norm(ds)
            M[n] = (R@(np.eye(3)+(k-1)*np.outer(u, u)), hs, ht)
        eye = np.mean([self.src[self.group["joint-l-eye"]].mean(0), self.src[self.group["joint-r-eye"]].mean(0)], 0)
        want = J["head"]+np.array([0, -.0635, .015]); off = want-eye                       # the game's head has its eyes 63 mm ahead of the joint and 15 mm above
        M["head"] = (np.eye(3), np.zeros(3), off)
        hb = B["neck_01"]; seg("neck_01", hb[0], hb[1], hb[0]+np.array([0, .012, J["neck"][2]-hb[0][2]-.005]), hb[1]+off)
        hips = (B["thigh_l"][0]+B["thigh_r"][0])/2; hj = (J["hip_l"]+J["hip_r"])/2; top = B["spine_03"][1]; ch = np.array([0, top[1]*.6, J["chest"][2]+.02])
        r = (J["hip_l"][0]/B["thigh_l"][0][0]); S = np.diag([(1+r)/2, 1, 1])
        M["pelvis"] = (S, hips, hj+np.array([0, .004, 0])); k = (ch[2]-hj[2])/(top[2]-hips[2])
        for n in ("spine_01", "spine_02", "spine_03"): M[n] = (np.diag([1, 1, k]), hips, hj+np.array([0, .004, 0]))
        for q in "lr":
            M["clavicle_"+q] = None; u, l, h = B["upperarm_"+q], B["lowerarm_"+q], B["hand_"+q]; seg("upperarm_"+q, u[0], l[0], J["sh_"+q], J["el_"+q]); seg("lowerarm_"+q, l[0], h[0], J["el_"+q], J["ha_"+q])
            kn = B["middle_01_"+q][0]; fd = J["ha_"+q]-J["el_"+q]; fd /= np.linalg.norm(fd)
            pal = np.cross(B["index_01_"+q][0]-h[0], B["pinky_01_"+q][0]-h[0])*(1 if q == "l" else -1); pal /= np.linalg.norm(pal)  # out of the palm or the back: checked below
            R = turn(kn-h[0], fd); p2 = R@pal; want = np.array([-1 if q == "l" else 1, 0, -.35]); want = want-fd*(want@fd); want /= np.linalg.norm(want)
            if p2@want < 0: pal, p2 = -pal, -p2
            a = math.atan2(np.cross(p2, want)@fd, p2@want); tw = np.array(__import__("mathutils").Matrix.Rotation(a, 3, Vector(fd))); self.twist = getattr(self, "twist", {}); self.twist[q] = (a, fd)
            M["hand_"+q] = (tw@R, h[0], J["ha_"+q]); J["palm_"+q] = want
            for n in B:
                if n.endswith("_"+q) and n.split("_")[0] in ("index", "middle", "ring", "pinky", "thumb"): M[n] = M["hand_"+q]
            t, c, f, b = B["thigh_"+q], B["calf_"+q], B["foot_"+q], B["ball_"+q]; seg("thigh_"+q, t[0], c[0], J["hip_"+q], J["kn_"+q]); seg("calf_"+q, c[0], f[0], J["kn_"+q], J["an_"+q])
            fw = J["toe_"+q]-J["an_"+q]; ds = b[1]-f[0]; yaw = turn(ds*[1, 1, 0], fw*[1, 1, 0]); M["foot_"+q] = M["ball_"+q] = (yaw, f[0], J["an_"+q])
            cs = B["clavicle_"+q]; seg("clavicle_"+q, cs[0], cs[1], M["spine_03"][0]@(cs[0]-M["spine_03"][1])+M["spine_03"][2], J["sh_"+q])
        M["Root"] = M["pelvis"]
    def move(self, p, W):
        out = np.zeros_like(p)
        for i, n in enumerate(self.names):
            w = W[:, i:i+1]
            if w.any(): R, a, b = self.M[n]; out += w*((p-a)@R.T+b)
        # the forearm turns with the palm, more and more towards the wrist
        for q in "lr":
            a, fd = self.twist[q]; i = self.names.index("lowerarm_"+q); t = np.clip(((out-J["el_"+q])@fd)/.27, 0, 1)*W[:, i]*a; r = out-J["el_"+q]; par = (r@fd)[:, None]*fd; per = r-par
            out = J["el_"+q]+par+per*np.cos(t)[:, None]+np.cross(fd, per)*np.sin(t)[:, None]
        return out
    def flat(self, p):
        "takes depth and width out of the chest: front and back so many metres from the spine at every height, never more than he has"
        w = self.W[:, [i for i, n in enumerate(self.names) if n.split("_")[0] in ("spine", "pelvis", "clavicle")]].sum(1); arm = self.W[:, [i for i, n in enumerate(self.names) if n.startswith("upperarm")]].sum(1); w = np.clip(w+arm*.6, 0, 1); z = p[:, 2]; out = p.copy()
        mid = lambda s: (lambda k: [(p[k & (np.abs(z-h) < .012), 1]*s).max() if (k & (np.abs(z-h) < .012)).any() else .1 for h in HEIGHT])((np.abs(p[:, 0]) < .10) & (w > .9))
        HEIGHT = np.linspace(.92, 1.42, 26); fr, ba = np.array(mid(-1)), np.array(mid(1)); print("depth of the chest before", (fr[18]+ba[18]).round(3), "front", fr[18].round(3))
        wf = np.interp(HEIGHT, [.92, 1.05, 1.16, 1.28, 1.36, 1.42], [.105, .096, .100, .117, .102, .080]); wb = np.interp(HEIGHT, [.92, 1.05, 1.16, 1.28, 1.36, 1.42], [.115, .082, .084, .092, .092, .085])
        kf, kb = np.minimum(1, wf/fr), np.minimum(1, wb/ba); on = np.clip((z-.90)/.08, 0, 1)*np.clip((1.46-z)/.06, 0, 1)*w
        k = np.where(p[:, 1] < 0, np.interp(z, HEIGHT, kf), np.interp(z, HEIGHT, kb)); out[:, 1] += p[:, 1]*(k-1)*on
        side = np.interp(z, [.98, 1.10, 1.30, 1.40], [1, .95, .88, .95]); out[:, 0] += p[:, 0]*(side-1)*on*(1-arm); return out
    def curl(self, q, ang, thumb):
        "coordinates with the fingers of one hand bent: ang = radians for the three joints"
        out = self.co.copy(); R0, a0, b0 = self.M["hand_"+q]; at = lambda p: R0@(p-a0)+b0; fd = J["ha_"+q]-J["el_"+q]; fd = fd/np.linalg.norm(fd); pal = J["palm_"+q]
        for f in ("index", "middle", "ring", "pinky", "thumb"):
            js = [at(self.bones["%s_%02d_%s" % (f, k, q)][0]) for k in (1, 2, 3)]; js.append(at(self.bones["%s_03_%s" % (f, q)][1])); d = js[2]-js[0]; d /= np.linalg.norm(d)
            ax = np.cross(d, pal); ax /= np.linalg.norm(ax); an = ang
            if f == "thumb": an = thumb; ax = ax*.55+np.cross(d, fd*.2+pal*.1)*.0+fd*(.8 if q == "l" else -.8)*0; side = np.cross(fd, pal); ax = np.cross(d, pal*.7+side*(1 if (js[0]-J["ha_"+q])@side < 0 else -1)*.7); ax /= np.linalg.norm(ax)
            cum = np.eye(3); base = np.zeros(3); mats = []; pj = js[0]
            for k in range(3):
                from mathutils import Matrix
                r = np.array(Matrix.Rotation(an[k], 3, Vector(cum@ax))); 
                if k: pj = mats[-1][0]@(js[k]-mats[-1][1])+mats[-1][2]
                cum = r@cum; mats.append((cum, js[k], pj))
            for k in range(3):
                n = "%s_%02d_%s" % (f, k+1, q); w = self.W[:, self.names.index(n)][:, None]; R, a, b = mats[k]; out += w*((self.co-a)@R.T+b-self.co)
        return out
    def part(self, group):
        "faces of a named group of the MakeHuman mesh, as (vertex numbers, faces)"
        vi = set(self.group[group]); return [tuple(p.vertices) for p in self.o.data.polygons if all(v in vi for v in p.vertices)], [p.index for p in self.o.data.polygons if all(v in vi for v in p.vertices)]

def mesh(name, co, faces, uv=None):
    m = bpy.data.meshes.new(name); m.from_pydata([tuple(c) for c in co], [], faces); o = bpy.data.objects.new(name, m); bpy.context.scene.collection.objects.link(o)
    if uv is not None: m.uv_layers.new(name="UV").data.foreach_set("uv", np.asarray(uv, np.float32).ravel())
    m.polygons.foreach_set("use_smooth", [True]*len(m.polygons)); m.update(); return o
def coords(o, ev=False):
    m = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).data if ev else o.data; a = np.zeros(len(m.vertices)*3); m.vertices.foreach_get("co", a); return a.reshape(-1, 3)
def compact(co, faces):
    used = sorted({v for f in faces for v in f}); ix = {v: i for i, v in enumerate(used)}; return np.array(used), co[used], [tuple(ix[v] for v in f) for f in faces]
