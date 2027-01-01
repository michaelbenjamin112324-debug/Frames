"""The cloth of the long coat: builds the node graph (Dataflow) of /Game/Cloth/CA_CoatSkirt and runs it. Tools\\frames cloth, after look.
Open CA_CoatSkirt in the editor to see the nodes and change them; this script builds them anew, so keep changes here.
Mesh in > skin of the soldier > which corners the belt holds > how far the rest may swing > how it bends, falls and brakes > his legs push it > asset."""
import os, unreal
EAL = unreal.EditorAssetLibrary; HOME = '/Game/Cloth'; LOOK = '/Game/Look'; NAME = HOME + '/CA_CoatSkirt'; BELT = 96.0                     # cm above the ground: what lies higher is held
sub = unreal.get_editor_subsystem(unreal.DataflowScriptingSubsystem) or unreal.get_engine_subsystem(unreal.DataflowScriptingSubsystem)
source = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'ArtSource', 'Humans', 'SM_CoatSkirt.fbx')
if EAL.does_directory_exist(HOME): EAL.delete_directory(HOME)
t = unreal.AssetImportTask(); o = unreal.FbxImportUI()
for k, v in (('import_mesh', True), ('import_as_skeletal', False), ('import_materials', False), ('import_textures', False), ('automated_import_should_detect_type', False), ('mesh_type_to_import', unreal.FBXImportType.FBXIT_STATIC_MESH)): o.set_editor_property(k, v)
for k, v in (('filename', source), ('destination_path', HOME), ('automated', True), ('replace_existing', True), ('save', True), ('options', o)): t.set_editor_property(k, v)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); cut = unreal.load_asset(HOME + '/SM_CoatSkirt'); cut.set_material(0, unreal.load_asset(LOOK + '/M_Man')); EAL.save_loaded_asset(cut)
print('cut', cut.get_num_triangles(0), 'triangles', cut.get_bounding_box())
coat = unreal.load_asset(LOOK + '/SK_Coat'); body = coat.get_editor_property('physics_asset')
if not body: body = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).create_physics_asset(coat); coat = unreal.load_asset(LOOK + '/SK_Coat'); body = body if isinstance(body, unreal.PhysicsAsset) else coat.get_editor_property('physics_asset')
print('legs', body); body and EAL.save_loaded_asset(body); EAL.save_loaded_asset(coat)
asset = sub.create_asset_with_dataflow(unreal.ChaosClothAsset, NAME, ''); flow = sub.get_dataflow_from_asset(asset); 
at = [0]
def node(kind, name, **what):
    at[0] += 320; sub.add_node(flow, '', kind, name, unreal.Vector2D(at[0], 0))
    if what:
        done = {str(q.get_editor_property('name')): str(q.get_editor_property('value')) for q in sub.set_node_properties(flow, name, {k: str(v) for k, v in what.items()}).get_editor_property('properties')}; print(name, {k: done.get(k, '?')[:90] for k in what})
    return name
def link(a, b): sub.add_link(flow, a, b)
chain = [node('FChaosClothAssetStaticMeshImportNode_v2', 'Cut', StaticMesh=cut.get_path_name(), UVChannel=-1),
         node('FChaosClothAssetTransferSkinWeightsNode', 'Worn', SkeletalMesh=LOOK + '/SK_CoatSkirt.SK_CoatSkirt', TransferMethod='ClosestPointOnSurface', RenderMeshSourceType='SkeletalMesh'),
         node('FChaosClothAssetSelectionNode_v2', 'Belt', OutputName='(StringValue="Belt")', Group='(Name="SimVertices3D")', Indices='(0)'),
         node('FChaosClothAssetSelectionToWeightMapNode', 'Loose', WeightMapName='MaxDistance', UnselectedValue=1.0, SelectedValue=0.0),
         node('FChaosClothAssetSimulationDefaultConfigNode', 'Cloth'),
         node('FChaosClothAssetSimulationMaxDistanceConfigNode', 'Swing', MaxDistance='(bIsAnimatable=False,Low=0.0,High=26.0,WeightMap="MaxDistance")'),
         node('FChaosClothAssetSetPhysicsAssetNode', 'Legs', PhysicsAsset=body.get_path_name() if body else 'None')]
for a, b in zip(chain, chain[1:]): link(a + '.Collection', b + '.Collection')
link('Belt.OutputName.StringValue', 'Loose.SelectionName')
end = node('FChaosClothAssetTerminalNode_v2', 'Done'); link('Legs.Collection', end + '.CollectionLods[0]'); sub.set_dataflow_terminal(asset, end)
lib = unreal.DataflowBlueprintLibrary; print('can', [n for n in dir(lib) if not n.startswith('_') and ('evalu' in n or 'regen' in n)], [n for n in dir(unreal.DataflowEditorBlueprintLibrary) if not n.startswith('_') and n not in dir(unreal.Object)])
lib.evaluate_terminal_node_by_name(flow, end, asset)            # runs the graph into the asset
held = unreal.BLClothTools.corners_above(asset, BELT); print('held by the belt', len(held), list(held)[:60]); sub.set_node_properties(flow, 'Belt', {'Indices': '(' + ','.join(map(str, held)) + ')'}); lib.evaluate_terminal_node_by_name(flow, end, asset)   # now that the corners have numbers
try: print('ran', lib.regenerate_asset_from_dataflow(asset))
except Exception as e: print('no second run', str(e)[:200])
EAL.save_loaded_asset(asset); print('asset', [n for n in dir(asset) if not n.startswith('_') and n not in dir(unreal.Object)])
for n in ('has_valid_cloth_simulation_models', 'get_num_cloth_simulation_models', 'get_bounds', 'get_imported_bounds', 'get_skeleton', 'get_physics_asset'):
    if hasattr(asset, n): print(n, getattr(asset, n)())
print('size', os.path.getsize(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Cloth', 'CA_CoatSkirt.uasset')) // 1024, 'KB')
