"""Takes the magazine out of each finished gun, for the reload: SM_<gun>_Mag and SM_<gun>_Open, in the gun's own place and with its pictures.
python split_magazines.py <folder with the guns>"""
import bpy, bmesh, sys
from mathutils import Vector
OUT = sys.argv[1]
for name in ('AR', 'Compact', 'SMG', 'DMR', 'Sniper'):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'{OUT}/SM_{name}.glb')
    gun = next(o for o in bpy.data.objects if o.type == 'MESH'); M = gun.matrix_world; mesh = bmesh.new(); mesh.from_mesh(gun.data); mesh.verts.ensure_lookup_table()
    up, seen = list(range(len(mesh.verts))), {}
    def root(a):
        while up[a] != a: up[a] = up[up[a]]; a = up[a]
        return a
    for v in mesh.verts:  # the file splits corners at seams: same place, same piece
        k = tuple(round(c, 5) for c in v.co)
        if k in seen: up[root(v.index)] = root(seen[k])
        else: seen[k] = v.index
    for e in mesh.edges: up[root(e.verts[0].index)] = root(e.verts[1].index)
    box = {}
    for v in mesh.verts:
        b = box.setdefault(root(v.index), [Vector((9,) * 3), Vector((-9,) * 3)]); p = M @ v.co
        for i in range(3): b[0][i] = min(b[0][i], p[i]); b[1][i] = max(b[1][i], p[i])
    low = sorted(box.values(), key=lambda b: b[0].z); body = max(low[:2], key=lambda b: b[1].z - b[0].z)  # foot plate and body hang lowest
    inside = {r for r, b in box.items() if b[1].z < body[1].z + .004 and b[0].x > body[0].x - .012 and b[1].x < body[1].x + .012}
    belongs = [root(v.index) in inside for v in mesh.verts]; mesh.free()
    for end, keep in (('Mag', True), ('Open', False)):
        part = gun.copy(); part.data = gun.data.copy(); bpy.context.collection.objects.link(part); part.name = part.data.name = f'SM_{name}_{end}'
        m = bmesh.new(); m.from_mesh(part.data); m.verts.ensure_lookup_table(); bmesh.ops.delete(m, geom=[v for v in m.verts if belongs[v.index] != keep], context='VERTS'); m.to_mesh(part.data); m.free()
        bpy.ops.object.select_all(action='DESELECT'); part.select_set(True); bpy.context.view_layer.objects.active = part
        bpy.ops.export_scene.gltf(filepath=f'{OUT}/{part.name}.glb', use_selection=True, export_format='GLB', export_yup=True, export_apply=True, export_tangents=True, export_materials='EXPORT', export_image_format='NONE')
        print(part.name, len(part.data.polygons), 'triangles')
