# Writes the taxi for the game: assets/models/taxi.car, read by src/vehicles/car_file.cpp and built into the program.
#   flatpak run org.blender.Blender --background --factory-startup --python "$PWD/art/export.py"
# File: "CAR1", number of meshes; per mesh: level, slot, index (bytes), 0, vertices, triangles (32 bit); per vertex: position in
# 1/10000 m (3 x 16 bit), normal (3 x 8 bit), colour (3), material, roughness, glow, parameter (4). Game axes: x nose, y up, z right.
import bpy, os, struct, math, sys
from mathutils import Vector
HERE = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else "/home/nour/gridlock-02/art"
BODY, PART, PANE, DPANE, LIT, WHEEL, PIVOT = range(7)
FRONT_BUMPER, REAR_BUMPER, HOOD, TRUNK, DOOR = 0, 1, 2, 3, 4  # enum VehPart
GLASS_F, GLASS_R, GLASS_L, LAMP = 8, 9, 10, 16
HEAD_L, IND_L, TAIL, BRAKE, REV, ROOF = "HEAD_L", "IND_L", "TAIL", "BRAKE", "REV", "ROOF"
LT = {}  # filled from the header, so that both sides always agree
for line in ("LT_HEAD_L"+open(HERE+"/../src/vehicles/car_skin.h").read().split("LT_HEAD_L", 1)[1].split("}")[0]).replace("\n", " ").split(","):
    w = line.split("//")[0].strip()
    if w.startswith("LT_"): LT[w[3:]] = len(LT)

# The game keeps its own axles, length and wheels: straight pieces between the wheel arches are shortened, the arches stay round.
WARP = [(-3.2, -2.90), (-2.92, -2.66), (-1.89, -1.84), (-1.05, -1.00), (1.18, 1.14), (2.02, 1.98), (2.72, 2.66), (3.2, 3.10)]
def warp(x):
    for (a, A), (b, B) in zip(WARP, WARP[1:]):
        if x <= b: return A+(x-a)*(B-A)/(b-a), (B-A)/(b-a)
    return x, 1.
# name: material number (enum Mat), roughness, parameter, colour or None for Blender's own
PLAIN, METAL, CLOTH, GLOW, PAINT, PANE_M, RUBBER = 0, 7, 11, 16, 17, 22, 23
MAT = {"Paint": (PAINT, .28, 0, (.985, .925, .62)), "Black Plastic": (PLAIN, .45, 0, None), "Dark Trim": (PLAIN, .8, 0, None), "Tyre": (PLAIN, .85, 0, (.10, .10, .10)),
       "Black Steel": (METAL, .40, .35, (.16, .16, .17)), "Chrome": (METAL, .14, .95, (.86, .87, .88)), "Reflector": (METAL, .18, .80, (.66, .68, .70)),
       "Glass": (PANE_M, .06, .16, (.22, .27, .26)), "Clear Lens": (PANE_M, .05, .03, (.78, .82, .84)), "Red Lens": (PLAIN, .08, 0, (.56, .04, .06)), "Amber Lens": (PLAIN, .12, 0, (.90, .45, .08)),
       "Meter Red": (GLOW, .5, 0, (.95, .10, .06)), "Headliner": (CLOTH, .9, 0, None), "Black Vinyl": (PLAIN, .5, 0, (.15, .15, .16)), "Dashboard": (PLAIN, .6, 0, (.20, .20, .21))}
def look(m, lod):
    n = m.name.split("T02 ")[1].split(".")[0]
    if lod and n == "Glass": return METAL, .07, .30, (.063, .086, .10)
    if n in MAT and MAT[n][3]: return MAT[n]
    c = tuple(max(0., q)**(1/2.2) for q in tuple(m.diffuse_color)[:3]); k = MAT.get(n, (PLAIN, m.roughness, 0, None)); return k[0], k[1], k[2], c
b8 = lambda f: max(0, min(255, round(f*255)))

out = {}
def put(key, o, mats, sel=None, wheel=False, lift=0., glow=None):
    me = o.data; me.calc_loop_triangles(); mw = o.matrix_world; rot = mw.to_3x3(); V, T, seen = out.setdefault(key, ([], [], {}))
    N = me.corner_normals; cache = {}
    for t in me.loop_triangles:
        if sel and not sel(me.polygons[t.polygon_index], mw): continue
        ids = []
        for li, vi in zip(t.loops, t.vertices):
            n = N[li].vector
            if wheel: p = me.vertices[vi].co; p = Vector((-p.x, p.z, p.y+.045)); n = Vector((-n.x, n.z, n.y))
            else:
                p = mw @ me.vertices[vi].co; n = (rot @ n).normalized(); p = p+n*lift; x, k = warp(p.x); n = Vector((n.x/k, n.y, n.z)).normalized()
                p = Vector((x, p.z, -p.y)); n = Vector((n.x, n.z, -n.y))
            m = mats[t.material_index] if not glow else glow
            v = struct.pack("<3h3b3B4B", *(round(q*10000) for q in p), *(max(-127, min(127, round(q*127))) for q in n), *(b8(q) for q in m[3]), m[0], b8(m[1]), b8(m[4]) if len(m) > 4 else 0, b8(m[2]))
            if v not in seen: seen[v] = len(V); V.append(v)
            ids.append(seen[v])
        if len(set(ids)) == 3: T.append(ids)

INSIDE = ("Seat", "Headrest", "Rear Cushion", "Rear Backrest", "Rear Seat", "Parcel", "Instrument", "Console", "Meter", "Partition", "Inside", "Front Armrest", "Rear Armrest", "Dashboard")
SMALL = ("Fare Line", "Grille Rib", "Grille Bar", "Wiper", "Antenna", "Mirror Glass", "Handle Cup", "Roof OFF", "Roof DUTY", "Plate State", "Headlight Bulb", "Headlight Lens", "Headlight Well", "Headlight Divider", "Reverse", "Edge", "Bumper Core", "Fuel", "Rear Side Seam", "Wheel Slots", "Trim L", "Trim R")
for lod in (0, 1):
    ns = {"LOD": lod}; exec(compile(open(HERE+"/taxi.py").read(), "taxi.py", 'exec'), ns); bpy.context.view_layer.update()
    for o in ns["col"].objects:
        n = o.name.split("T02 ")[-1].split(".")[0]; par = o.parent.name.split(".")[0] if o.parent else ""; side = 1 if n.endswith(" R") else 0
        if o.type != 'MESH':
            if lod == 0 and n in ("Hood", "Trunk") or n[:-2] in ("Front Door", "Rear Door"):
                k = {"Hood": HOOD, "Trunk": TRUNK}.get(n, DOOR+side+(2 if n.startswith("Rear") else 0)); p = o.location
                if lod == 0: out[(0, PIVOT, k)] = ([struct.pack("<3h3b3B4B", round(warp(p.x)[0]*10000), round(p.z*10000), round(-p.y*10000), *[0]*10)], [], {})
            continue
        if n.startswith("Steering"): continue  # the game draws a wheel that turns
        if lod and (n.startswith(INSIDE) or any(w in n for w in SMALL)): continue
        mats = [look(m, lod) for m in o.data.materials]
        if par.startswith("Wheel "):
            if par == "Wheel Front L":
                put((lod, WHEEL, 0), o, mats, wheel=True)
                if lod == 0 and "Slots" not in n: put((lod, WHEEL, 2), o, mats, wheel=True)  # turning too fast to see the holes
            continue
        door = DOOR+(1 if par.endswith("R") else 0)+(2 if par.startswith("Rear") else 0) if "Door" in par else None
        if n in ("Windshield", "Rear Window"): slot = (lod, PANE, GLASS_F if n == "Windshield" else GLASS_R)
        elif n[:-2] in ("Front Glass", "Rear Glass"): slot = (lod, DPANE, door-DOOR)
        elif n == "Partition Window": slot = (lod, PANE, GLASS_L)
        elif n.startswith("Headlight Lens"): slot = (lod, PANE, LAMP+side)
        elif n.startswith("Headlight Well"): slot = (lod, BODY, 0)
        elif n.startswith(("Headlight", "Corner Signal")): slot = (lod, PART, LAMP+(1 if " R" in n else 0))
        elif door is not None: slot = (lod, PART, door)
        elif par in ("Hood", "Trunk"): slot = (lod, PART, HOOD if par == "Hood" else TRUNK)
        elif n in ("Front Bumper Seam", "Lower Intake") or n.startswith("Front Plate"): slot = (lod, PART, FRONT_BUMPER)
        elif n in ("Rear Bumper Seam", "Rear Bumper Strip"): slot = (lod, PART, REAR_BUMPER)
        else: slot = (lod, BODY, 0)
        if n == "Body":
            def where(p, mw, k):
                c = p.center; f = p.material_index == 0 or c.z < .24
                return (FRONT_BUMPER if f and c.x > 2.0 and c.z < .553 else REAR_BUMPER if f and c.x < -1.88 and c.z < .632 else -1) == k
            for k, sl in ((-1, slot), (FRONT_BUMPER, (lod, PART, FRONT_BUMPER)), (REAR_BUMPER, (lod, PART, REAR_BUMPER))): put(sl, o, mats, lambda p, mw, k=k: where(p, mw, k))
        else: put(slot, o, mats)
        if lod: continue
        G = lambda c, e: (GLOW, .5, 0, c, e)
        def lit(name, c, e, lift, i=0): put((0, LIT, LT[name]+i), o, mats, lift=lift, glow=G(c, e), sel=lambda p, mw: (mw.to_3x3() @ p.normal).dot(FACE) > .25)
        FACE = Vector((-1, 0, 0))
        if n.startswith("Tail Light") and "Edge" not in n: lit(TAIL, (.66, .06, .07), 0., .003); lit(BRAKE, (1, .13, .08), .28, .006); lit(IND_L, (1, .30, .10), .30, .009, side)
        if n.startswith("Reverse Light"): lit(REV, (.96, .97, 1), .25, .008)
        FACE = Vector((1, 0, 0))
        if n.startswith("Headlight Bulb"): lit(HEAD_L, (1, .95, .86), .55, .004, 1 if " R" in n else 0)
        if n.startswith("Corner Signal"): lit(IND_L, (1, .62, .12), .30, .004, side)
        if n.startswith("Roof Number"):
            FACE = Vector((1 if n.endswith("F") else -1, 0, 0)); lit(ROOF, (1, .97, .85), .32, .0015)
total = [0, 0]
with open(HERE+"/../assets/models/taxi.car", "wb") as f:
    f.write(b"CAR1"+struct.pack("<I", len(out)))
    for (lod, slot, i), (V, T, _) in sorted(out.items()):
        f.write(struct.pack("<4B2I", lod, slot, i, 0, len(V), len(T))+b"".join(V)+b"".join(struct.pack("<3I", *t) for t in T)); total[lod] += len(T)
        print("SLOT", lod, ("body","part","pane","dpane","lit","wheel","pivot")[slot], i, len(V), len(T))
print("EXPORTED near %d, light %d triangles" % tuple(total)); result = {"near": total[0], "light": total[1]}
