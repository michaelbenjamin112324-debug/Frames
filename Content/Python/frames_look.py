"""Imports the textures, models and sounds in ArtSource and builds the materials in /Game/Look.

To rebuild after changing ArtSource/surface.hlsl or a texture: delete the Look folder in the
Content Browser and reopen the project, or run  import frames_look; frames_look.build(True)
in the Python console.
"""
import os
import unreal

LOOK = "/Game/Look"
SETS = ("Concrete", "Panel", "Steel")
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary


def _source(name):
    return os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "ArtSource", name)


def _import_textures(force):
    tasks = []
    for surface in SETS:
        for channel in "CM":
            name = "T_{}_{}".format(surface, channel)
            if EAL.does_asset_exist("{}/{}".format(LOOK, name)) and not force:
                continue
            task = unreal.AssetImportTask()
            task.set_editor_property("filename", _source(name + ".png"))
            task.set_editor_property("destination_path", LOOK)
            task.set_editor_property("destination_name", name)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", True)
            task.set_editor_property("save", False)
            tasks.append(task)
    if tasks:
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for surface in SETS:
        for channel in "CM":
            path = "{}/T_{}_{}".format(LOOK, surface, channel)
            texture = unreal.load_asset(path)
            if not texture:
                raise RuntimeError("could not import " + path)
            # Both maps are data, not pictures: no sRGB.
            texture.set_editor_property("srgb", False)
            texture.set_editor_property("compression_settings",
                unreal.TextureCompressionSettings.TC_MASKS if channel == "M" else unreal.TextureCompressionSettings.TC_DEFAULT)
            EAL.save_asset(path, False)


def _slim(mesh):
    """Compact vertices, and simpler copies for far away: 45 % of the triangles below a fifth of the screen, 12 % below a sixteenth."""
    tools = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    settings = tools.get_lod_build_settings(mesh, 0)
    settings.set_editor_property("use_high_precision_tangent_basis", False)
    settings.set_editor_property("use_full_precision_u_vs", False)
    tools.set_lod_build_settings(mesh, 0, settings)
    if mesh.get_num_triangles(0) < 200:
        return
    options = unreal.StaticMeshReductionOptions()
    options.set_editor_property("auto_compute_lod_screen_size", False)
    options.set_editor_property("reduction_settings", [
        unreal.StaticMeshReductionSettings(percent_triangles=share, screen_size=size) for share, size in ((1.0, 1.0), (0.45, 0.20), (0.12, 0.06))])
    tools.set_lods(mesh, options)


def _own_materials(mesh, name):
    """The game paints models by the names of their slots. The materials that came along in the file are dropped."""
    paint = unreal.load_asset("{}/{}".format(LOOK, "M_Gun" if os.path.exists(_source("Guns/" + name + ".glb")) else "M_Armor"))
    for index in range(len(mesh.get_editor_property("static_materials"))):
        mesh.set_material(index, paint)


def _import_file(name, source, kind):
    """Each file holds one asset. Unreal versions name and place it differently, so it is looked up and moved."""
    final = "{}/{}".format(LOOK, name)
    folder = "{}/Import/{}".format(LOOK, name)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", source)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    found = [path.split(".")[0] for path in EAL.list_assets(folder, True, False)]
    right = [path for path in found if isinstance(unreal.load_asset(path), kind)]
    if not right:
        raise RuntimeError("nothing usable in the import")
    if EAL.does_asset_exist(final):
        EAL.delete_asset(final)
    if not EAL.rename_asset(right[0], final):
        raise RuntimeError("could not move it to " + final)
    if kind is unreal.StaticMesh:
        _slim(unreal.load_asset(final))
        _own_materials(unreal.load_asset(final), name)
    EAL.save_asset(final, False)
    EAL.delete_directory(folder)


def _files(folder, ending):
    return sorted(name[:-len(ending)] for name in os.listdir(_source(folder)) if name.endswith(ending))


def _wanted():
    """Asset name, source file, type"""
    models = [(name, "Guns/" + name + ".glb", unreal.StaticMesh) for name in _files("Guns", ".glb")]
    models += [(name, "Models/" + name + ".glb", unreal.StaticMesh) for name in _files("Models", ".glb") if name not in _files("Guns", ".glb")]  # the newer hands come with the guns
    models += [(name, "Paint/" + name + ".png", unreal.Texture2D) for name in _files("Paint", ".png")]
    return models + [("S_" + name, "Sound/" + name + ".wav", unreal.SoundWave) for name in _files("Sound", ".wav")]


def _import_all(force):
    missing = [item for item in _wanted() if force or not EAL.does_asset_exist("{}/{}".format(LOOK, item[0]))]
    with unreal.ScopedSlowTask(len(missing), "Frames: importing models and sounds") as progress:
        progress.make_dialog(True)
        for name, source, kind in missing:
            progress.enter_progress_frame(1, name)
            try:
                _import_file(name, _source(source), kind)
            except Exception as error:  # the game goes on without this one
                unreal.log_error("Frames look: {}: {}".format(name, error))


# What changed since an older build, so it is made again once. The number is kept in Saved/frames_look.txt.
STAMP = 35
CHANGED = ("M_Ink", "M_Style")  # every name that begins like this
GONE = ("S_Music_Pads", "S_Music_Pulse", "S_Music_Arp", "S_Music_Drums", "S_Music_Horn")  # the game has no music any more


def _stamp_file():
    return os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "frames_look.txt")


def _drop_outdated():
    try:
        with open(_stamp_file()) as handle:
            old = int(handle.read().strip() or 0)
    except (OSError, ValueError):
        old = 0
    if old >= STAMP:
        return
    for name in GONE:  # the source goes too, or it would be imported again
        source = _source("Sound/" + name[2:] + ".wav")
        if os.path.exists(source):
            os.remove(source)
    made = [name for name, _maker in MATERIALS + PAINT] + [item[0] for item in _wanted()] + [name + end for name in ("SK_Plated", "SK_Runner", "SK_Coat", "SK_CoatSkirt") for end in ("", "_Skeleton")] + ["T_{}_{}".format(name, channel) for name in MEN + GUNS for channel in "CMN"]
    for name in [name for name in made if name.startswith(CHANGED)] + list(GONE):
        path = "{}/{}".format(LOOK, name)
        if EAL.does_asset_exist(path):
            EAL.delete_asset(path)
    if EAL.does_directory_exist(LOOK + "/Import"):  # leftovers of older imports: the finished game could not be packed with them
        for name, _file, kind in _wanted():
            path = "{}/{}".format(LOOK, name)
            if kind is unreal.StaticMesh and EAL.does_asset_exist(path):
                _own_materials(unreal.load_asset(path), name)
                EAL.save_asset(path, False)
        EAL.delete_directory(LOOK + "/Import")
    with open(_stamp_file(), "w") as handle:
        handle.write(str(STAMP))


def _new_material(name):
    path = "{}/{}".format(LOOK, name)
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, LOOK, unreal.Material, unreal.MaterialFactoryNew())


def _vector(material, name, value, y):
    node = MEL.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -900, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", unreal.LinearColor(*value))
    return node


def _scalar(material, name, value, y):
    node = MEL.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -900, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", value)
    return node


def _texture(material, name, asset, sampler, y):
    node = MEL.create_material_expression(material, unreal.MaterialExpressionTextureObjectParameter, -900, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("texture", unreal.load_asset("{}/{}".format(LOOK, asset)))
    node.set_editor_property("sampler_type", sampler)
    return node


def _connect(a, output, b, socket):
    if not MEL.connect_material_expressions(a, output, b, socket):
        raise RuntimeError("could not connect " + socket)


def _build_surface():
    material = _new_material("M_Surface")
    material.set_editor_property("tangent_space_normal", False)

    world = MEL.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -1250, -700)
    local = MEL.create_material_expression(material, unreal.MaterialExpressionTransformPosition, -900, -700)
    local.set_editor_property("transform_source_type", unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    local.set_editor_property("transform_type", unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    _connect(world, "", local, "")

    sockets = [
        ("LocalPos", local),
        ("HalfSize", _vector(material, "HalfSize", (50, 50, 50, 0), -560)),
        ("Color", _vector(material, "Color", (0.3, 0.3, 0.3, 1), -360)),
        ("WornColor", _vector(material, "WornColor", (0.3, 0.29, 0.28, 1), -160)),
        ("TexC", _texture(material, "TexC", "T_Panel_C", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR, 40)),
        ("TexM", _texture(material, "TexM", "T_Panel_M", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, 280)),
        ("Tile", _scalar(material, "Tile", 400.0, 520)),
        ("Wear", _scalar(material, "Wear", 0.6, 610)),
        ("WornMetal", _scalar(material, "WornMetal", 1.0, 700)),
        ("Metal", _scalar(material, "Metal", 0.1, 790)),
        ("Rough", _scalar(material, "Rough", 1.0, 880)),
    ]
    inputs = []
    for name, _node in sockets:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        inputs.append(entry)
    outputs = []
    for name, kind in (("OutNormal", unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                       ("OutRough", unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                       ("OutMetal", unreal.CustomMaterialOutputType.CMOT_FLOAT1)):
        entry = unreal.CustomOutput()
        entry.set_editor_property("output_name", name)
        entry.set_editor_property("output_type", kind)
        outputs.append(entry)

    custom = MEL.create_material_expression(material, unreal.MaterialExpressionCustom, -400, 0)
    with open(_source("surface.hlsl")) as handle:
        custom.set_editor_property("code", handle.read())
    custom.set_editor_property("description", "Frames surface")
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("inputs", inputs)
    custom.set_editor_property("additional_outputs", outputs)
    for name, node in sockets:
        _connect(node, "", custom, name)

    turn = MEL.create_material_expression(material, unreal.MaterialExpressionTransform, 0, 200)
    turn.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    turn.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    _connect(custom, "OutNormal", turn, "")
    unit = MEL.create_material_expression(material, unreal.MaterialExpressionNormalize, 200, 200)
    _connect(turn, "", unit, "")

    MEL.connect_material_property(custom, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(custom, "OutRough", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(custom, "OutMetal", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(unit, "", unreal.MaterialProperty.MP_NORMAL)
    MEL.recompile_material(material)
    EAL.save_asset(LOOK + "/M_Surface", False)


def _place(material):
    """Where a pixel is in the model's own space."""
    world = _node(material, unreal.MaterialExpressionWorldPosition, -1250, -700)
    local = _node(material, unreal.MaterialExpressionTransformPosition, -900, -700)
    local.set_editor_property("transform_source_type", unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    local.set_editor_property("transform_type", unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    _connect(world, "", local, "")
    return local


def _painted(material, local, colour, rough, metal):
    """Colour, roughness and metal of soldiers and guns, all from finish.hlsl. The game sets Color, Rough and Metal."""
    one = _node(material, unreal.MaterialExpressionConstant3Vector, -1250, 700)
    one.set_editor_property("constant", unreal.LinearColor(1, 0, 0, 1))
    scale = _node(material, unreal.MaterialExpressionTransform, -900, 700)
    scale.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    scale.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    _connect(one, "", scale, "")
    number = unreal.CustomMaterialOutputType.CMOT_FLOAT1
    finish = _custom(material, "finish.hlsl", [
        ("LocalPos", local), ("Scale", scale), ("Normal", _node(material, unreal.MaterialExpressionVertexNormalWS, -900, 850)),
        ("Color", colour), ("Rough", _scalar(material, "Rough", rough, 500)), ("Metal", _scalar(material, "Metal", metal, 600))],
        [("OutRough", number), ("OutMetal", number)])
    MEL.connect_material_property(finish, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(finish, "OutRough", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(finish, "OutMetal", unreal.MaterialProperty.MP_METALLIC)


def _build_gun():
    material = _new_material("M_Gun")
    _painted(material, _place(material), _vector(material, "Color", (0.05, 0.05, 0.055, 1), 250), 0.45, 0.6)
    _finish(material, "M_Gun")


def _build_glow():
    material = _new_material("M_Glow")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    times = MEL.create_material_expression(material, unreal.MaterialExpressionMultiply, -400, 0)
    _connect(_vector(material, "Color", (1, 0.3, 0.05, 1), -100), "", times, "A")
    _connect(_scalar(material, "Strength", 6.0, 150), "", times, "B")
    MEL.connect_material_property(times, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(material)
    EAL.save_asset(LOOK + "/M_Glow", False)


def _custom(material, source, sockets, extra=()):
    """A Custom node with the code of one .hlsl file. sockets: (name, node). extra: (name, type) of further outputs."""
    inputs = []
    for name, _node in sockets:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        inputs.append(entry)
    outputs = []
    for name, kind in extra:
        entry = unreal.CustomOutput()
        entry.set_editor_property("output_name", name)
        entry.set_editor_property("output_type", kind)
        outputs.append(entry)
    custom = MEL.create_material_expression(material, unreal.MaterialExpressionCustom, -400, 0)
    with open(_source(source)) as handle:
        custom.set_editor_property("code", handle.read())
    custom.set_editor_property("description", "Frames " + source)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("inputs", inputs)
    if outputs:
        custom.set_editor_property("additional_outputs", outputs)
    for name, node in sockets:
        _connect(node, "", custom, name)
    return custom


def _node(material, kind, x=-900, y=-400):
    return MEL.create_material_expression(material, kind, x, y)


def _finish(material, name):
    MEL.recompile_material(material)
    EAL.save_asset("{}/{}".format(LOOK, name), False)


def _build_sky():
    material = _new_material("M_Sky")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("is_sky", True)
    sky = _custom(material, "sky.hlsl", [
        ("Eye", _node(material, unreal.MaterialExpressionCameraVectorWS)),
        ("Clock", _node(material, unreal.MaterialExpressionTime, -900, -200)),
        ("Bright", _scalar(material, "Bright", 1.0, 0))])
    MEL.connect_material_property(sky, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    _finish(material, "M_Sky")


def _build_armor():
    material = _new_material("M_Armor")
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    local = _place(material)
    colour = _vector(material, "Color", (0.1, 0.1, 0.1, 1), -300)
    glow = _custom(material, "armor.hlsl", [
        ("LocalPos", local),
        ("Normal", _node(material, unreal.MaterialExpressionVertexNormalWS, -900, -550)),
        ("Eye", _node(material, unreal.MaterialExpressionCameraVectorWS, -900, -450)),
        ("Color", colour),
        ("Hot", _vector(material, "Hot", (7, 1.1, 0.25, 1), -100)),
        ("Gone", _scalar(material, "Gone", 0.0, 100)),
        ("RimPower", _scalar(material, "RimPower", 0.1, 200)),
        ("Self", _scalar(material, "Self", 0.0, 300))],
        [("OutMask", unreal.CustomMaterialOutputType.CMOT_FLOAT1)])
    _painted(material, local, colour, 0.5, 0.2)
    MEL.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(glow, "OutMask", unreal.MaterialProperty.MP_OPACITY_MASK)
    _finish(material, "M_Armor")


MEN = ("Plated", "Runner", "Coat")  # made by ArtSource/Blender/make_people.py
GUNS = ("AR", "Shotgun", "SMG", "Sniper", "DMR", "Compact", "Pistol", "Scope2x", "Scope4x", "HandR", "HandL",
        "Suppressor", "Compensator", "Brake", "LongBarrel", "ForeGripV", "ForeGripA", "Laser")  # and by make_guns.py


def _import_men_pictures(force):
    """Three pictures each: colour and light, rough/metal/paint, bumps."""
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for name in MEN + GUNS:
        for channel in "CMN":
            path = "{}/T_{}_{}".format(LOOK, name, channel)
            if (EAL.does_asset_exist(path) and not force) or not os.path.exists(_source("{}/T_{}_{}.png".format("Humans" if name in MEN else "Guns", name, channel))):
                continue
            task = unreal.AssetImportTask()
            for key, value in (("filename", _source("{}/T_{}_{}.png".format("Humans" if name in MEN else "Guns", name, channel))), ("destination_path", LOOK), ("automated", True), ("replace_existing", True), ("save", False)):
                task.set_editor_property(key, value)
            tools.import_asset_tasks([task])
            texture = unreal.load_asset(path)
            kind = unreal.TextureCompressionSettings
            texture.set_editor_property("compression_settings", {"C": kind.TC_DEFAULT, "M": kind.TC_MASKS, "N": kind.TC_NORMALMAP}[channel])
            texture.set_editor_property("srgb", channel == "C")
            texture.set_editor_property("lod_group", {"C": unreal.TextureGroup.TEXTUREGROUP_CHARACTER, "M": unreal.TextureGroup.TEXTUREGROUP_CHARACTER_SPECULAR, "N": unreal.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP}[channel])
            if channel == "N":
                texture.set_editor_property("flip_green_channel", True)  # Blender's green points the other way
            EAL.save_asset(path, False)


def _import_men(force):
    """The soldiers on the bones of Manny and Quinn, and the lower half of the long coat. The game moves the bones (BLBody.cpp)."""
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for name in MEN + ("CoatSkirt", "HandR", "HandL"):
        path = "{}/SK_{}".format(LOOK, name)
        if (EAL.does_asset_exist(path) and not force) or not os.path.exists(_source("Humans/SK_{}.fbx".format(name))):
            continue
        options = unreal.FbxImportUI()
        for key, value in (("import_mesh", True), ("import_as_skeletal", True), ("import_materials", False), ("import_textures", False), ("import_animations", False), ("create_physics_asset", False), ("automated_import_should_detect_type", False), ("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)):
            options.set_editor_property(key, value)
        options.skeletal_mesh_import_data.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        task = unreal.AssetImportTask()
        for key, value in (("filename", _source("Humans/SK_{}.fbx".format(name))), ("destination_path", LOOK), ("automated", True), ("replace_existing", True), ("save", True), ("options", options)):
            task.set_editor_property(key, value)
        tools.import_asset_tasks([task])
        mesh = unreal.load_asset(path)
        if not isinstance(mesh, unreal.SkeletalMesh):
            raise RuntimeError("no soldier in " + path)
        try:
            if name in MEN:
                unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).regenerate_lod(mesh, 4, False, False)
        except Exception as error:
            unreal.log_warning("Frames look: no simpler copies of {}: {}".format(name, error))
        slots = mesh.get_editor_property("materials")
        for slot in slots:
            slot.set_editor_property("material_interface", unreal.load_asset(LOOK + "/M_Man"))
        mesh.set_editor_property("materials", slots)
        EAL.save_asset(path, False)
        unreal.log("Frames look: {} has {} bones' worth of soldier".format(path, len(slots)))


def _build_man():
    """Needs the pictures of the first soldier."""
    material = _new_material("M_Man")
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("used_with_skeletal_mesh", True)
    material.set_editor_property("used_with_clothing", True)
    kind = unreal.MaterialSamplerType
    def picture(name, y, sampler):
        node = _picture(material, name, "T_Plated_" + name, y)
        node.set_editor_property("sampler_type", sampler)
        return node
    colour, mix, bumps = picture("C", 0, kind.SAMPLERTYPE_COLOR), picture("M", 300, kind.SAMPLERTYPE_MASKS), picture("N", 600, kind.SAMPLERTYPE_NORMAL)
    number = unreal.CustomMaterialOutputType.CMOT_FLOAT1
    skin = _custom(material, "man.hlsl", [("Pic", colour), ("Mix", mix), ("Paint", _vector(material, "Color", (0.46, 0.05, 0.02, 1), 900))], [("OutRough", number), ("OutMetal", number)])
    MEL.connect_material_property(skin, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(skin, "OutRough", unreal.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(skin, "OutMetal", unreal.MaterialProperty.MP_METALLIC)
    MEL.connect_material_property(bumps, "RGB", unreal.MaterialProperty.MP_NORMAL)
    hot = _vector(material, "Hot", (7, 1.1, 0.25, 1), 1100)
    lit = _node(material, unreal.MaterialExpressionMultiply, -600, 1100)
    _connect(colour, "A", lit, "A")
    _connect(hot, "", lit, "B")
    glow = _custom(material, "armor.hlsl", [
        ("LocalPos", _place(material)), ("Normal", _node(material, unreal.MaterialExpressionVertexNormalWS, -900, -550)), ("Eye", _node(material, unreal.MaterialExpressionCameraVectorWS, -900, -450)),
        ("Color", lit), ("Hot", hot), ("Gone", _scalar(material, "Gone", 0.0, 1300)), ("RimPower", _scalar(material, "RimPower", 0.1, 1400)), ("Self", _scalar(material, "Self", 1.0, 1500))], [("OutMask", number)])
    MEL.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(glow, "OutMask", unreal.MaterialProperty.MP_OPACITY_MASK)
    _finish(material, "M_Man")


def _build_rush():
    material = _new_material("M_Rush")
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    scene = _node(material, unreal.MaterialExpressionSceneTexture)
    scene.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    lens = _custom(material, "rush.hlsl", [
        ("Scene", scene),  # not read by name: its presence lets the code sample the picture
        ("Rush", _scalar(material, "Rush", 0.0, 0)),
        ("Pain", _scalar(material, "Pain", 0.0, 100)),
        ("Clock", _node(material, unreal.MaterialExpressionTime, -900, 200))])
    MEL.connect_material_property(lens, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    _finish(material, "M_Rush")


def _build_style():
    """Two passes that give the whole picture another style (BLLook::SetStyle). M_Ink draws on the raw picture, M_Style on the finished one."""
    ids = unreal.SceneTextureId
    for name, code, needs, numbers, place in (
            ("M_Ink", "ink.hlsl", (ids.PPI_POST_PROCESS_INPUT0, ids.PPI_SCENE_DEPTH, ids.PPI_WORLD_NORMAL), (("Ink", 1.0), ("Width", 1.0), ("Toon", 0.0)), "BL_SCENE_COLOR_AFTER_DOF"),
            ("M_Style", "style.hlsl", (ids.PPI_POST_PROCESS_INPUT0,), (("Paint", 0.0), ("Dots", 0.0), ("Keep", 0.0), ("Print", 0.0), ("Mute", 0.0)), None)):
        material = _new_material(name)
        material.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
        if place:
            material.set_editor_property("blendable_location", getattr(unreal.BlendableLocation, place))
        inputs = []
        for index, which in enumerate(needs):  # their presence lets the code read them
            scene = _node(material, unreal.MaterialExpressionSceneTexture, -900, -300 * index)
            scene.set_editor_property("scene_texture_id", which)
            inputs.append(("Scene{}".format(index), scene))
        inputs += [(key, _scalar(material, key, value, 100 * index)) for index, (key, value) in enumerate(numbers)]
        MEL.connect_material_property(_custom(material, code, inputs), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        _finish(material, name)


def _build_particles():
    """M_Spark: solid glowing slivers. M_Puff: soft smoke. M_Flare: soft light. Colour and strength come per particle."""
    for name, soft, blend in (("M_Spark", False, unreal.BlendMode.BLEND_OPAQUE),
                              ("M_Puff", True, unreal.BlendMode.BLEND_TRANSLUCENT),
                              ("M_Flare", True, unreal.BlendMode.BLEND_ADDITIVE)):
        material = _new_material(name)
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        material.set_editor_property("blend_mode", blend)
        material.set_editor_property("two_sided", True)
        material.set_editor_property("used_with_instanced_static_meshes", True)
        channels = []
        for index in range(4):
            node = _node(material, unreal.MaterialExpressionPerInstanceCustomData, -900, index * 120)
            node.set_editor_property("data_index", index)
            node.set_editor_property("const_default_value", 1.0)
            channels.append(node)
        two = _node(material, unreal.MaterialExpressionAppendVector, -650, 0)
        _connect(channels[0], "", two, "A")
        _connect(channels[1], "", two, "B")
        three = _node(material, unreal.MaterialExpressionAppendVector, -450, 60)
        _connect(two, "", three, "A")
        _connect(channels[2], "", three, "B")
        MEL.connect_material_property(three, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        if soft:
            spot = _node(material, unreal.MaterialExpressionCustom, -450, 400)
            entries = []
            for socket in ("Uv", "Strength"):
                entry = unreal.CustomInput()
                entry.set_editor_property("input_name", socket)
                entries.append(entry)
            spot.set_editor_property("inputs", entries)
            spot.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT1)
            shape = "R * R * (3.0 - 2.0 * R)"
            if name == "M_Flare":  # a small hot middle with five soft rays, not a white disc
                shape = "pow(R, 5.0) + 0.35 * pow(R, 2.0) * pow(abs(cos(atan2(Uv.y - 0.5, Uv.x - 0.5) * 2.5)), 9.0)"
            spot.set_editor_property("code", "float R = saturate(1.0 - length(Uv - 0.5) * 2.0); return ({}) * Strength;".format(shape))
            _connect(_node(material, unreal.MaterialExpressionTextureCoordinate, -900, 600), "", spot, "Uv")
            _connect(channels[3], "", spot, "Strength")
            MEL.connect_material_property(spot, "", unreal.MaterialProperty.MP_OPACITY)
        _finish(material, name)


def _picture(material, name, asset, y, data=False):
    node = MEL.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -900, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("texture", unreal.load_asset("{}/{}".format(LOOK, asset)))
    kind = unreal.MaterialSamplerType
    node.set_editor_property("sampler_type", kind.SAMPLERTYPE_LINEAR_COLOR if data else kind.SAMPLERTYPE_COLOR)
    return node


def _build_paint():
    """Graffiti and posters: the picture where it is painted, the wall everywhere else."""
    material = _new_material("M_Paint")
    material.set_editor_property("used_with_instanced_static_meshes", True)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    picture = _picture(material, "Picture", "T_Paint_00", 0)
    MEL.connect_material_property(picture, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(picture, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    times = _node(material, unreal.MaterialExpressionMultiply, -500, 200)
    _connect(picture, "RGB", times, "A")
    _connect(_scalar(material, "Light", 0.12, 300), "", times, "B")
    MEL.connect_material_property(times, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(_scalar(material, "Rough", 0.8, 420), "", unreal.MaterialProperty.MP_ROUGHNESS)
    _finish(material, "M_Paint")


def _emblem(name, on_screen):
    material = _new_material(name)
    if on_screen:
        material.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    else:
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    picture = _picture(material, "Picture", "T_Emblem_00", 0, True)
    rgb = _node(material, unreal.MaterialExpressionComponentMask, -650, 0)
    for channel, on in (("r", True), ("g", True), ("b", True), ("a", False)):
        rgb.set_editor_property(channel, on)
    _connect(picture, "RGB", rgb, "")
    colour = _custom(material, "emblem.hlsl", [
        ("Mask", rgb),
        ("Main", _vector(material, "Main", (1, 0.07, 0.003, 1), 200)),
        ("Ground", _vector(material, "Ground", (0.003, 0.003, 0.003, 1), 320)),
        ("Shade", _vector(material, "Shade", (0.5, 0.05, 0.003, 1), 440)),
        ("Back", _vector(material, "Back", (0.003, 0.003, 0.003, 1), 560))])
    # the cover comes from the fourth channel, which _custom cannot reach by itself
    entries = list(colour.get_editor_property("inputs"))
    cover = unreal.CustomInput()
    cover.set_editor_property("input_name", "Cover")
    colour.set_editor_property("inputs", entries + [cover])
    _connect(picture, "A", colour, "Cover")
    MEL.connect_material_property(colour, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR if on_screen else unreal.MaterialProperty.MP_BASE_COLOR)
    if not on_screen:
        MEL.connect_material_property(picture, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    _finish(material, name)


def _build_emblem():
    for name in ["T_Emblem_%02d" % index for index in range(16)]:  # masks, not pictures
        texture = unreal.load_asset("{}/{}".format(LOOK, name))
        if texture:
            texture.set_editor_property("srgb", False)
            EAL.save_asset("{}/{}".format(LOOK, name), False)
    _emblem("M_Emblem", False)
    _emblem("M_EmblemUI", True)


def _repair():
    """Unreal draws imported models with Nanite. A material has to allow that, or it is replaced by plain grey."""
    for name in ("M_Armor", "M_Gun", "M_Man", "M_Glow", "M_Surface"):
        path = "{}/{}".format(LOOK, name)
        material = unreal.load_asset(path) if EAL.does_asset_exist(path) else None
        if material and not material.get_editor_property("used_with_nanite"):
            material.set_editor_property("used_with_nanite", True)
            MEL.recompile_material(material)
            EAL.save_asset(path, False)


MATERIALS = (("M_Glow", _build_glow), ("M_Gun", _build_gun), ("M_Surface", _build_surface), ("M_Sky", _build_sky),
             ("M_Armor", _build_armor), ("M_Rush", _build_rush), ("M_Ink", _build_style), ("M_Spark", _build_particles))
PAINT = (("M_Paint", _build_paint), ("M_EmblemUI", _build_emblem), ("M_Man", _build_man))  # these need their pictures first


def build(force=False):
    def there(name):
        return EAL.does_asset_exist("{}/{}".format(LOOK, name))

    _drop_outdated()
    names = [name for name, _maker in MATERIALS] + ["M_Style", "M_Puff", "M_Flare", "M_Paint", "M_Emblem", "M_EmblemUI", "M_Man"] + ["SK_" + name for name in MEN + ("HandR", "HandL")] + ["T_{}_C".format(name) for name in MEN + GUNS] + [item[0] for item in _wanted()]
    if all(there(name) for name in names) and not force:
        _repair()
        return
    unreal.log("Frames look: building textures, materials, models and sounds. The first time takes a few minutes.")
    _import_textures(force)
    failed = []
    for name, maker in MATERIALS:
        if there(name) and not force:
            continue
        try:
            maker()
        except Exception as error:
            # A half-made material would draw black. Without it the game falls back to something simpler.
            EAL.delete_asset("{}/{}".format(LOOK, name))
            failed.append(name)
            unreal.log_error("Frames look: {}: {}".format(name, error))
    _repair()
    _import_all(force)
    _import_men_pictures(force)
    for name, maker in PAINT:
        if there(name) and not force:
            continue
        try:
            maker()
        except Exception as error:
            EAL.delete_asset("{}/{}".format(LOOK, name))
            failed.append(name)
            unreal.log_error("Frames look: {}: {}".format(name, error))
    try:
        _import_men(force)
    except Exception as error:
        failed.append("soldiers")
        unreal.log_error("Frames look: soldiers: {}".format(error))
    failed += [item[0] for item in _wanted() if not there(item[0])]
    if failed:
        unreal.log_warning("Frames look: finished, but these are missing: " + ", ".join(failed))
    else:
        unreal.log("Frames look: ready. Press Play.")
