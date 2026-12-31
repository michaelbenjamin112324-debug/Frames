"""Takes the pictures of the far towers: eight of the kit's own towers, straight from the front, on one sheet with alpha.
python3 make_imposters.py  (pip install bpy). They become the 48 cards of SM_AK_FarCity."""
import math, os, random, sys
import bpy, numpy as np
from mathutils import Vector
HERE = os.path.dirname(os.path.abspath(__file__)); T = HERE + '/Textures/T_AK_'; rnd = random.Random(4); W, H = 512, 1024; sheet = np.zeros((2048, 2048, 4), np.float32)
SET = [('Mega_A', 0, 'Neo_Orbit', (.05, .75, 1)), ('Mega_B', 0, 'Neo_Halo', (1, .32, .05)), ('Mega_C', 0, 'Neo_Kite', (.05, .75, 1)), ('Skyline_A', 20, None, (1, .32, .05)), ('Skyline_B', 50, 'Neo_Noodle', (1, .1, .2)), ('Skyline_C', 10, None, (.05, .75, 1)), ('Mega_A', 90, 'Neo_Lung', (1, .32, .05)), ('Mega_B', 90, None, (1, .06, .42))]
def mat(name, col=(0, 0, 0), glow=0, pic=None):
    m = bpy.data.materials.new(name); m.use_nodes = True; n = m.node_tree; n.nodes.clear(); o = n.nodes.new('ShaderNodeOutputMaterial'); e = n.nodes.new('ShaderNodeEmission'); n.links.new(e.outputs[0], o.inputs[0]); e.inputs[0].default_value = (*col, 1); e.inputs[1].default_value = glow or 1
    if pic:
        t = n.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(pic); mul = n.nodes.new('ShaderNodeMixRGB'); mul.blend_type = 'ADD'; mul.inputs[0].default_value = 1; mul.inputs[2].default_value = (*col, 1); n.links.new(t.outputs[0], mul.inputs[1]); n.links.new(mul.outputs[0], e.inputs[0])
    return m
for i, (name, yaw, sign, col) in enumerate(SET):
    bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; bpy.ops.import_scene.fbx(filepath='%s/Meshes/SM_AK_%s.fbx' % (HERE, name)); ob = [o for o in bpy.data.objects if o.type == 'MESH'][0]
    ob.rotation_euler.z += math.radians(yaw); bpy.context.view_layer.update(); P = [ob.matrix_world @ v.co for v in ob.data.vertices]; lo = Vector([min(p[k] for p in P) for k in range(3)]); hi = Vector([max(p[k] for p in P) for k in range(3)])
    for s in ob.material_slots: k = s.name.split('.')[0]; s.material = mat('f', (.012, .015, .02), 1.6, T + 'Facade.png') if k == 'Facade' else mat('g', col, 2.2) if k == 'Glow' else mat('t', (.006, .008, .011))
    top = hi.z; bottom = max(lo.z, hi.z - 90); tall = top - bottom; mid = (lo + hi) / 2
    if sign:
        big = tall * .34; bpy.ops.mesh.primitive_plane_add(size=1, location=(mid.x + rnd.uniform(-.05, .05) * tall, lo.y - 1, bottom + tall * rnd.uniform(.5, .66)), rotation=(math.pi / 2, 0, 0)); q = bpy.context.object; q.scale = (big * (.5 if 'Lung' in sign else 1) * .9, big * (1 if 'Lung' in sign else .5) * .9, 1); q.data.materials.append(mat('s', (0, 0, 0), 1.3, T + sign + '.png'))
    c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = tall * 1.03; c.clip_end = 5000; o = bpy.data.objects.new('c', c); sc.collection.objects.link(o); o.location = (mid.x, lo.y - 500, bottom + tall / 2 * 1.02); o.rotation_euler = (math.pi / 2, 0, 0); sc.camera = o
    r = sc.render; r.engine = 'CYCLES'; sc.cycles.samples = 24; sc.cycles.use_denoising = False; r.film_transparent = True; r.resolution_x, r.resolution_y = W, H; sc.view_settings.view_transform = 'Standard'; r.image_settings.file_format = 'PNG'; r.image_settings.color_mode = 'RGBA'; r.filepath = '/tmp/imp.png'; bpy.ops.render.render(write_still=True)
    im = bpy.data.images.load('/tmp/imp.png'); a = np.empty(W * H * 4, np.float32); im.pixels.foreach_get(a); a = a.reshape(H, W, 4); x, y = i % 4 * W, i // 4 * H; sheet[y:y + H, x:x + W] = a  # rows from the bottom up, like the texture places in make_kit.py
sheet[..., :3][sheet[..., 3] < .02] = (.02, .025, .03)
im = bpy.data.images.new('sheet', 2048, 2048, alpha=True); im.pixels.foreach_set(sheet.ravel()); im.filepath_raw = T + 'Imposters.png'; im.file_format = 'PNG'; im.save(); print('far towers ready')
