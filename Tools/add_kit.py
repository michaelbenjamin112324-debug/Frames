"""Brings new or changed kit pieces and pictures into Unreal: Tools\\frames kit. AK_ONLY: which names, all that contain one of them."""
import os, unreal
os.environ.update(AK_PART='meshes textures', AK_MASTERS='1'); os.environ.setdefault('AK_ONLY', 'Mil,NightSky,Holo,Steam')
kit = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'ArtSource', 'ArenaKit')
for name in ('import_kit.py', 'build_materials.py'): exec(compile(open(os.path.join(kit, name), encoding='utf-8').read(), name, 'exec'), {'__name__': '__main__', '__file__': os.path.join(kit, name)})
EAL = unreal.EditorAssetLibrary; missing = [p for p in ['Meshes/Backdrop/SM_AK_Mega_A', 'Materials/Signage/MI_AK_Neo_Orbit', 'Materials/Backdrop/MI_AK_NightSky', 'Meshes/Garrison/SM_AK_Mil_Drone'] if not EAL.does_asset_exist('/Game/ArenaKit/' + p)]
found = [p for p in EAL.list_assets('/Game/ArenaKit', True, False) if any(o in p for o in ('Mega_', 'Billboard', 'Rail_', 'RailPylon', 'Train_1800', 'Flyer', 'Mil', 'NightSky', 'Holo', 'Steam'))]
print('new pieces and signs in the project: %d' % len(found)); print('\n'.join(sorted(p.split('/')[-1].split('.')[0] for p in found)))
