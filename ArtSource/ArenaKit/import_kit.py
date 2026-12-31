"""Imports the arena kit into /Game/ArenaKit. Set AK_PART to meshes, textures or sounds (or nothing for all).
UnrealEditor-Cmd Frames.uproject -run=pythonscript -script="<this file>"
Existing assets are replaced only inside /Game/ArenaKit."""
import json, os, time
import unreal
ROOT = '/Game/ArenaKit'
SRC = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'ArtSource', 'ArenaKit')
EAL = unreal.EditorAssetLibrary
part = os.environ.get('AK_PART', 'meshes textures sounds')
only = os.environ.get('AK_ONLY', '')
unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')

def task(path, dest, name, options=None):
    t = unreal.AssetImportTask()
    for k, v in dict(filename=path, destination_path=dest, destination_name=name, automated=True, replace_existing=True, save=False).items(): t.set_editor_property(k, v)
    if options: t.set_editor_property('options', options)
    return t

SMS = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem); LODS = []
def slim(m):
    """Compact vertices (8 bit normals, 16 bit texture places) and simpler copies for far away: half the triangles below a quarter of the screen, a sixth below a twelfth."""
    b = SMS.get_lod_build_settings(m, 0)
    for k, v in dict(use_high_precision_tangent_basis=False, use_full_precision_u_vs=False, use_backwards_compatible_f16_trunc_u_vs=False, remove_degenerates=True, generate_lightmap_u_vs=False).items():
        try: b.set_editor_property(k, v)
        except Exception as e: LODS.append(str(e)[:80])
    SMS.set_lod_build_settings(m, 0, b)
    if m.get_num_triangles(0) < 120: return
    o = unreal.StaticMeshReductionOptions(); o.set_editor_property('auto_compute_lod_screen_size', False); o.set_editor_property('reduction_settings', [unreal.StaticMeshReductionSettings(percent_triangles=p, screen_size=z) for p, z in ((1.0, 1.0), (.5, .25), (.16, .08))]); SMS.set_lods(m, o); LODS.append(m.get_num_lods())

def group(n):
    for key, folder in (('StreetLamp', 'Props'), ('Barricade', 'Cover'), ('ShackRow', 'Cover'), ('CarWreck', 'Cover'), ('Skyline', 'Backdrop'), ('Mega', 'Backdrop'), ('Billboard', 'Backdrop'), ('Rail_1600', 'Backdrop'), ('RailPylon', 'Backdrop'), ('Train_1800', 'Backdrop'), ('Flyer', 'Backdrop'), ('Mil_', 'Garrison'), ('FarCity', 'Backdrop'), ('Shrub', 'Foliage'), ('Grass', 'Foliage'), ('Tree', 'Foliage'), ('Ivy', 'Foliage'), ('Sign', 'Signage'), ('Screen', 'Signage'), ('Banner', 'Signage'),
                        ('Floor_', 'Floors'), ('Catwalk', 'Floors'), ('Block', 'Floors'), ('Ramp', 'Ramps'), ('Stairs', 'Ramps'), ('CoverWall', 'Cover'), ('Barrier', 'Cover'), ('Case', 'Cover'), ('Container', 'Cover'), ('Inflatable', 'Cover'), ('Planter', 'Cover'), ('CRT', 'Cover'), ('Server', 'Cover'),
                        ('Wall', 'Walls'), ('Pillar', 'Walls'), ('Parapet', 'Walls'), ('Railing', 'Walls'), ('BoardLegs', 'Walls')):
        if key in n: return folder
    return 'Props'

if 'meshes' in part:
    info = json.load(open(SRC + '/Meshes/kit.json')); names = [n for n in info if any(o in n for o in only.split(','))]
    o = unreal.FbxImportUI()
    for k, v in dict(import_mesh=True, import_as_skeletal=False, import_materials=False, import_textures=False, import_animations=False, mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH, automated_import_should_detect_type=False).items(): o.set_editor_property(k, v)
    s = o.get_editor_property('static_mesh_import_data')
    for k, v in dict(convert_scene=True, convert_scene_unit=True, force_front_x_axis=False, combine_meshes=True, auto_generate_collision=False, one_convex_hull_per_ucx=True, generate_lightmap_u_vs=False, build_nanite=False, vertex_color_import_option=unreal.VertexColorImportOption.REPLACE, normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        try: s.set_editor_property(k, v)
        except Exception as e: unreal.log_warning('AK option %s: %s' % (k, e))
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task('%s/Meshes/%s.fbx' % (SRC, n), '%s/Meshes/%s' % (ROOT, group(n)), n, o) for n in names])
    bad = 0
    for n in names:
        path = '%s/Meshes/%s/%s' % (ROOT, group(n), n); m = unreal.load_asset(path); w = info[n]
        if not m: unreal.log_error('AKCHECK missing ' + path); bad += 1; continue
        b = m.get_bounding_box(); size = [b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z]; want = [y - x for x, y in zip(w['min'], w['max'])]
        g = m.get_editor_property('body_setup').get_editor_property('agg_geom'); hulls = sum(len(g.get_editor_property(k)) for k in ('convex_elems', 'box_elems', 'sphere_elems', 'sphyl_elems')); slots = [str(x.get_editor_property('material_slot_name')) for x in m.get_editor_property('static_materials')]
        ok = all(abs(x - y) < 1 for x, y in zip(size, want)) and hulls == w['hulls'] and slots == w['slots'] and abs(b.min.z - w['min'][2]) < 1
        if not ok: bad += 1
        if not ok or only: unreal.log('AKCHECK %s %s size %s want %s hulls %s/%s slots %s/%s vc %s' % ('ok' if ok else 'BAD', n, [round(x) for x in size], [round(x) for x in want], hulls, w['hulls'], slots, w['slots'], '?'))
        slim(m); EAL.save_asset(path, False)
    unreal.log('AKCHECK meshes %d bad %d' % (len(names), bad)); print('meshes %d, bad %d, with simpler copies %d' % (len(names), bad, sum(x == 3 for x in LODS)), sorted({x for x in LODS if isinstance(x, str)}))

if 'textures' in part:
    unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.HDR 0')  # the old importer makes a cube out of a panorama
    for n in [f[:-4] for f in os.listdir(SRC + '/Textures') if f.endswith('.hdr') and any(o in f for o in only.split(','))]:
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task('%s/Textures/%s.hdr' % (SRC, n), ROOT + '/Textures/Backdrop', n)]); t = unreal.load_asset(ROOT + '/Textures/Backdrop/' + n)
        print('%s is a %s' % (n, type(t).__name__)); EAL.save_asset(ROOT + '/Textures/Backdrop/' + n, False)
    fs = sorted(f[:-4] for f in os.listdir(SRC + '/Textures') if f.endswith('.png') and any(o in f for o in only.split(',')))
    def folder(n): return ROOT + '/Textures/' + ('Surfaces' if n.endswith(('_BC', '_N', '_ORM', '_Masks', '_Masks2')) else 'Graffiti' if '_Graf_' in n or '_Mark_' in n else 'Stencils' if '_Sten_' in n else 'Foliage' if '_Leaf_' in n else 'Backdrop' if 'Facade' in n or 'Imposters' in n else 'Signage')
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task('%s/Textures/%s.png' % (SRC, n), folder(n), n) for n in fs]); bad = 0
    C = unreal.TextureCompressionSettings
    for n in fs:
        t = unreal.load_asset(folder(n) + '/' + n)
        if not t: unreal.log_error('AKCHECK missing ' + n); bad += 1; continue
        if n.endswith('_N'): t.set_editor_property('srgb', False); t.set_editor_property('compression_settings', C.TC_NORMALMAP); t.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
        elif n.endswith(('_ORM', '_Masks', '_Masks2')): t.set_editor_property('srgb', False); t.set_editor_property('compression_settings', C.TC_MASKS)
        elif '_Leaf_' in n: t.set_editor_property('do_scale_mips_for_alpha_coverage', True); t.set_editor_property('alpha_coverage_thresholds', unreal.Vector4(0, 0, 0, .4))
        EAL.save_asset(folder(n) + '/' + n, False)
    unreal.log('AKCHECK textures %d bad %d' % (len(fs), bad))

if 'sounds' in part:
    fs = sorted(f[:-4] for f in os.listdir(SRC + '/Sounds') if f.endswith('.wav')); unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task('%s/Sounds/%s.wav' % (SRC, n), ROOT + '/Sounds', 'S_' + n) for n in fs])
    for n in fs: EAL.save_asset(ROOT + '/Sounds/S_' + n, False)
    unreal.log('AKCHECK sounds %d bad %d' % (len(fs), sum(unreal.load_asset(ROOT + '/Sounds/S_' + n) is None for n in fs)))
