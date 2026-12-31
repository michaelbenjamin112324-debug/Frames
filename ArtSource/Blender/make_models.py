"""Models and rigs everything original in Frames, in real Blender (pip install bpy, or run from Blender's Scripting tab).
Metres. Faces +X, Z up. Blender's -Y is the soldier's right."""
import bpy, math, os, sys
from mathutils import Vector as V, Matrix as M, Quaternion as Q
OUT = sys.argv[1] if __name__ == '__main__' and len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets')
def wipe():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for n in 'Armor Shell Fabric Dark Cloth Metal Glow Stone Trim Visor'.split(): bpy.data.materials.new(n)
parts = []
def finish(o, mat, bone, bevel, seg=2):
    o.data.materials.append(bpy.data.materials[mat]); bpy.context.view_layer.objects.active = o
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    for p in o.data.polygons: p.use_smooth = True
    if bevel:
        m = o.modifiers.new('b', 'BEVEL'); m.width = bevel; m.segments = seg; m.limit_method = 'ANGLE'; m.angle_limit = 0.6; m.harden_normals = True
        bpy.ops.object.modifier_apply(modifier='b')
    if bone: o.vertex_groups.new(name=bone).add(range(len(o.data.vertices)), 1, 'REPLACE')
    parts.append(o); return o
def box(bone, mat, at, size, rot=(0, 0, 0), top=(1, 1), shift=(0, 0), bevel=None):
    """A bevelled block. top scales the upper face, shift slides it: enough for armour plates."""
    bpy.ops.mesh.primitive_cube_add(size=1); o = bpy.context.object
    for v in o.data.vertices:
        if v.co.z > 0: v.co.x = v.co.x * top[0] + shift[0] / size[0]; v.co.y = v.co.y * top[1] + shift[1] / size[1]
    o.scale = size; o.rotation_euler = [math.radians(a) for a in rot]; o.location = at
    return finish(o, mat, bone, min(size) * 0.16 if bevel is None else bevel)
def tube(bone, mat, a, b, r0, r1=None, n=12, bevel=0.0):
    a, b = V(a), V(b); d = b - a
    bpy.ops.mesh.primitive_cone_add(vertices=n, radius1=r0, radius2=r0 if r1 is None else r1, depth=d.length); o = bpy.context.object
    o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler(); o.location = (a + b) / 2; return finish(o, mat, bone, bevel, 1)
def ball(bone, mat, at, r, squash=(1, 1, 1)):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=16, ring_count=10, radius=r); o = bpy.context.object; o.scale = squash; o.location = at; return finish(o, mat, bone, 0)
def ring(bone, mat, at, R, r, rot=(0, 0, 0), n=48):
    bpy.ops.mesh.primitive_torus_add(major_segments=n, minor_segments=8, major_radius=R, minor_radius=r); o = bpy.context.object; o.rotation_euler = [math.radians(a) for a in rot]; o.location = at; return finish(o, mat, bone, 0)
def plate(bone, mat, a, b, t, w, h, out, bevel=None, top=(1, 1)):
    """Armour lying along a limb from a to b: t along it (0 to 1), out = offset direction and distance."""
    a, b = V(a), V(b); d = (b - a); z = d.normalized(); o = V(out); x = (o - z * o.dot(z)).normalized(); y = z.cross(x)
    m = M((x, y, z)).transposed(); s = box(bone, mat, (0, 0, 0), (w, h, d.length * (t[1] - t[0])), top=top, bevel=bevel); s.rotation_euler = m.to_euler(); s.location = a + d * ((t[0] + t[1]) / 2) + x * o.length; return s
def limb(bone, mat, a, b, rows, n=16):
    """Cloth over muscle: ellipses along a limb. rows: (t, forwards, backwards, sideways) from a to b."""
    a, b = V(a), V(b); z = (b - a).normalized(); x = V((1, 0, 0)); x = (x - z * x.dot(z)).normalized(); y = z.cross(x); vs, fs = [], []
    for t, f, k, w in rows:
        for i in range(n): c, q = math.cos(i / n * math.tau), math.sin(i / n * math.tau); vs.append(a + (b - a) * t + x * (c * (f if c > 0 else k)) + y * (q * w))
    for r in range(len(rows) - 1):
        for i in range(n): j = (i + 1) % n; fs.append((r * n + i, r * n + j, r * n + n + j, r * n + n + i))
    fs += [tuple(reversed(range(n))), tuple(range((len(rows) - 1) * n, len(rows) * n))]; me = bpy.data.meshes.new('l'); me.from_pydata(vs, [], fs); o = bpy.data.objects.new('l', me); bpy.context.collection.objects.link(o)
    import bmesh; bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free(); o.select_set(True); return finish(o, mat, bone, 0)
def shell(bone, mat, a, b, t, out, rows, arc=150, thick=.012, n=9, bevel=.0035):
    """Armour bent round a limb. rows: (share of the length, radius, share of the arc), so an edge can sweep in and out."""
    a, b = V(a), V(b); z = (b - a).normalized(); x = V(out); x = (x - z * x.dot(z)).normalized(); y = z.cross(x); vs, fs = [], []
    for g, r, w in rows:
        p = a + (b - a) * (t[0] + (t[1] - t[0]) * g)
        for i in range(n): q = math.radians(arc * w * (i / (n - 1) - .5)); vs.append(p + (x * math.cos(q) + y * math.sin(q)) * r)
    m = len(rows)
    for r in range(m - 1):
        for i in range(n - 1): fs.append((r * n + i, r * n + i + 1, r * n + n + i + 1, r * n + n + i))
    me = bpy.data.meshes.new('s'); me.from_pydata(vs, [], fs); o = bpy.data.objects.new('s', me); bpy.context.collection.objects.link(o); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    k = o.modifiers.new('t', 'SOLIDIFY'); k.thickness = thick; k.offset = 1 if (V(me.polygons[0].normal).dot(x) > 0) else -1; bpy.ops.object.modifier_apply(modifier='t'); return finish(o, mat, bone, bevel, 1)
def hose(bone, mat, pts, r, n=7):
    """A cable through points, smoothed."""
    P = [V(p) for p in pts]; Q = []
    for i in range(len(P) - 1):
        p0, p1, p2, p3 = P[max(0, i - 1)], P[i], P[i + 1], P[min(len(P) - 1, i + 2)]
        for k in range(4): u = k / 4; Q.append(.5 * (2 * p1 + (p2 - p0) * u + (2 * p0 - 5 * p1 + 4 * p2 - p3) * u * u + (3 * p1 - p0 - 3 * p2 + p3) * u ** 3))
    Q.append(P[-1])
    for q, w in zip(Q, Q[1:]): tube(bone, mat, q, w, r, r, n)
def join(name):
    bpy.ops.object.select_all(action='DESELECT')
    for o in parts: o.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); bpy.ops.object.join(); o = bpy.context.object; o.name = o.data.name = name; parts.clear(); print(name, sum(len(p.vertices) - 2 for p in o.data.polygons), 'triangles'); return o
def export(name, **k):
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, name), export_format='GLB', export_texcoords=False, export_yup=True, export_animations=False, **k)

# ------------------------------------------------------------------ the trooper: exo-suit, jump pack, single slit visor
J = dict(hips=(0, 0, .84), chest=(0, 0, 1.0), head=(.01, 0, 1.30), armR=(0, -.225, 1.20), foreR=(.06, -.30, .985), handR=(.25, -.13, 1.03), armL=(.02, .225, 1.20), foreL=(.20, .27, 1.0), handL=(.43, .01, 1.04),
         legR=(0, -.10, .82), shinR=(.025, -.115, .46), footR=(-.02, -.12, .09), legL=(0, .10, .82), shinL=(.025, .115, .46), footL=(-.02, .12, .09), gun=(.25, -.10, 1.08))
PARENT = dict(hips=None, chest='hips', head='chest', armR='chest', foreR='armR', armL='chest', foreL='armL', legR='hips', shinR='legR', footR='shinR', legL='hips', shinL='legL', footL='shinL', gun='chest')
def trooper():
    wipe()
    # torso: layered plates over cloth
    box('hips', 'Cloth', (0, 0, .87), (.20, .27, .16), top=(.92, .88)); box('hips', 'Dark', (.0, 0, .925), (.235, .31, .05)); box('hips', 'Metal', (.115, 0, .925), (.03, .07, .055))
    for s in (1, -1): box('hips', 'Shell', (.01, .155 * s, .85), (.17, .04, .15), rot=(-10 * s, 0, 0), top=(1, .7)); box('hips', 'Dark', (-.07, .15 * s, .90), (.08, .06, .09))
    for y, w, m in ((.095, .055, 'Dark'), (-.085, .070, 'Fabric'), (.155, .045, 'Fabric'), (-.158, .045, 'Dark')): box('hips', m, (.108 if abs(y) < .12 else .060, y, .905), (.040, w, .064), rot=(0, 0, 40 * (1 if y > 0 else -1) if abs(y) > .12 else 0), top=(.85, .92), bevel=.009)
    box('hips', 'Armor', (.105, 0, .83), (.03, .12, .12), rot=(0, 8, 0), top=(1, 1.35))
    box('chest', 'Cloth', (-.005, 0, 1.03), (.19, .27, .17), top=(1.05, 1.12)); box('chest', 'Dark', (0, 0, 1.165), (.225, .37, .16), top=(.82, .86))
    for s in (1, -1):
        box('chest', 'Dark', (.085, .06 * s, 1.03), (.05, .10, .09), rot=(0, 8, 9 * s))
        box('chest', 'Dark', (.02, .13 * s, 1.262), (.13, .05, .035), rot=(18 * s, 0, 0)); tube('chest', 'Metal', (.10, .15 * s, 1.09), (-.09, .15 * s, 1.04), .009)
    # jump pack
    box('chest', 'Shell', (-.155, 0, 1.17), (.09, .20, .20), top=(.75, .8)); box('chest', 'Dark', (-.16, 0, 1.05), (.075, .16, .05))
    for s in (1, -1): tube('chest', 'Metal', (-.165, .125 * s, 1.22), (-.18, .135 * s, 1.03), .036, .044, 14, .006); tube('chest', 'Glow', (-.18, .135 * s, 1.034), (-.1815, .136 * s, 1.022), .032, .032, 14); box('chest', 'Shell', (-.15, .165 * s, 1.17), (.07, .02, .10), rot=(0, 5, 0), top=(.6, 1))
    tube('head', 'Cloth', (0, 0, 1.25), (.008, 0, 1.34), .062, .058, 14)
    # arms
    for s, sh, el, ha, A, F in ((-1, 'armR', 'foreR', 'handR', 'armR', 'foreR'), (1, 'armL', 'foreL', 'handL', 'armL', 'foreL')):
        a, e, h = V(J[sh]), V(J[el]), V(J[ha]); out = V((-.02, s, 0)).normalized()
        ball(A, 'Dark', a, .062); tube(A, 'Cloth', a, e, .050, .044, 14); ball(A, 'Dark', e, .046); tube(F, 'Cloth', e, h, .044, .034, 14)
        box(A, 'Armor' if s < 0 else 'Shell', a + V((0, .032 * s, .012)), (.150, .10, .135), rot=(-20 * s, 0, 0), top=(.72, .62), shift=(0, -.018 * s), bevel=.022); box(A, 'Dark', a + V((0, .055 * s, -.062)), (.125, .035, .05), rot=(-12 * s, 0, 0)); box(A, 'Glow', a + V((.0, .083 * s, -.012)), (.055, .006, .009), rot=(-20 * s, 0, 0), bevel=0)
        shell(A, 'Shell', a, e, (.42, .92), out, ((0, .058, .8), (.2, .060, 1), (.75, .054, 1), (1, .050, .7)), 170); shell(F, 'Shell', e, h, (.08, .50), out, ((0, .046, .6), (.25, .053, 1), (1, .049, .9)), 190, .010); shell(F, 'Shell', e, h, (.54, .86), out, ((0, .047, .9), (.6, .043, 1), (1, .039, .7)), 200, .009); shell(F, 'Armor', e, h, (.18, .44), out, ((0, .061, .5), (.3, .065, 1), (1, .061, .8)), 80, .006)
        tube(F, 'Dark', e + (h - e) * .88, e + (h - e) * .95, .040, .038, 16, .003); hose(A, 'Dark', (a + V((-.05, .02 * s, .02)), a.lerp(e, .5) + V((-.062, .012 * s, 0)), e + V((-.05, .01 * s, .02))), .0075)
        d = (h - e).normalized(); box(F, 'Dark', h + d * .03, (.085, .055, .06), rot=(0, 0, math.degrees(math.atan2(d.y, d.x))), bevel=.016)
    # legs
    for s, L, S, K in ((-1, 'legR', 'shinR', 'footR'), (1, 'legL', 'shinL', 'footL')):
        a, k, f = V(J[L]), V(J[S]), V(J[K]); fw = V((1, 0, 0)); sd = V((0, s, 0))
        ball(L, 'Cloth', a + V((0, .004 * s, .012)), .092, (1, .92, 1)); box('hips', 'Dark', (.0, .100 * s, .835), (.19, .12, .06), rot=(14 * s, 0, 0), top=(1, .8), bevel=.022); limb(L, 'Cloth', a, k, ((-.02, .074, .078, .072), (.18, .088, .086, .080), (.45, .084, .078, .074), (.75, .066, .064, .060), (1.0, .056, .054, .054))); limb(S, 'Cloth', k, f, ((-.02, .054, .052, .052), (.14, .050, .066, .056), (.32, .048, .082, .060), (.55, .046, .066, .052), (.8, .042, .044, .042), (1, .044, .044, .042)))
        shell(L, 'Shell', a, k, (.07, .43), fw + sd * .45, ((0, .096, .45), (.22, .103, .9), (.75, .100, 1), (1, .094, .82)), 150, .013); shell(L, 'Shell', a, k, (.46, .82), fw + sd * .25, ((0, .092, .82), (.25, .091, 1), (.75, .078, .85), (1, .070, .35)), 150, .012); [box(L, 'Metal', a.lerp(k, .445) + V((.086 * math.cos(g), .086 * math.sin(g), 0)), (.008, .016, .008), rot=(0, 0, math.degrees(g)), bevel=.002) for g in (s * -.35, s * .25, s * .85)]; shell(L, 'Dark', a, k, (.20, .74), sd - fw * .5, ((0, .090, .6), (.15, .096, 1), (.85, .078, 1), (1, .070, .6)), 95, .010)
        for q in (.24, .66): tube(L, 'Dark', a.lerp(k, q), a.lerp(k, q + .05), .0955 - q * .032, .0940 - q * .032, 20, .002); box(L, 'Metal', a.lerp(k, q + .025) + sd * (.099 - q * .032), (.030, .010, .026), bevel=.003)
        ball(L, 'Dark', k, .056); shell(S, 'Armor', k + V((.004, 0, .070)), k + V((.002, 0, -.075)), (0, 1), fw, ((0, .056, .25), (.22, .063, .72), (.5, .066, 1), (.78, .063, .72), (1, .057, .25)), 105, .012); box(S, 'Dark', k + V((.0785, 0, .002)), (.006, .034, .050), bevel=.002); tube(S, 'Metal', k + sd * .050, k + sd * .068, .024, .020, 14, .003)
        shell(S, 'Shell', k, f, (.20, .66), fw, ((0, .054, .4), (.16, .062, .85), (.6, .060, 1), (1, .054, .8)), 180, .012); shell(S, 'Shell', k, f, (.69, .93), fw, ((0, .054, .9), (.5, .054, 1), (1, .061, .75)), 215, .010); box(S, 'Metal', k.lerp(f, .44) + V((.0745, 0, 0)), (.006, .010, .120), rot=(0, 4, 0), bevel=.002); shell(S, 'Dark', k, f, (.16, .56), -fw, ((0, .072, .6), (.3, .092, 1), (.7, .086, .9), (1, .064, .5)), 110, .009)
        hose(S, 'Dark', (k + V((-.050, .030 * s, .01)), k.lerp(f, .3) + V((-.040, .064 * s, 0)), k.lerp(f, .7) + V((-.030, .050 * s, 0)), f + V((-.045, .030 * s, .02))), .0065)
        limb(K, 'Dark', f + V((-.012, 0, .075)), f + V((-.012, 0, -.055)), ((0, .046, .046, .044), (.35, .050, .050, .047), (.7, .056, .054, .050), (1, .060, .058, .052)), 14)
        box(K, 'Dark', f + V((.062, 0, -.050)), (.180, .096, .062), top=(.62, .74), shift=(-.030, 0), bevel=.018); box(K, 'Shell', f + V((.118, 0, -.034)), (.080, .090, .040), rot=(0, 16, 0), top=(.55, .74), shift=(-.012, 0), bevel=.014); box(K, 'Shell', f + V((-.056, 0, -.036)), (.034, .076, .060), rot=(0, -8, 0), top=(.8, .8), bevel=.010)
        box(K, 'Metal', f + V((.045, 0, -.084)), (.245, .102, .012), bevel=.004); [box(K, 'Dark', f + V((-.050 + .048 * i, 0, -.0905)), (.022, .100, .008), bevel=0) for i in range(5)]; [box(K, 'Fabric', f + V((.040 + .012 * i, 0, .010 - .014 * i)), (.010, .070 + .004 * i, .008), rot=(0, 40, 0), bevel=.002) for i in range(3)]
    # rifle
    g = V((.25, -.10, 1.08)); B = 'gun'
    box(B, 'Dark', g + V((.02, 0, .01)), (.34, .042, .075), top=(.92, .8)); box(B, 'Armor', g + V((.13, 0, .012)), (.22, .050, .052), top=(1, .7)); box(B, 'Dark', g + V((-.21, 0, -.005)), (.14, .036, .085), top=(1, .8), shift=(.02, 0)); box(B, 'Dark', g + V((-.02, 0, -.065)), (.042, .034, .085), rot=(0, 16, 0)); box(B, 'Armor', g + V((.085, 0, -.075)), (.052, .032, .115), rot=(0, -14, 0))
    tube(B, 'Metal', g + V((.22, 0, .018)), g + V((.44, 0, .018)), .012, .012, 10); tube(B, 'Dark', g + V((.40, 0, .018)), g + V((.49, 0, .018)), .021, .019, 10, .003); box(B, 'Dark', g + V((.0, 0, .068)), (.10, .034, .045)); box(B, 'Glow', g + V((.052, 0, .070)), (.006, .022, .026), bevel=0); box(B, 'Glow', g + V((.14, -.026, .012)), (.10, .004, .006), bevel=0); box(B, 'Glow', g + V((.14, .026, .012)), (.10, .004, .006), bevel=0)
    made = [join('Body')]
    made += [vanguard(), rusher(), marksman()]
    arm = bpy.data.armatures.new('Rig'); rig = bpy.data.objects.new('Rig', arm); bpy.context.collection.objects.link(rig); bpy.context.view_layer.objects.active = rig; bpy.ops.object.mode_set(mode='EDIT')
    for n, p in PARENT.items():
        b = arm.edit_bones.new(n); b.head = J[n]; b.tail = V(J[n]) + V((0, 0, .08)); b.roll = 0  # every bone points straight up, so the game can turn them in plain axes
        if p: b.parent = arm.edit_bones[p]
    bpy.ops.object.mode_set(mode='OBJECT')
    for o in made: o.parent = rig; o.modifiers.new('Rig', 'ARMATURE').object = rig
    export('Trooper.glb', export_skins=True)

SIDES = ((-1, 'armR', 'foreR', 'handR', 'legR', 'shinR', 'footR'), (1, 'armL', 'foreL', 'handL', 'legL', 'shinL', 'footL'))
def mark(bone, at, size, rot=(0, 0, 0), kind='plus', mat='Trim'):
    """Painted signs as thin strips: a plus, a pair of brackets or three bars. They face along +X before rot."""
    R = M.Rotation(math.radians(rot[2]), 3, 'Z') @ M.Rotation(math.radians(rot[1]), 3, 'Y') @ M.Rotation(math.radians(rot[0]), 3, 'X'); t = size * .16
    strips = {'plus': [(0, 0, size, t), (0, 0, t, size)], 'bars': [(0, (i - 1) * size * .36, size, t) for i in range(3)],
              'frame': [(y * size * .5, z * size * .5 - z * size * .13, t, size * .32) for y in (-1, 1) for z in (-1, 1)] + [(y * size * .5 - y * size * .13, z * size * .5, size * .32, t) for y in (-1, 1) for z in (-1, 1)]}[kind]
    for y, z, w, h in strips: o = box(bone, mat, V(at) + R @ V((0, y, z)), (.004, w, h), bevel=0); o.rotation_euler = R.to_euler()

def vanguard():
    """The wall: a slab for a face, a collar up to the jaw, shoulders in two storeys, a radiator on the back."""
    h = 'head'
    box(h, 'Dark', (.0, 0, 1.425), (.19, .17, .19), top=(.9, .86), bevel=.03); box(h, 'Shell', (-.012, 0, 1.500), (.215, .205, .105), top=(.78, .74), shift=(-.014, 0), bevel=.024)
    box(h, 'Armor', (.098, 0, 1.425), (.050, .176, .165), rot=(0, 5, 0), top=(.8, .92), bevel=.014); box(h, 'Visor', (.125, .012, 1.446), (.016, .138, .062), rot=(0, 5, 0), bevel=.006)
    for i, (y, w) in enumerate(((.030, .092), (.018, .066), (.040, .040))): box(h, 'Glow', (.1345, y, 1.464 - i * .018), (.004, w, .007), bevel=0)
    for s in (1, -1): box(h, 'Shell', (-.004, .104 * s, 1.420), (.120, .026, .135), top=(.8, .8), bevel=.010); tube(h, 'Metal', (-.02, .112 * s, 1.425), (-.02, .128 * s, 1.425), .030, .026, 14, .004); box(h, 'Dark', (.112, .050 * s, 1.365), (.03, .050, .030), rot=(0, -12, -12 * s), bevel=.006)
    box(h, 'Trim', (-.010, .046, 1.5535), (.150, .022, .005), rot=(0, 3, 0), bevel=0); box(h, 'Trim', (-.010, .018, 1.5545), (.150, .010, .005), rot=(0, 3, 0), bevel=0); mark(h, (.1262, -.050, 1.392), .022, (0, -5, 0))
    c = 'chest'
    box(c, 'Shell', (.108, 0, 1.180), (.085, .330, .165), rot=(0, -8, 0), top=(.70, .90), shift=(-.012, 0), bevel=.020); box(c, 'Armor', (.140, 0, 1.196), (.040, .150, .105), rot=(0, -8, 0), top=(.8, .86), bevel=.010); box(c, 'Dark', (.158, 0, 1.196), (.012, .108, .070), rot=(0, -8, 0), bevel=.003)
    for i in range(4): box(c, 'Metal', (.164, 0, 1.171 + i * .0165), (.010, .100, .006), rot=(0, 20, 0), bevel=0)
    box(c, 'Glow', (.1665, .064, 1.196), (.005, .006, .066), rot=(0, -8, 0), bevel=0); box(c, 'Shell', (.108, 0, 1.066), (.060, .240, .060), rot=(0, 6, 0), top=(.9, 1.12), bevel=.012); box(c, 'Armor', (.098, 0, 1.000), (.050, .200, .055), rot=(0, 10, 0), top=(.95, 1.1), bevel=.010)
    mark(c, (.1535, -.118, 1.205), .034, (0, -8, 0), 'frame'); mark(c, (.1425, .082, 1.066), .030, (0, 6, 0), 'bars')
    for s in (1, -1): box(c, 'Shell', (-.010, .118 * s, 1.325), (.210, .040, .130), rot=(-20 * s, 0, 0), top=(.72, .8), bevel=.012); box(c, 'Trim', (-.010, .150 * s, 1.318), (.120, .004, .014), rot=(-20 * s, 0, 0), bevel=0)
    box(c, 'Shell', (.108, 0, 1.290), (.040, .180, .075), rot=(0, -20, 0), top=(.8, .8), bevel=.010); box(c, 'Shell', (-.115, 0, 1.325), (.040, .210, .130), rot=(0, 12, 0), top=(1, .82), bevel=.012)
    for s in (1, -1): tube(c, 'Trim', (-.225, .070 * s, 1.09), (-.225, .070 * s, 1.27), .032, .032, 18, .006); tube(c, 'Metal', (-.225, .070 * s, 1.27), (-.225, .070 * s, 1.292), .020, .014, 12, .003); box(c, 'Dark', (-.215, .070 * s, 1.18), (.060, .080, .020), bevel=.004)
    for q, A, F, H, L, S, K in SIDES:
        a, e, w, k, f = V(J[A]), V(J[F]), V(J[H]), V(J[S]), V(J[K]); out = V((-.02, q, 0)).normalized(); fw = V((1, 0, 0))
        box(A, 'Shell', a + V((-.005, .062 * q, .050)), (.215, .130, .125), rot=(-16 * q, 0, 0), top=(.80, .66), shift=(0, -.018 * q), bevel=.018); box(A, 'Armor', a + V((-.005, .108 * q, -.012)), (.190, .045, .150), rot=(-10 * q, 0, 0), top=(.94, 1), bevel=.012); box(A, 'Dark', a + V((-.005, .098 * q, -.098)), (.150, .040, .035), rot=(-10 * q, 0, 0), bevel=.006)
        mark(A, a + V((.020, .1345 * q, -.006)), .050, (0, 10 * q if q > 0 else -10 * q, 90 * q), 'frame' if q < 0 else 'plus'); box(A, 'Trim', a + V((-.005, .1375 * q, -.066)), (.140, .004, .012), rot=(-10 * q, 0, 0), bevel=0)
        shell(F, 'Shell', e, w, (.04, .56), out, ((0, .062, .5), (.2, .072, .95), (1, .067, .9)), 160, .014); shell(F, 'Trim', e, w, (.20, .27), out, ((0, .0865, 1), (1, .0855, 1)), 80, .003, bevel=0)
        box(S, 'Shell', k + V((.066, 0, .006)), (.055, .112, .130), rot=(0, -6, 0), top=(.7, .78), bevel=.014); box(S, 'Trim', k + V((.0945, 0, .010)), (.005, .060, .014), rot=(0, -10, 0), bevel=0); shell(S, 'Armor', k, f, (.24, .94), fw, ((0, .080, .55), (.12, .086, .95), (.6, .080, 1), (.9, .076, 1), (1, .080, .8)), 150, .016); mark(S, k + V((.0975, .0, -.180)), .030, (0, 4, 0), 'plus')
        shell(L, 'Armor', V(J[L]), k, (.14, .62), fw + V((0, q * .5, 0)), ((0, .112, .5), (.15, .119, .95), (.8, .106, 1), (1, .098, .6)), 120, .014)
    return join('Vanguard')

def rusher():
    """The blade: a smooth wrap-round visor, two swept ears, one bare arm, a scarf that trails, springs on the calves."""
    h = 'head'
    ball(h, 'Dark', (-.004, 0, 1.448), .100, (1.04, .86, 1.02)); ball(h, 'Shell', (-.022, 0, 1.462), .102, (1.02, .90, 1.02)); ball(h, 'Visor', (.016, 0, 1.446), .093, (1.04, .90, .62))
    box(h, 'Shell', (.066, 0, 1.372), (.080, .098, .056), rot=(0, -14, 0), top=(1.05, 1.18), bevel=.014); box(h, 'Trim', (.108, 0, 1.374), (.005, .046, .008), rot=(0, -14, 0), bevel=0)
    for i in range(7): t = math.radians(-6 + i * 11); box(h, 'Glow', (.016 + .0975 * math.cos(t), .0845 * math.sin(t), 1.422), (.004, .017, .005), rot=(0, 0, math.degrees(t)), bevel=0)
    for s in (1, -1): box(h, 'Armor', (-.050, .096 * s, 1.492), (.200, .014, .062), rot=(0, 24, 5 * s), top=(.45, .6), shift=(-.060, 0), bevel=.004); box(h, 'Trim', (-.128, .100 * s, 1.545), (.060, .010, .018), rot=(0, 24, 5 * s), bevel=.002); tube(h, 'Metal', (.0, .084 * s, 1.452), (.0, .100 * s, 1.452), .026, .022, 16, .003)
    box(h, 'Armor', (-.02, 0, 1.561), (.150, .030, .012), rot=(0, 4, 0), bevel=.004); mark(h, (-.119, 0, 1.470), .034, (0, 0, 180), 'plus')
    c = 'chest'
    for s in (1, -1): box(c, 'Shell' if s < 0 else 'Armor', (.100, .076 * s, 1.185), (.060, .135, .120), rot=(0, -10, 10 * s), top=(.66, .86), shift=(-.010, -.006 * s), bevel=.016); box(c, 'Dark', (.020, .112 * s, 1.268), (.150, .036, .022), rot=(16 * s, 0, 0), bevel=.005)
    box(c, 'Dark', (.112, 0, 1.105), (.040, .180, .045), rot=(0, 6, 0), bevel=.008); box(c, 'Trim', (.134, -.036, 1.106), (.008, .060, .030), rot=(0, 6, 0), bevel=.002); box(c, 'Glow', (.1345, .050, 1.106), (.006, .050, .006), rot=(0, 6, 0), bevel=0); mark(c, (.1335, .080, 1.190), .030, (0, -10, 10), 'plus'); box(c, 'Shell', (.092, 0, 1.010), (.040, .150, .055), rot=(0, 10, 0), top=(1, 1.2), bevel=.010)
    ring(c, 'Fabric', (-.004, 0, 1.302), .092, .026, (0, -10, 0), 28)
    tail = [[(-.115 - .045 * i - .012 * math.sin(i * 1.4 + j), -.035 + j * .030 + .014 * math.sin(i * .9), 1.300 - .062 * i + .010 * math.cos(j * 1.6 + i)) for j in range(4)] for i in range(7)]; sheet(tail, .006, 'Fabric', lambda q: {'chest': 1})
    for s in (1, -1): box(c, 'Armor', (-.205, .080 * s, 1.225), (.020, .034, .250), rot=(0, -26, 0), top=(.7, .4), shift=(-.03, .02 * s), bevel=.005)
    for q, A, F, H, L, S, K in SIDES:
        a, e, w, k, f = V(J[A]), V(J[F]), V(J[H]), V(J[S]), V(J[K]); out = V((-.02, q, 0)).normalized(); d = (e - a).normalized(); g = (w - e).normalized()
        if q > 0: box(A, 'Armor', a + V((-.005, .062 * q, .036)), (.165, .085, .120), rot=(-22 * q, 0, 0), top=(.66, .6), shift=(-.010, -.016 * q), bevel=.018); mark(A, a + V((-.005, .108 * q, .030)), .044, (0, 22, 90), 'bars')
        else:
            for i in range(3): tube(A, 'Trim' if i == 1 else 'Metal', a + d * (.085 + .030 * i), a + d * (.097 + .030 * i), .0545 - .002 * i, .0535 - .002 * i, 20, .002)
        plate(F, 'Armor', e, w, (-.30, .50), .014, .054, out * .062 + V((0, 0, .008)), top=(.6, .4), bevel=.004); tube(F, 'Trim', e + g * .17, e + g * .185, .047, .046, 18, .002); tube(F, 'Dark', e + g * .195, e + g * .225, .049, .046, 18, .003)
        for i in range(2): box('hips', 'Dark' if i else 'Trim', (.055 - .085 * i, .158 * q, .905), (.062, .040, .072), rot=(0, 0, -8 * q), top=(.92, .9), bevel=.008)
        shell(L, 'Trim', V(J[L]), k, (.36, .41), V((1, .35 * q, 0)), ((0, .112, 1), (1, .110, 1)), 120, .003, bevel=0); mark(L, V(J[L]).lerp(k, .56) + V((.1085, .034 * q, 0)), .040, (0, -4, 18 * q), 'frame')
        box(S, 'Armor', k + V((.060, 0, .012)), (.036, .080, .110), rot=(0, -8, 0), top=(.6, .6), bevel=.010)
        rows = [((-.072 - .040 * math.sin(t * math.pi)), k.z - .06 + (f.z + .02 - k.z) * t) for t in [i / 6 for i in range(7)]]
        for (x0, z0), (x1, z1) in zip(rows, rows[1:]): tube(S, 'Armor', (x0, f.y, z0), (x1, f.y, z1), .011, .011, 8)
        box(K, 'Trim', f + V((-.075, 0, -.030)), (.026, .076, .040), rot=(0, 10, 0), bevel=.006); box(K, 'Armor', f + V((.120, 0, -.028)), (.070, .080, .036), rot=(0, 16, 0), top=(.6, .8), bevel=.008)
    return join('Rusher')

def marksman():
    """The watcher: three lenses under a hood, a long coat, a screen on the forearm, spare magazines on one thigh."""
    h = 'head'
    box(h, 'Dark', (.008, 0, 1.428), (.180, .150, .190), top=(.82, .78), shift=(-.012, 0), bevel=.040); box(h, 'Shell', (.082, 0, 1.392), (.060, .118, .090), rot=(0, -8, 0), top=(.95, 1.14), bevel=.014); box(h, 'Armor', (.090, 0, 1.488), (.052, .140, .030), rot=(0, 14, 0), top=(.6, .85), bevel=.008)
    for y, z, R, g in ((.030, 1.450, .030, .020), (-.036, 1.462, .019, .011), (-.034, 1.422, .015, .008)): tube(h, 'Metal', (.085, y, z), (.122, y, z), R, R * .92, 20, .003); tube(h, 'Visor', (.118, y, z), (.1235, y, z), R * .82, R * .82, 20); tube(h, 'Glow', (.1225, y, z), (.1245, y, z), g, g, 18)
    tube(h, 'Dark', (.098, .0, 1.366), (.130, .0, 1.360), .020, .017, 12); box(h, 'Trim', (.111, .040, 1.392), (.006, .008, .046), rot=(0, -8, 0), bevel=0); tube(h, 'Metal', (-.05, -.110, 1.50), (-.09, -.118, 1.66), .005, .002, 8); ball(h, 'Glow', (-.0905, -.118, 1.662), .006)
    cloth(); ball(h, 'Fabric', (-.062, 0, 1.415), .082, (.8, .95, 1.05)); c = 'chest'
    for s in (1, -1): box(c, 'Shell', (.098, .078 * s, 1.180), (.055, .140, .130), rot=(0, -9, 8 * s), top=(.7, .92), shift=(-.010, -.004 * s), bevel=.014)
    box(c, 'Dark', (.118, .0, 1.180), (.030, .040, .150), rot=(0, -9, 0), bevel=.006)  # and a strap across it
    for i in range(6): t = i / 5; box(c, 'Trim' if i % 3 == 1 else 'Dark', (.134 - .012 * abs(t - .5), .130 - .250 * t, 1.262 - .190 * t), (.018, .050, .034), rot=(37, -8, 0), bevel=.005)
    mark(c, (.1235, -.090, 1.205), .036, (0, -9, -8), 'frame'); box(c, 'Shell', (.095, 0, 1.010), (.040, .160, .070), rot=(0, 10, 0), top=(1, 1.2), bevel=.010)
    for q, A, F, H, L, S, K in SIDES:
        a, e, w, k, f = V(J[A]), V(J[F]), V(J[H]), V(J[S]), V(J[K]); out = V((-.02, q, 0)).normalized(); g = (w - e).normalized()
        box(A, 'Fabric', a + V((-.010, .036 * q, .030)), (.170, .110, .130), rot=(-26 * q, 0, 0), top=(.7, .6), shift=(0, -.02 * q), bevel=.034); box(A, 'Trim', a + V((-.010, .074 * q, -.012)), (.120, .012, .012), rot=(-26 * q, 0, 0), bevel=.001)
        if q > 0: plate(F, 'Dark', e, w, (.14, .86), .026, .086, out * .054, bevel=.006); plate(F, 'Visor', e, w, (.22, .78), .006, .066, out * .069, bevel=.001); [plate(F, 'Glow', e, w, (.28 + .09 * i, .32 + .09 * i), .003, (.050, .028, .042, .018, .036)[i], out * .0725, bevel=0) for i in range(5)]
        else:
            plate(L, 'Dark', V(J[L]), k, (.30, .62), .020, .130, V((.012, q * .086, 0)), bevel=.006)
            for i in range(3): plate(L, 'Trim' if i == 0 else 'Metal', V(J[L]), k, (.33, .60), .026, .026, V((-.030 + .042 * i, q * .104, 0)), bevel=.004)
        shell(S, 'Trim', k, f, (.40, .45), V((1, 0, 0)), ((0, .077, 1), (1, .077, 1)), 130, .003, bevel=0); box(S, 'Shell', k + V((.058, 0, .006)), (.040, .086, .100), rot=(0, -6, 0), top=(.7, .7), bevel=.012)
    return join('Marksman')

def sheet(rows, thick, mat, weights):
    """A cloth surface from rows of points, thickened, weighted by a function of the point."""
    me = bpy.data.meshes.new('sheet'); n = len(rows[0]); me.from_pydata([p for r in rows for p in r], [], [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(len(rows) - 1) for j in range(n - 1)]); o = bpy.data.objects.new('sheet', me); bpy.context.collection.objects.link(o); bpy.context.view_layer.objects.active = o; o.select_set(True)
    m = o.modifiers.new('s', 'SUBSURF'); m.levels = 1; bpy.ops.object.modifier_apply(modifier='s'); m = o.modifiers.new('t', 'SOLIDIFY'); m.thickness = thick; m.offset = 0; bpy.ops.object.modifier_apply(modifier='t'); me.materials.append(bpy.data.materials[mat])
    for p in me.polygons: p.use_smooth = True
    for v in me.vertices:
        for b, w in weights(v.co).items(): (o.vertex_groups.get(b) or o.vertex_groups.new(name=b)).add([v.index], w, 'REPLACE')
    parts.append(o); return o
def cloth():
    # hood: arcs over the helmet from front rim to nape, open at the face
    rows = []
    for i in range(7):
        t = i / 6; rows.append([(.082 - t * .205 + (-.035 * abs(math.cos(a)) + .03 * max(0, math.sin(a)) if i == 0 else 0), math.cos(a) * (.101 + .010 * math.sin(t * 3.1)) * (1.12 if math.sin(a) < 0 else 1), 1.435 + math.sin(a) * (.122 if math.sin(a) > 0 else .15) * (1 - .30 * t * t) - t * .012) for a in [math.radians(-52 + k * 284 / 12) for k in range(13)]])
    sheet(rows, .007, 'Fabric', lambda c: {'head': 1} if c.z > 1.36 else {'head': .5, 'chest': .5}); bk = [[(-.125 - .012 * k, math.cos(a) * .101 * (1 - .25 * k), 1.435 + math.sin(a) * .098 * (1 - .28 * k)) for a in [math.radians(-52 + j * 284 / 12) for j in range(13)]] for k in range(4)]; sheet(bk, .007, 'Fabric', lambda c: {'head': 1} if c.z > 1.36 else {'head': .5, 'chest': .5})
    ring('chest', 'Fabric', (-.015, 0, 1.300), .108, .026, (0, -8, 0), 28)
    # cloak: from the shoulders to the calves, folded, longer on the left
    rows = []
    for i in range(9):
        t = i / 8; w = .20 + .10 * t; rows.append([(-.165 - .075 * math.sin(t * 2.2) - .018 * math.cos(j * 1.75) * (.25 + t), (j / 12 * 2 - 1) * w, 1.285 - t * (.86 + .10 * (j / 12)) - .03 * (j % 2) * (t > .95)) for j in range(13)])
    sheet(rows, .008, 'Fabric', lambda c: {'chest': 1} if c.z > .98 else {'chest': max(0, (c.z - .55) / .43), 'hips': 1 - max(0, (c.z - .55) / .43)})

# ------------------------------------------------------------------ first-person arms, in the gun's space (centimetres / 100), Y mirrored
def finger(root, dirs, lens, r, mat='Dark'):
    p = V(root)
    for i, (d, l) in enumerate(zip(dirs, lens)):
        q = p + V(d).normalized() * l; tube(None, mat, p, q, r * (1 - .08 * i), r * (.92 - .08 * i), 10); ball(None, mat, q, r * (.93 - .08 * i)); p = q
        if i == 0: pass
def forearm(w, e, up):
    w, e, up = V(w), V(e), V(up); d = (e - w).normalized(); tube(None, 'Cloth', w + d * .02, e, .033, .054, 20); tube(None, 'Metal', w + d * .012, w + d * .034, .036, .038, 20, .003); tube(None, 'Dark', w + d * .05, w + d * .075, .0415, .043, 20, .003)
    plate(None, 'Shell', w, e, (.22, .92), .022, .070, up * .040, top=(1.15, 1.25), bevel=.007); plate(None, 'Armor', w, e, (.30, .74), .016, .036, up * .053, bevel=.004); plate(None, 'Glow', w, e, (.36, .52), .004, .005, up * .0625, bevel=0)
    s = d.cross(up).normalized()
    for k in (1, -1): plate(None, 'Shell', w, e, (.30, .86), .014, .042, up * .012 + s * .044 * k, bevel=.005); plate(None, 'Metal', w, e, (.1, .95), .008, .012, up * .028 + s * .040 * k, bevel=.002)
def arms():
    wipe()
    # right hand round a pistol grip that stands at the origin, leaning back. Palm behind and on the right (-Y).
    box(None, 'Dark', (-.030, -.016, -.004), (.034, .046, .082), rot=(0, 16, 24), top=(.95, 1.0), bevel=.012); box(None, 'Armor', (-.044, -.026, .004), (.016, .042, .058), rot=(0, 16, 34), top=(.9, .8), bevel=.005)
    for i, z in enumerate((.026, .005, -.016, -.036)):
        x = -.006 + .007 * i * -1; r = .0098 - .0005 * i
        if i == 0: finger((x - .002, -.032, z + .004), [(1, -.05, .10), (1, .30, 0), (.5, .9, 0)], (.036, .026, .018), r)
        else: finger((x - .006, -.030, z), [(1, -.10, -.1), (.35, 1, 0), (-.7, .7, 0)], (.036, .034, .020), r)
        box(None, 'Armor', (x + .008, -.0425, z + .002), (.026, .006, .014), rot=(0, 6, 0), bevel=.002)
    finger((-.030, .012, .030), [(.7, .5, .35), (1, .15, .1)], (.030, .026), .0108); forearm((-.045, -.022, -.020), (-.30, -.10, -.15), (-.25, -.25, 1)); join('HandR')
    # left hand under a handguard whose lowest edge is the origin. Thumb on the left (+Y), fingers up the right side.
    box(None, 'Dark', (-.012, .006, -.018), (.088, .068, .028), rot=(-10, 0, 8), bevel=.011); box(None, 'Armor', (-.014, .012, -.034), (.060, .050, .012), rot=(-10, 0, 8), bevel=.004)
    for i, x in enumerate((.034, .013, -.008, -.028)): r = .0098 - .0005 * i; finger((x, -.022, -.018), [(.08, -1, .25), (.05, -.25, 1), (.0, .45, 1)], (.018, .030, .018), r); box(None, 'Armor', (x, -.036, -.022), (.014, .020, .006), rot=(-28, 0, 0), bevel=.002)
    finger((-.012, .034, -.014), [(.35, .45, 1), (.6, -.05, 1)], (.028, .024), .0108); forearm((-.055, .024, -.032), (-.27, .13, -.17), (-.2, .45, 1)); join('HandL'); export('Arms.glb')

# ------------------------------------------------------------------ scenery and loose props
def scenery():
    wipe()
    # gunship hanging over the yard, 26 m
    box(None, 'Dark', (0, 0, 0), (15, 4.2, 3.2), top=(.86, .7), bevel=.5); box(None, 'Armor', (1.5, 0, .5), (13, 4.6, 1.5), top=(.8, .72), bevel=.3); box(None, 'Armor', (9.2, 0, -.15), (6, 3.2, 2.2), top=(.45, .5), shift=(-1.2, 0), bevel=.3); box(None, 'Glow', (10.4, 0, .25), (2.4, 2.35, .22), rot=(0, 20, 0), bevel=0); box(None, 'Armor', (-8, 0, 1.8), (5, .5, 3.6), top=(.45, .7), shift=(-1.6, 0), bevel=.12)
    for s in (1, -1):
        box(None, 'Armor', (-1.5, 4.4 * s, .7), (5.5, 5.4, .55), rot=(-7 * s, 0, 0), top=(.75, 1), shift=(-.6, 0), bevel=.15); tube(None, 'Dark', (2.6, 7.4 * s, .3), (-4.4, 7.4 * s, .3), 1.45, 1.2, 20, .15); tube(None, 'Metal', (2.75, 7.4 * s, .3), (2.2, 7.4 * s, .3), 1.62, 1.62, 20, .1); tube(None, 'Glow', (-4.3, 7.4 * s, .3), (-4.5, 7.4 * s, .3), 1.0, 1.0, 20); box(None, 'Armor', (-.6, 7.4 * s, 1.6), (4.2, 1.5, .5), top=(.7, .7), bevel=.12); tube(None, 'Metal', (3, 1.4 * s, -1.6), (8.4, 1.4 * s, -1.7), .14, .11, 10); box(None, 'Dark', (2.6, 1.4 * s, -1.6), (2, .7, .7), bevel=.1); box(None, 'Glow', (0, 2.24 * s, .3), (5, .06, .10), bevel=0)
    join('Ship')
    # shipyard crane, 60 m tall
    for y in (-9, 9):
        for x in (-6, 6): tube(None, 'Armor', (x, y, 0), (x * .55, y * .8, 44), 1.3, .9, 8)
        for z in range(4, 42, 9): tube(None, 'Dark', (-6 + z * .06, y * (1 - z * .0045), z), (6 - (z + 9) * .06, y * (1 - (z + 9) * .0045), z + 9), .4, .4, 6)
    box(None, 'Armor', (6, 0, 46), (74, 11, 4), bevel=.4); box(None, 'Dark', (6, 0, 49), (66, 5, 2.4), bevel=.3); box(None, 'Armor', (-24, 0, 42), (12, 13, 7), bevel=.6); box(None, 'Glow', (30, 0, 43.8), (18, .5, .3), bevel=0)
    for y in (-3, 3): tube(None, 'Metal', (32, y, 44), (32, y * .5, 21), .16, .16, 6)
    box(None, 'Dark', (32, 0, 19), (13, 5, 4.5), bevel=.3); box(None, 'Glow', (32, 0, 16.7), (10, .4, .2), bevel=0); join('Crane')
    # split spire with a ring round it, 150 m: the landmark
    for s in (1, -1): box(None, 'Stone', (0, 7.5 * s, 65), (17, 11, 130), top=(.42, .35), shift=(0, -2.2 * s), bevel=1.0); box(None, 'Dark', (0, 13.2 * s, 42), (9, 2.4, 84), top=(.5, .8), shift=(0, -2 * s), bevel=.4); box(None, 'Glow', (8.0, 6.6 * s, 52), (.5, .7, 78), rot=(0, -2.1, 0), bevel=0)
    box(None, 'Glow', (0, 0, 62), (3.5, 2.2, 108), top=(.5, .6), bevel=0); box(None, 'Stone', (0, 0, 6), (34, 40, 14), top=(.7, .7), bevel=1); ring(None, 'Dark', (0, 0, 96), 25, 1.9, (12, 8, 0)); ring(None, 'Glow', (0, 0, 96), 25, .55, (12, 8, 0)); ring(None, 'Dark', (0, 0, 114), 16, 1.1, (-9, 14, 0)); join('Spire')
    # wall kit
    box(None, 'Dark', (.10, 0, 0), (.20, 1.8, 1.1), top=(.7, 1), bevel=.04); box(None, 'Armor', (.13, 0, .62), (.28, 2.0, .16), bevel=.03); box(None, 'Armor', (.13, 0, -.62), (.28, 2.0, .16), bevel=.03)
    for i in range(6): box(None, 'Metal', (.20, 0, -.42 + i * .17), (.10, 1.6, .035), rot=(0, 32, 0), bevel=.006)
    join('Vent')
    for i, y in enumerate((-.32, 0, .30)): tube(None, ('Metal', 'Armor', 'Dark')[i], (.18, y, -4), (.18, y, 4), (.10, .14, .08)[i], None, 14)
    for z in (-3, -.9, 1.3, 3.3): box(None, 'Dark', (.16, 0, z), (.36, 1.0, .16), bevel=.03)
    box(None, 'Armor', (.22, .02, .2), (.44, .8, .55), bevel=.06); box(None, 'Glow', (.445, .02, .32), (.02, .5, .05), bevel=0); join('Pipes')
    box(None, 'Dark', (.3, 0, 0), (.6, .22, .16), bevel=.03); box(None, 'Armor', (.62, 0, -.02), (.34, 1.5, .20), top=(.7, .94), bevel=.03); box(None, 'Glow', (.62, 0, -.13), (.22, 1.34, .03), bevel=0); join('Lamp')
    # loose props that physics can throw around
    tube(None, 'Armor', (0, 0, -.24), (0, 0, .24), .17, .17, 18, .03); tube(None, 'Dark', (0, 0, .23), (0, 0, .31), .11, .08, 14, .01); tube(None, 'Metal', (0, 0, -.31), (0, 0, -.23), .15, .15, 18, .01); tube(None, 'Glow', (0, 0, .055), (0, 0, .085), .173, .173, 18); tube(None, 'Dark', (0, 0, -.05), (0, 0, .02), .175, .175, 18); join('Canister')
    box(None, 'Dark', (0, 0, 0), (.62, .46, .36), bevel=.04)
    for s in (1, -1): box(None, 'Armor', (.22 * s, 0, 0), (.09, .49, .39), bevel=.015); box(None, 'Metal', (0, .235 * s, .03), (.16, .02, .04), bevel=.005)
    box(None, 'Glow', (0, .234, -.08), (.22, .008, .02), bevel=0); box(None, 'Glow', (0, -.234, -.08), (.22, .008, .02), bevel=0); join('Case')
    export('Scenery.glb')
trooper(); arms(); scenery()
