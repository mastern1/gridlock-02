# Rebuilds the taxi and photographs it: front, rear, side, doors open. Run inside Blender with FOLDER set.
import bpy, math, os
HERE = globals().get("HERE", "/home/nour/gridlock-02/art"); FOLDER = globals().get("FOLDER", os.path.expanduser("~/.cache/gridlock-art"))
a = {}; exec(compile(open(HERE+"/taxi.py").read(), "taxi.py", 'exec'), a); b = {}; exec(open(HERE+"/studio.py").read(), b)
b["shoot"]("Taxi 2002", FOLDER, {"front": ((5.6,-4.2,1.55),(.25,0,.62),50), "rear": ((-6.0,-4.0,2.1),(-.4,0,.62),50), "nose": ((4.9,-1.5,1.0),(2.2,-.1,.62),50), "tail": ((-4.9,-2.1,1.3),(-2.1,-.3,.78),50)})
for n, t in (("Front Door R", -58), ("Rear Door R", -50)): bpy.data.objects[n].rotation_euler.z = math.radians(t)
b["shoot"]("Taxi 2002", FOLDER, {"open": ((1.2,-4.8,1.7),(-.1,0,.75),36)})
for n in ("Front Door R", "Rear Door R"): bpy.data.objects[n].rotation_euler.z = 0
result = a["result"]
