"""Brings new or changed kit pieces and pictures into Unreal: Tools\\frames kit. AK_ONLY: which names, all that contain one of them; empty means everything."""
import os, unreal
os.environ.update(AK_PART='meshes textures', AK_MASTERS='1'); os.environ.setdefault('AK_ONLY', '')
kit = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'ArtSource', 'ArenaKit')
for name in ('import_kit.py', 'build_materials.py'): exec(compile(open(os.path.join(kit, name), encoding='utf-8').read(), name, 'exec'), {'__name__': '__main__', '__file__': os.path.join(kit, name)})
EAL = unreal.EditorAssetLibrary; missing = [p for p in ['Meshes/Backdrop/SM_AK_Mega_A', 'Materials/Signage/MI_AK_Neo_Orbit', 'Materials/Backdrop/MI_AK_NightSky', 'Meshes/Garrison/SM_AK_Mil_Drone', 'Materials/Metal/MI_AK_Trim_Ink', 'Meshes/Backdrop/SM_AK_FarCity'] if not EAL.does_asset_exist('/Game/ArenaKit/' + p)]
print('all pieces and pictures are in the project' if not missing else 'MISSING: ' + ', '.join(missing))
