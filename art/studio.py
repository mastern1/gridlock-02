# Takes pictures of a model in a scene of its own (sun, sky, asphalt), without touching the main scene.
# shoot(collection name, folder, {picture name: (camera position, target, lens)}, size)
import bpy, math
from mathutils import Vector
def shoot(name, folder, views, size=(1280, 720)):
    sc = bpy.data.scenes.get("Studio") or bpy.data.scenes.new("Studio")
    if not sc.camera:
        cam = bpy.data.objects.new("Studio Camera", bpy.data.cameras.new("Studio Camera")); sc.collection.objects.link(cam); sc.camera = cam
        l = bpy.data.lights.new("Studio Sun", 'SUN'); l.energy = 4.0; l.angle = .012; l.color = (1, .94, .85)
        sun = bpy.data.objects.new("Studio Sun", l); sun.rotation_euler = (math.radians(48), 0, math.radians(38)); sc.collection.objects.link(sun)
        me = bpy.data.meshes.new("Studio Ground"); me.from_pydata([(-60,-60,0),(60,-60,0),(60,60,0),(-60,60,0)], [], [(0,1,2,3)])
        m = bpy.data.materials.new("Studio Asphalt")
        if m.node_tree is None: m.use_nodes = True
        N, L = m.node_tree.nodes, m.node_tree.links; b = next(n for n in N if n.type == 'BSDF_PRINCIPLED'); b.inputs["Roughness"].default_value = .85
        co = N.new('ShaderNodeTexCoord'); ns = N.new('ShaderNodeTexNoise'); ns.inputs['Scale'].default_value = 90; ns.inputs['Detail'].default_value = 6
        cr = N.new('ShaderNodeValToRGB'); cr.color_ramp.elements[0].color = (.035,.035,.037,1); cr.color_ramp.elements[1].color = (.12,.12,.12,1)
        L.new(co.outputs['Object'], ns.inputs['Vector']); L.new(ns.outputs[0], cr.inputs[0]); L.new(cr.outputs[0], b.inputs["Base Color"])
        me.materials.append(m); sc.collection.objects.link(bpy.data.objects.new("Studio Ground", me))
        w = bpy.data.worlds.new("Studio Sky"); sc.world = w
        if w.node_tree is None: w.use_nodes = True
        N, L = w.node_tree.nodes, w.node_tree.links; bg = next(n for n in N if n.type == 'BACKGROUND'); bg.inputs[1].default_value = .9
        co = N.new('ShaderNodeTexCoord'); sp = N.new('ShaderNodeSeparateXYZ'); cr = N.new('ShaderNodeValToRGB'); e = cr.color_ramp.elements
        e[0].position = .0; e[0].color = (.40,.41,.42,1); e[1].position = 1.; e[1].color = (.12,.25,.55,1)
        for p, c in ((.03,(.55,.56,.56,1)), (.25,(.42,.55,.75,1))): e.new(p).color = c
        L.new(co.outputs['Generated'], sp.inputs[0]); L.new(sp.outputs[2], cr.inputs[0]); L.new(cr.outputs[0], bg.inputs[0])
    for c in list(sc.collection.children): sc.collection.children.unlink(c)
    sc.collection.children.link(bpy.data.collections[name])
    r = sc.render; r.engine = 'BLENDER_EEVEE'; r.resolution_x, r.resolution_y = size; r.resolution_percentage = 100; r.image_settings.file_format = 'PNG'
    sc.eevee.taa_render_samples = 48
    if hasattr(sc.eevee, "use_raytracing"): sc.eevee.use_raytracing = True
    sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'
    for n, (p, t, lens) in views.items():
        cam = sc.camera; cam.location = p; cam.rotation_euler = (Vector(t)-Vector(p)).to_track_quat('-Z', 'Y').to_euler(); cam.data.lens = lens
        r.filepath = "%s/%s.png" % (folder, n); bpy.ops.render.render(write_still=True, scene=sc.name)
