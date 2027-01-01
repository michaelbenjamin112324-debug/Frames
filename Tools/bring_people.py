"""Epic's own people, Manny and Quinn, for Blender: Tools\\frames people. They come with Unreal (Templates/TemplateResources/High/Characters) and may be
used in Unreal projects, but not put online: .gitignore keeps them and everything made from them at home. frames.ps1 has copied them to /Game/Characters."""
import os, unreal
EAL = unreal.EditorAssetLibrary; BASE = '/Game/Characters/Mannequins/'; OUT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'ArtSource', 'Humans', 'Epic'); os.makedirs(OUT, exist_ok=True)
def out(path, name):
    a = unreal.load_asset(BASE + path)
    if not a: print('MISSING ' + path); return
    o = unreal.FbxExportOption(); o.set_editor_property('ascii', False); o.set_editor_property('collision', False); o.set_editor_property('level_of_detail', False); o.set_editor_property('vertex_color', False)
    t = unreal.AssetExportTask(); t.object = a; t.filename = os.path.join(OUT, name + '.fbx'); t.automated = True; t.prompt = False; t.replace_identical = True; t.options = o
    t.exporter = unreal.SkeletalMeshExporterFBX() if isinstance(a, unreal.SkeletalMesh) else unreal.AnimSequenceExporterFBX(); ok = unreal.Exporter.run_asset_export_task(t); print(name, ok, type(a).__name__, '%.1f KB' % (os.path.getsize(t.filename) / 1024) if os.path.exists(t.filename) else 'no file')
out('Meshes/SKM_Manny_Simple', 'Manny'); out('Meshes/SKM_Quinn_Simple', 'Quinn'); out('Anims/Rifle/MF_Rifle_Idle_ADS', 'RifleIdle'); out('Anims/Rifle/Jog/MF_Rifle_Jog_Fwd', 'RifleJog')
for p in EAL.list_assets(BASE + 'Anims/Rifle', True, False):
    a = unreal.load_asset(p.split('.')[0])
    if isinstance(a, unreal.AnimSequence): print(p.split('/')[-1].split('.')[0], 'seconds %.3f' % a.get_play_length(), 'frames', unreal.AnimationLibrary.get_num_frames(a), 'additive', a.get_editor_property('additive_anim_type'), 'root motion', a.get_editor_property('enable_root_motion'))
print('classes', [c for c in dir(unreal) if 'Dataflow' in c and ('Subsystem' in c or 'Library' in c or 'Toolset' in c)], [c for c in dir(unreal) if c.startswith('ChaosCloth')][:30])
