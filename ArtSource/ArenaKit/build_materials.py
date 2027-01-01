"""Master materials and material instances of the arena kit, then default materials on every kit mesh.
UnrealEditor-Cmd Frames.uproject -run=pythonscript -script="<this file>"      AK_MASTERS=0 keeps the masters."""
import json, os
import unreal
ROOT = '/Game/ArenaKit'; MAT = ROOT + '/Materials'
EAL = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; T = unreal.AssetToolsHelpers.get_asset_tools()
SRC = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'ArtSource', 'ArenaKit')
P = unreal.MaterialProperty; ST = unreal.MaterialSamplerType
TEX = {p.split('/')[-1].split('.')[0]: p.split('.')[0] for p in EAL.list_assets(ROOT + '/Textures', True, False)}
def tex(n): return unreal.load_asset(TEX[n])

class M:
    def __init__(s, name, **props):
        path = MAT + '/Masters/' + name; s.path, s.y = path, -900
        s.m = unreal.load_asset(path) if EAL.does_asset_exist(path) else T.create_asset(name, MAT + '/Masters', unreal.Material, unreal.MaterialFactoryNew())
        MEL.delete_all_material_expressions(s.m)
        if props.get('material_domain') is None: s.m.set_editor_property('used_with_instanced_static_meshes', True)
        for k, v in props.items(): s.m.set_editor_property(k, v)
    def n(s, kind, **props):
        s.y += 130; e = MEL.create_material_expression(s.m, getattr(unreal, 'MaterialExpression' + kind), -900, s.y)
        for k, v in props.items(): e.set_editor_property(k, v)
        return e
    def scalar(s, name, v, group='Look'): return s.n('ScalarParameter', parameter_name=name, default_value=v, group=group)
    def vector(s, name, v, group='Look'): return s.n('VectorParameter', parameter_name=name, default_value=unreal.LinearColor(*v, 1), group=group)
    def pic(s, name, t, uv=None, kind=ST.SAMPLERTYPE_COLOR):
        e = s.n('TextureSampleParameter2D', parameter_name=name, texture=tex(t), sampler_type=kind, group='Textures')
        if uv: s.wire(uv, '', e, 'UVs')
        return e
    def wire(s, a, out, b, sock):
        if not MEL.connect_material_expressions(a, out, b, sock): raise RuntimeError('%s: cannot wire %s -> %s' % (s.path, out, sock))
    def code(s, code, ins, outs=(), kind='FLOAT3'):
        OT = unreal.CustomMaterialOutputType; e = s.n('Custom', code=code, description='ArenaKit', output_type=getattr(OT, 'CMOT_' + kind))
        li = []
        for name, *_ in ins: i = unreal.CustomInput(); i.set_editor_property('input_name', name); li.append(i)
        e.set_editor_property('inputs', li); lo = []
        for name, k in outs: o = unreal.CustomOutput(); o.set_editor_property('output_name', name); o.set_editor_property('output_type', getattr(OT, 'CMOT_' + k)); lo.append(o)
        if lo: e.set_editor_property('additional_outputs', lo)
        for name, node, *out in ins: s.wire(node, out[0] if out else '', e, name)
        return e
    def out(s, e, name, prop):
        if not MEL.connect_material_property(e, name, prop): raise RuntimeError('%s: cannot connect output %s' % (s.path, name))
    def done(s):
        MEL.layout_material_expressions(s.m); MEL.recompile_material(s.m); EAL.save_asset(s.path, False); unreal.log('AKMAT ' + s.path)
    def world(s): return s.n('WorldPosition'), s.n('VertexNormalWS')
    def local(s, w):
        e = s.n('TransformPosition', transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL); s.wire(w, '', e, ''); return e
    def tiled(s, scale): 
        uv = s.n('TextureCoordinate'); m = s.n('Multiply'); s.wire(uv, '', m, 'A'); s.wire(scale, '', m, 'B'); return m
    # grime follows the world, so neighbouring pieces do not repeat
    def masks(s, w, nrm, size=1300.0):
        uv = s.code('float3 a = abs(N); float2 p = a.z > .6 ? P.xy : (a.x > a.y ? float2(P.y, -P.z) : float2(P.x, -P.z)); return p / %.1f;' % size, [('P', w), ('N', nrm)], kind='FLOAT2')
        return s.pic('Masks', 'T_AK_Masks', uv, ST.SAMPLERTYPE_MASKS)
    def masks2(s, w, nrm, size=1300.0):
        uv = s.code('float3 a = abs(N); float2 p = a.z > .6 ? P.xy : (a.x > a.y ? float2(P.y, -P.z) : float2(P.x, -P.z)); return p / %.1f;' % size, [('P', w), ('N', nrm)], kind='FLOAT2')
        return s.pic('Masks2', 'T_AK_Masks2', uv, ST.SAMPLERTYPE_MASKS)

def surface(name, graffiti):
    s = M(name, used_with_nanite=True, used_with_instanced_static_meshes=True); w, nrm = s.world(); loc = s.local(w)
    uv = s.tiled(s.scalar('Tile', 1.0)); bc = s.pic('Colour', 'T_AK_Plaster_BC', uv); no = s.pic('Normal', 'T_AK_Plaster_N', uv, ST.SAMPLERTYPE_NORMAL); orm = s.pic('ORM', 'T_AK_Plaster_ORM', uv, ST.SAMPLERTYPE_MASKS)
    mk = s.masks(w, nrm); vc = s.n('VertexColor'); mk2 = s.masks2(w, nrm, 900.0); fine = s.pic('Detail', 'T_AK_Detail_N', s.tiled(s.scalar('DetailTile', 9.0)), ST.SAMPLERTYPE_NORMAL)
    ins = [('BC', bc, 'RGB'), ('Paint', bc, 'A'), ('ORM', orm, 'RGB'), ('K', mk, 'RGB'), ('Moss', mk, 'A'), ('VC', vc, ''), ('L', loc), ('N', nrm),
           ('Tint', s.vector('Tint', (.8, .8, .78))), ('Base', s.vector('BaseTint', (1, 1, 1))), ('Grime', s.scalar('Grime', .6)), ('Leaks', s.scalar('Leaks', .6)), ('MossAmt', s.scalar('MossAmount', 0)), ('Wear', s.scalar('EdgeWear', .7)),
           ('WornCol', s.vector('WornColour', (.36, .35, .33))), ('RoughMul', s.scalar('RoughScale', 1)), ('MetalAdd', s.scalar('MetalAdd', 0)), ('WornMetal', s.scalar('WornMetal', 0)),
           ('P', w), ('K2', mk2, 'RGB'), ('Scratch', s.scalar('Scratches', .25, 'Wear')), ('Mud', s.scalar('Mud', .6, 'Wear')), ('Bleach', s.scalar('SunBleach', 0, 'Wear')), ('SunSide', s.vector('SunSide', (-.35, .87, .34), 'Wear')), ('Wet', s.scalar('Wet', 0, 'Wear')), ('Level', s.scalar('PuddleLevel', .52, 'Wear')), ('Soak', s.scalar('Soak', .55, 'Wear')), ('Style', s.scalar('PaintedTones', 1, 'Style')), ('Vary', s.scalar('RoughnessVariation', 1, 'Style'))]
    g = ''
    if graffiti:
        a = s.n('TextureCoordinate'); st = s.code('float2 q = (UV - Mid.xy) / max(Size.xy, .01) + .5; return saturate(q);', [('UV', a), ('Mid', s.vector('GraffitiCentre', (.5, .5, 0), 'Graffiti')), ('Size', s.vector('GraffitiSize', (.95, .5, 0), 'Graffiti'))], kind='FLOAT2')
        gp = s.pic('Graffiti', 'T_AK_Graf_DeadAir', st); ins += [('GP', gp, 'RGB'), ('GA', gp, 'A'), ('GAmt', s.scalar('GraffitiAmount', 1, 'Graffiti'))]
        g = 'float ga = GA * GAmt * step(.5, VC.b) * lerp(1, Paint, .55) * (1 - .35 * blot); C = lerp(C, GP * .50 + dot(GP, .333) * .04, ga);'
    c = s.code('''float side = 1 - smoothstep(.35, .75, abs(N.z)); float up = saturate(N.z);
float blot = smoothstep(.42, .72, K.g);
float3 C = lerp(BC * Base, BC * Tint, Paint);
''' + g + '''
float sunny = saturate(dot(N, SunSide)) * Paint * Bleach * (.45 + .55 * blot); C = lerp(C, lerp(C, dot(C, float3(.3, .6, .1)), .45) * .72 + .20, sunny);
float foot = side * saturate(1 - L.z / 110.0) * (.45 + blot);
float dirt = saturate(Grime * (blot * .55 + foot * .75 + (1 - ORM.r) * .6)); float leak = Leaks * K.r * side;
C *= lerp(1, float3(.40, .36, .30), dirt); C *= lerp(1, float3(.38, .33, .27), leak * .8);
float tone = K.g * .6 + K2.b * .4; tone = lerp(tone, (floor(tone * 4) + smoothstep(.3, .7, frac(tone * 4))) / 4, .65); C *= lerp(1, lerp(.76, 1.20, tone), Style); // tones laid on like paint
C *= lerp(1, lerp(float3(.58, .78, .90), 1, smoothstep(.40, .95, ORM.r)), Style); C *= lerp(1, float3(.30, .37, .42), saturate(VC.g)); // baked shade C = lerp(C, saturate(C * 1.8 + .03), VC.r * .40 * Style); // cold hollows, light edges
float worn = saturate(Wear * VC.r * smoothstep(.30, .55, K.g + K.b * .6 + .12));
C = lerp(C, WornCol, worn);
float m = saturate(MossAmt * Moss * (up * .9 + foot * 1.3 + leak * .4));
C = lerp(C, float3(.075, .125, .025) * (.6 + K.g), m);
float sc = saturate(Scratch * K2.g) * (1 - m); C = lerp(C, WornCol, sc * .85); worn = max(worn, sc);
float mud = saturate(Mud * side * (K2.r * (1 - smoothstep(40, 190, P.z)) + (1 - smoothstep(4, 34 * (.4 + K.g), P.z)) * .8)) * step(-20, P.z); C = lerp(C, float3(.115, .078, .047) * (.7 + .6 * K.g), mud);
float damp = Wet * up; Pud = saturate(damp * smoothstep(Level - .06, Level + .06, K2.b + (ORM.r - .85) * .25)); C *= lerp(1, .72, damp);
OutR = saturate(lerp(lerp(ORM.g * RoughMul, .85, dirt * .6 + m), .42, worn * WornMetal)); OutR = lerp(OutR, .72, mud); OutR = lerp(OutR, OutR * (.42 + .4 * K.g), Soak * (.5 + .5 * K.r) ); C *= lerp(1, .74, Soak * (.4 + .6 * leak));
float smear = smoothstep(.46, .74, K.b * .55 + K2.r * .5); OutR = clamp(OutR * (1 + Vary * ((K2.b - .5) * .55 + (K.g - .5) * .40 - smear * .34 + sc * -.25 + dirt * .15)), .06, .97); // smeared, polished and dull places side by side
OutR = lerp(lerp(OutR, .34, damp * .8), .035, Pud); OutM = saturate(lerp((ORM.b + MetalAdd) * (1 - dirt * .5) * (1 - m), WornMetal, worn)) * (1 - mud); OutAO = ORM.r;
return clamp(C, .02, lerp(.88, .98, OutM)); // no real surface is blacker than coal or whiter than snow''', ins, [('OutR', 'FLOAT1'), ('OutM', 'FLOAT1'), ('OutAO', 'FLOAT1'), ('Pud', 'FLOAT1')])
    nn = s.code('''float3 n = A; n.xy += B.xy * Amt; n = lerp(n, float3(0, 0, 1), Pud * .97);
if (Pud > .1) for (int i = 0; i < 2; i++) { float2 q = P.xy / 30 + i * 7.3; float2 c = floor(q); float h = frac(sin(dot(c, float2(12.98, 78.23)) + i) * 43758.5); float t = frac(T * (.8 + .5 * h) + h * 9); float2 d = frac(q) - .5 - (float2(h, frac(h * 17)) - .5) * .4; float l = length(d); float e = (l - t * .42) * 26; n.xy += d / max(l, .01) * sin(e) * exp(-e * e * .25) * (1 - t) * .28 * Pud * Rain; } // rings of the rain
return normalize(n);''', [('T', s.n('Time')), ('P', w), ('Rain', s.scalar('RainRings', 1, 'Wear')), ('A', no, 'RGB'), ('B', fine, 'RGB'), ('Amt', s.scalar('DetailAmount', .45)), ('Pud', c, 'Pud')])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'OutR', P.MP_ROUGHNESS); s.out(c, 'OutM', P.MP_METALLIC); s.out(c, 'OutAO', P.MP_AMBIENT_OCCLUSION); s.out(nn, '', P.MP_NORMAL); s.done()

def second_set():
    # brushed steel: rough across the hair lines, smooth along them
    s = M('M_AK_Brushed', used_with_nanite=True); w, nrm = s.world(); uv = s.tiled(s.scalar('Tile', 2.0)); bc = s.pic('Colour', 'T_AK_Brushed_BC', uv); no = s.pic('Normal', 'T_AK_Brushed_N', uv, ST.SAMPLERTYPE_NORMAL); orm = s.pic('ORM', 'T_AK_Brushed_ORM', uv, ST.SAMPLERTYPE_MASKS); mk = s.masks(w, nrm); mk2 = s.masks2(w, nrm, 700.0)
    c = s.code('float d = saturate(Grime * (smoothstep(.45, .75, K.g) * .6 + K.r * .5)); float sc = K2.g * Scratch; OutR = saturate(lerp(R, .8, d) - sc * .12); OutM = 1 - d * .8; OutA = Aniso * (1 - d); return clamp(lerp(BC * Tint * (1 + sc * .3), float3(.16, .13, .10), d), .02, .98);', [('BC', bc, 'RGB'), ('R', orm, 'G'), ('K', mk, 'RGB'), ('K2', mk2, 'RGB'), ('Tint', s.vector('Tint', (1, 1, 1))), ('Grime', s.scalar('Grime', .4)), ('Scratch', s.scalar('Scratches', .7)), ('Aniso', s.scalar('Anisotropy', -.85))], [('OutR', 'FLOAT1'), ('OutM', 'FLOAT1'), ('OutA', 'FLOAT1')])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'OutR', P.MP_ROUGHNESS); s.out(c, 'OutM', P.MP_METALLIC); s.out(c, 'OutA', P.MP_ANISOTROPY); s.out(no, 'RGB', P.MP_NORMAL); s.done()
    # canvas: woven, frayed at one end and the sides, damp towards the frayed end
    s = M('M_AK_Cloth', used_with_nanite=True, two_sided=True, blend_mode=unreal.BlendMode.BLEND_MASKED, shading_model=unreal.MaterialShadingModel.MSM_CLOTH); w, nrm = s.world(); mk = s.masks(w, nrm, 500.0); uv = s.n('TextureCoordinate'); wide = s.scalar('WidthCm', 150)
    tu = s.code('return UV * float2(W, 400) / 40;', [('UV', uv), ('W', wide)], kind='FLOAT2'); bc = s.pic('Weave', 'T_AK_Canvas_BC', tu); no = s.pic('Normal', 'T_AK_Canvas_N', tu, ST.SAMPLERTYPE_NORMAL); orm = s.pic('ORM', 'T_AK_Canvas_ORM', tu, ST.SAMPLERTYPE_MASKS); pi = s.pic('Picture', 'T_AK_Banner_TuneIn')
    c = s.code("""float e = abs(UV.y - End) * 400; float id = floor(UV.x * W / .7); float r = frac(sin(id * 12.9898) * 43758.5); float r2 = frac(sin(floor(UV.x * W / 9) * 78.233) * 43758.5);
float s = min(UV.x, 1 - UV.x) * W; float q = frac(sin(floor(UV.y * 400 / .7) * 39.42) * 43758.5);
OutO = (e > Fray * (r * r * .7 + r2 * .5)) && (s > q * q * Fray * .18) ? 1 : 0;
float damp = Damp * saturate((1 - smoothstep(20, 130, e)) * .9 + K.r * .7) * smoothstep(.2, .5, K.g + .15); float d = Grime * smoothstep(.45, .8, K.g);
float3 C = lerp(float3(1, 1, 1), Pic, UsePic) * Tint * BC * 1.12; C *= lerp(1, float3(.48, .44, .37), d); Em = C * Light; C *= lerp(1, .5, damp); OutR = lerp(ORM.g, .42, damp); OutAO = ORM.r; Fuzz = C * .6 + .03; Cloth = .7 * (1 - damp); return clamp(C, .02, .88);""",
        [('UV', uv), ('W', wide), ('End', s.scalar('FrayedEnd', 1)), ('Fray', s.scalar('FrayCm', 14)), ('Damp', s.scalar('Damp', .8)), ('K', mk, 'RGB'), ('Grime', s.scalar('Grime', .6)), ('Pic', pi, 'RGB'), ('UsePic', s.scalar('UsePicture', 1)), ('Tint', s.vector('Tint', (1, 1, 1))), ('BC', bc, 'RGB'), ('ORM', orm, 'RGB'), ('Light', s.scalar('Light', .06))],
        [('OutO', 'FLOAT1'), ('Em', 'FLOAT3'), ('OutR', 'FLOAT1'), ('OutAO', 'FLOAT1'), ('Fuzz', 'FLOAT3'), ('Cloth', 'FLOAT1')])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'OutO', P.MP_OPACITY_MASK); s.out(c, 'Em', P.MP_EMISSIVE_COLOR); s.out(c, 'OutR', P.MP_ROUGHNESS); s.out(c, 'OutAO', P.MP_AMBIENT_OCCLUSION); s.out(c, 'Fuzz', P.MP_SUBSURFACE_COLOR); s.out(c, 'Cloth', P.MP_CUSTOM_DATA0); s.out(no, 'RGB', P.MP_NORMAL); s.done()
    # glowing fungi: brightest under the cap, slow pulse
    s = M('M_AK_Fungus', used_with_nanite=True, two_sided=True); w, nrm = s.world(); mk = s.masks(w, nrm, 45.0)
    c = s.code('float pulse = .78 + .22 * sin(T * .8 + P.x * .013 + P.y * .009); float gill = saturate(.25 - N.z); float spot = smoothstep(.62, .7, K.g); Em = Tint * Strength * pulse * (.09 + gill + spot * .4); return clamp(Tint * .18 + .06, .02, .88);', [('T', s.n('Time')), ('P', w), ('N', nrm), ('K', mk, 'RGB'), ('Tint', s.vector('Tint', (.04, .85, .75))), ('Strength', s.scalar('Strength', 1.4))], [('Em', 'FLOAT3')])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'Em', P.MP_EMISSIVE_COLOR); s.out(s.n('Constant', r=.35), '', P.MP_ROUGHNESS); s.done()
    # dust: lit by the light in the air, so it shows in a beam and vanishes in the shade
    s = M('M_AK_Dust', enable_responsive_aa=True, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, two_sided=True, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL); w = s.n('WorldPosition'); uv = s.n('TextureCoordinate')
    wi = s.code('float r = frac(sin(dot(floor(P / 3), float3(12.98, 78.23, 37.7))) * 43758.5); float2 q = (UV - .5) * Size * (.5 + r * .5); float3 a = float3(sin(T * .21 + P.z * .02), sin(T * .17 + P.x * .02), sin(T * .13 + P.y * .02)) * 14; return ResolvedView.ViewRight * q.x + ResolvedView.ViewUp * q.y + a;', [('T', s.n('Time')), ('P', w), ('UV', uv), ('Size', s.scalar('SizeCm', 2.6))])
    c = s.code('return Amount * pow(saturate(1 - length(UV - .5) * 2), 1.5);', [('UV', uv), ('Amount', s.scalar('Amount', 1))], kind='FLOAT1')
    s.out(s.n('Constant3Vector', constant=unreal.LinearColor(1, .95, .86, 1)), '', P.MP_BASE_COLOR); s.out(c, '', P.MP_OPACITY); s.out(wi, '', P.MP_WORLD_POSITION_OFFSET); s.out(s.n('Constant', r=1), '', P.MP_ROUGHNESS); s.done()

def rain():
    """Streaks on three open cylinders round the camera. They hang in the world's height, so they fall past you and not with you."""
    s = M('M_AK_Rain', enable_responsive_aa=True, blend_mode=unreal.BlendMode.BLEND_ADDITIVE, two_sided=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    c = s.code("""float a = 0; float2 o = P.xy - ObjectPositionWS.xy; float r = length(o); float ang = atan2(o.y, o.x) / 6.2832 + .5;
for (int i = 0; i < 2; i++) { float n = floor(r * lerp(.36, .22, saturate(r / 900.0)) * (1 + i * .37)); float x = ang * n + i * .37; float id = floor(x); float h = frac(sin(id * 12.9898 + i * 4.1) * 43758.5); float h2 = frac(h * 91.7); float len = 190 + r * .35; float y = frac((P.z + T * (1500 + 500 * h)) / (len * (3 + 5 * h2)) + h * 13); float w = abs(frac(x) - .2 - .6 * h2); float px = fwidth(ang * n); px = min(px, .2); a += smoothstep(.035 + px, 0, w) * smoothstep(0, .03, y) * smoothstep(.10, .03, y) * (.35 + .65 * h2); }
return Col * a * Amount * Open;""", [('P', s.n('WorldPosition')), ('T', s.n('Time')), ('ObjectPositionWS', s.n('ObjectPositionWS')), ('Col', s.vector('Tint', (.55, .66, .85))), ('Amount', s.scalar('Amount', .022)), ('Open', s.scalar('Open', 1))])
    s.out(c, '', P.MP_EMISSIVE_COLOR); s.done()
def night_sky():
    """The panorama from make_night_sky.py, seen from wherever the eye is."""
    s = M('M_AK_NightSky', two_sided=True, is_sky=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT); way = s.code('return -E;', [('E', s.n('CameraVectorWS'))])
    pic = s.n('TextureSampleParameterCube', parameter_name='Sky', texture=tex('T_AK_NightSky'), sampler_type=ST.SAMPLERTYPE_LINEAR_COLOR); s.wire(way, '', pic, 'UVs')
    s.out(s.code('return Sky * Strength;', [('Sky', pic, 'RGB'), ('Strength', s.scalar('Strength', .9))]), '', P.MP_EMISSIVE_COLOR); s.done()
def far_city():
    """Towers on cards. Translucent, because the fog would swallow anything solid at that distance."""
    s = M('M_AK_Imposter', blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, use_translucency_vertex_fog=False); uv = s.n('TextureCoordinate'); pi = s.pic('Picture', 'T_AK_Imposters', uv)
    c = s.code('float2 cell = floor(UV * 220); float r = frac(sin(dot(cell, float2(12.98, 78.23))) * 43758.5); float on = step(.04, frac(r + floor(T * .13 + r * 9) * .37)); float h = frac(UV.y * 2); return Pic * lerp(.35, 1, on) * Strength + Haze * lerp(.25, 1.0, h);', [('Pic', pi, 'RGB'), ('UV', uv), ('T', s.n('Time')), ('Strength', s.scalar('Strength', .55)), ('Haze', s.vector('Haze', (.016, .020, .025)))])
    s.out(c, '', P.MP_EMISSIVE_COLOR); s.out(pi, 'A', P.MP_OPACITY); s.done()
def air():
    """Holograms and steam. Both only add light, so they need no sorting and cast nothing."""
    U = dict(blend_mode=unreal.BlendMode.BLEND_ADDITIVE, two_sided=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    s = M('M_AK_Holo', enable_responsive_aa=True, **U); uv = s.n('TextureCoordinate'); t = s.n('Time'); w = s.n('WorldPosition')
    q = s.code('float k = step(.965, frac(sin(floor(T * 9 + W.x * .01) * 12.9898) * 43758.5)); return UV + float2(k * .05 * step(frac(UV.y * 4 + T), .3), 0);', [('UV', uv), ('T', t), ('W', w)], kind='FLOAT2'); pi = s.pic('Picture', 'T_AK_Neo_Mirror', q)
    c = s.code('float line_ = .62 + .38 * sin(UV.y * 520 - T * 9); float sweep = 1 + 1.4 * pow(saturate(1 - abs(frac(UV.y * .5 + T * .11) - .5) * 14), 2); float edge = smoothstep(0, .05, UV.x) * smoothstep(1, .95, UV.x) * smoothstep(0, .03, UV.y) * smoothstep(1, .86, UV.y); float bl = .82 + .18 * sin(T * 23 + W.x); return (Pic * .8 + dot(Pic, .333) * Tint * .7 + Tint * .05) * line_ * sweep * edge * bl * Strength;', [('Pic', pi, 'RGB'), ('UV', uv), ('T', t), ('W', w), ('Tint', s.vector('Tint', (.05, .75, 1))), ('Strength', s.scalar('Strength', 1.5))])
    s.out(c, '', P.MP_EMISSIVE_COLOR); s.done()
    s = M('M_AK_Steam', enable_responsive_aa=True, **U); uv = s.n('TextureCoordinate'); t = s.n('Time'); w = s.n('WorldPosition'); o = s.n('ObjectPositionWS')
    n1 = s.pic('Masks', 'T_AK_Masks', s.code('return float2(UV.x * .22 + O.x * .0013, UV.y * .30 + T * .055);', [('UV', uv), ('T', t), ('O', w)], kind='FLOAT2'), ST.SAMPLERTYPE_MASKS); n2 = s.pic('Masks2', 'T_AK_Masks', s.code('return float2(UV.x * .40 - T * .012, UV.y * .52 + T * .11);', [('UV', uv), ('T', t)], kind='FLOAT2'), ST.SAMPLERTYPE_MASKS)
    c = s.code('float up = 1 - UV.y; float wide = lerp(.16, .5, sqrt(up)); float body = smoothstep(wide, 0, abs(UV.x - .5)); float puff = smoothstep(.28, .85, A.g * .65 + B.g * .55); return Tint * body * puff * smoothstep(1, .35, up) * smoothstep(0, .06, up) * Amount;', [('UV', uv), ('A', n1, 'RGB'), ('B', n2, 'RGB'), ('Tint', s.vector('Tint', (.62, .72, .78))), ('Amount', s.scalar('Amount', .11))])
    s.out(c, '', P.MP_EMISSIVE_COLOR); s.done()
def masters():
    rain(); night_sky(); air(); far_city()
    surface('M_AK_Surface', False); surface('M_AK_SurfaceGraffiti', True)
    s = M('M_AK_Vinyl', used_with_nanite=True, shading_model=unreal.MaterialShadingModel.MSM_SUBSURFACE); w, nrm = s.world(); mk = s.masks(w, nrm, 500.0)
    c = s.code('float f = pow(1 - saturate(dot(N, E)), 2.2); Sub = Tint * .55; OutR = Rough + K.g * .10 * Grime + K.b * .15; Em = Tint * f * Rim; return Tint * lerp(1, float3(.5, .46, .36), Grime * smoothstep(.45, .8, K.g));', [('Tint', s.vector('Tint', (.62, 1, .02))), ('N', nrm), ('E', s.n('CameraVectorWS')), ('K', mk, 'RGB'), ('Grime', s.scalar('Grime', .5)), ('Rough', s.scalar('Rough', .12)), ('Rim', s.scalar('Rim', 0))], [('Sub', 'FLOAT3'), ('OutR', 'FLOAT1'), ('Em', 'FLOAT3')])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'Sub', P.MP_SUBSURFACE_COLOR); s.out(c, 'OutR', P.MP_ROUGHNESS); s.out(c, 'Em', P.MP_EMISSIVE_COLOR); s.out(s.scalar('Density', .55), '', P.MP_OPACITY); s.done()
    s = M('M_AK_Sign', used_with_nanite=True); w, nrm = s.world(); mk = s.masks(w, nrm, 700.0); pi = s.pic('Picture', 'T_AK_Sign_DeadAir')
    c = s.code('float d = Grime * (smoothstep(.45, .75, K.g) * .5 + K.r * .7); float3 C = Pic * Tint * lerp(1, float3(.42, .38, .32), d); OutR = .55 + d * .3; float fl = 1 - Flicker * step(.5, frac(sin(floor(T * 17) * 12.9898 + floor(T * .7) * 78.2) * 43758.5)) * step(.62, frac(sin(floor(T * .7) * 39.4) * 9731.3)); Em = C * Light * fl; return C;', [('Pic', pi, 'RGB'), ('Tint', s.vector('Tint', (1, 1, 1))), ('K', mk, 'RGB'), ('Grime', s.scalar('Grime', .6)), ('Light', s.scalar('Light', .12)), ('Flicker', s.scalar('Flicker', 0)), ('T', s.n('Time'))], [('OutR', 'FLOAT1'), ('Em', 'FLOAT3')])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'OutR', P.MP_ROUGHNESS); s.out(c, 'Em', P.MP_EMISSIVE_COLOR); s.done()
    s = M('M_AK_Screen', used_with_nanite=True); uv = s.n('TextureCoordinate'); t = s.n('Time')
    st = s.code('float j = frac(sin(floor(T * 11) * 12.9898) * 43758.5); float b = step(.93, j) * step(frac(UV.y * 3 + j * 7), .25); return UV * Tile + float2(b * .06, 0) + Drift.xy * floor(T * 14);', [('UV', uv), ('T', t), ('Drift', s.vector('Drift', (0, 0, 0))), ('Tile', s.scalar('Tile', 1))], kind='FLOAT2')
    pi = s.pic('Picture', 'T_AK_Screen_Bars', st); c = s.code('float2 q = UV - .5; float v = 1 - dot(q, q) * .9; float roll = .88 + .12 * sin((UV.y * 9 + T * 2.2)); return Pic * Tint * Strength * v * roll;', [('Pic', pi, 'RGB'), ('UV', uv), ('T', t), ('Tint', s.vector('Tint', (1, 1, 1))), ('Strength', s.scalar('Strength', 2.2))])
    s.out(c, '', P.MP_EMISSIVE_COLOR); s.out(s.n('Constant3Vector', constant=unreal.LinearColor(.01, .01, .012, 1)), '', P.MP_BASE_COLOR); s.out(s.n('Constant', r=.12), '', P.MP_ROUGHNESS); s.done()
    s = M('M_AK_Glow', used_with_nanite=True, shading_model=unreal.MaterialShadingModel.MSM_UNLIT); c = s.code('float fl = 1 - Flicker * step(.5, frac(sin(floor(T * 17) * 12.9898 + floor(T * .7) * 78.2) * 43758.5)) * step(.62, frac(sin(floor(T * .7) * 39.4) * 9731.3)); return Col * Strength * Power * fl + Col * .01;', [('Col', s.vector('Tint', (.6, 1, .02))), ('Strength', s.scalar('Strength', 6)), ('Power', s.scalar('Power', 1)), ('Flicker', s.scalar('Flicker', 0)), ('T', s.n('Time'))]); s.out(c, '', P.MP_EMISSIVE_COLOR); s.done()
    s = M('M_AK_Glass', blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, two_sided=True, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); w, nrm = s.world(); mk = s.masks(w, nrm, 600.0)
    c = s.code('float d = Grime * (smoothstep(.5, .8, K.g) * .45 + K.r * .5); OutA = saturate(Clear + d); OutR = .08 + d * .6; return lerp(Tint, float3(.32, .31, .27), saturate(d * 1.5));', [('Tint', s.vector('Tint', (.10, .20, .20))), ('K', mk, 'RGB'), ('Grime', s.scalar('Grime', .5)), ('Clear', s.scalar('Opacity', .16))], [('OutA', 'FLOAT1'), ('OutR', 'FLOAT1')])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'OutA', P.MP_OPACITY); s.out(c, 'OutR', P.MP_ROUGHNESS); s.done()
    s = M('M_AK_Leaf', blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, shading_model=unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE, used_with_instanced_static_meshes=True, opacity_mask_clip_value=.4); w = s.n('WorldPosition'); pi = s.pic('Picture', 'T_AK_Leaf_Shrub')
    c = s.code('float v = frac(sin(dot(floor(P.xy / 170), float2(12.98, 78.2))) * 43758.5); float3 C = Pic * Tint * lerp(.75, 1.2, v); C = min(C, .6); Sub = min(C * float3(1.15, 1.25, .45) * .8, .6); OutR = lerp(.45, .8, saturate(v + Pic.g)); return C;', [('Pic', pi, 'RGB'), ('Tint', s.vector('Tint', (1, 1, 1))), ('P', w)], [('Sub', 'FLOAT3'), ('OutR', 'FLOAT1')])
    wi = s.code('float a = sin(T * 1.3 + P.x * .011 + P.y * .017) + .4 * sin(T * 3.1 + P.z * .03); return float3(a, a * .7, 0) * Wind;', [('T', s.n('Time')), ('P', w), ('Wind', s.scalar('Wind', 1.6))])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'Sub', P.MP_SUBSURFACE_COLOR); s.out(pi, 'A', P.MP_OPACITY_MASK); s.out(wi, '', P.MP_WORLD_POSITION_OFFSET); s.out(c, 'OutR', P.MP_ROUGHNESS); s.done()
    s = M('M_AK_Decal', material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT); w = s.n('WorldPosition'); pi = s.pic('Picture', 'T_AK_Graf_DeadAir')
    c = s.code('OutA = A * Fade; return Pic * Tint;', [('Pic', pi, 'RGB'), ('A', pi, 'A'), ('Tint', s.vector('Tint', (1, 1, 1))), ('Fade', s.scalar('Opacity', .94))], [('OutA', 'FLOAT1')])
    e = s.code('return Pic * Light;', [('Pic', pi, 'RGB'), ('Light', s.scalar('Light', 0.0))]); s.out(e, '', P.MP_EMISSIVE_COLOR)  # fresh paint that the street lamps never quite let go dark
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'OutA', P.MP_OPACITY); s.out(s.scalar('Rough', .7), '', P.MP_ROUGHNESS); s.done()
    s = M('M_AK_Facade', used_with_nanite=True); w = s.n('WorldPosition'); pi = s.pic('Picture', 'T_AK_Facade')
    c = s.code('float h = saturate((length(P.xy) - 4000) / Far) ; h = Haze * h + .22 * saturate(1 - (P.z + 1500) / 6000); h = saturate(h); Em = Pic * smoothstep(.5, .9, A) * Lit * (1 - h * .6) + HazeCol * h; return Pic * Tint * (1 - h);', [('Pic', pi, 'RGB'), ('A', pi, 'A'), ('P', w), ('Tint', s.vector('Tint', (.5, .55, .6))), ('Far', s.scalar('HazeDistance', 16000)), ('Haze', s.scalar('Haze', .8)), ('Lit', s.scalar('Windows', 1.2)), ('HazeCol', s.vector('HazeColour', (.012, .010, .013)))], [('Em', 'FLOAT3')])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'Em', P.MP_EMISSIVE_COLOR); s.out(s.n('Constant', r=.8), '', P.MP_ROUGHNESS); s.done()

def profile(name, **kw):
    """How far light travels under the surface before it comes out again, per colour."""
    path = MAT + '/Masters/' + name; a = unreal.load_asset(path) if EAL.does_asset_exist(path) else T.create_asset(name, MAT + '/Masters', unreal.SubsurfaceProfile, unreal.SubsurfaceProfileFactory())
    q = a.get_editor_property('settings')
    for k, v in kw.items(): q.set_editor_property(k, unreal.LinearColor(*v, 1) if isinstance(v, tuple) else v)
    a.set_editor_property('settings', q); EAL.save_asset(path, False); return a
def scattering():
    SP = unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE
    skin = profile('SSP_AK_Skin', enable_burley=True, enable_mean_free_path=True, surface_albedo=(.91, .34, .27), mean_free_path_color=(1.0, .09, .07), mean_free_path_distance=1.27, roughness0=.75, roughness1=1.3, lobe_mix=.85, ior=1.4)
    wax = profile('SSP_AK_Wax', enable_burley=True, enable_mean_free_path=True, surface_albedo=(.93, .86, .70), mean_free_path_color=(1.0, .72, .42), mean_free_path_distance=2.2, transmission_tint_color=(1.0, .75, .45), ior=1.44)
    s = M('M_AK_Skin', used_with_nanite=True, used_with_skeletal_mesh=True, shading_model=SP, subsurface_profile=skin); w, nrm = s.world(); mk = s.masks(w, nrm, 60.0)
    c = s.code('float b = K.g * .6 + K.b * .4; OutR = saturate(Rough + (b - .4) * .22); return clamp(Tint * lerp(1 - Blotch, 1 + Blotch * .4, b) * lerp(1, float3(1.12, .86, .84), Red * K.r), .02, .88);',
        [('Tint', s.vector('Tint', (.62, .37, .27))), ('K', mk, 'RGB'), ('Rough', s.scalar('Rough', .46)), ('Blotch', s.scalar('Blotches', .14)), ('Red', s.scalar('Redness', .6))], [('OutR', 'FLOAT1')])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'OutR', P.MP_ROUGHNESS); s.out(s.n('Constant', r=.35), '', P.MP_SPECULAR); s.out(s.scalar('Scattering', 1), '', P.MP_OPACITY); s.done()
    s = M('M_AK_Wax', used_with_nanite=True, shading_model=SP, subsurface_profile=wax); loc = s.local(s.n('WorldPosition'))
    c = s.code('float2 q = P.xy; Em = Tint * float3(1, .42, .12) * Lit * exp(-max(Top - P.z, 0) / 5.0); OutR = Rough; return clamp(Tint, .02, .88);', [('P', loc), ('Tint', s.vector('Tint', (.86, .78, .60))), ('Lit', s.scalar('FlameGlow', 0)), ('Top', s.scalar('Top', 26)), ('Rough', s.scalar('Rough', .38))], [('Em', 'FLOAT3'), ('OutR', 'FLOAT1')])
    s.out(c, '', P.MP_BASE_COLOR); s.out(c, 'OutR', P.MP_ROUGHNESS); s.out(c, 'Em', P.MP_EMISSIVE_COLOR); s.out(s.scalar('Scattering', 1), '', P.MP_OPACITY); s.done()

if os.environ.get('AK_MASTERS', '1') == '1': masters(); scattering(); second_set()
COL = dict(Lime=(.60, 1.0, .0), Ink=(.022, .024, .026), Bone=(.80, .78, .72), Coral=(1.0, .085, .10), Orange=(1.0, .15, .0), Purple=(.155, .015, 1.0), Blue=(.012, .04, .95), Mint=(.08, 1.0, .46), Slate=(.13, .155, .17), White=(1, 1, 1))
COUNT = [0]
def old(c, k=.60, dark=.50): g = sum(x * y for x, y in zip(c, (.3, .5, .2))); return tuple((x * (1 - k) + (g * .5 + m) * k) * dark for x, m in zip(c, (.15, .13, .11)))
def mi(name, master, folder, tx=None, **kw):
    path = '%s/%s/%s' % (MAT, folder, name); a = unreal.load_asset(path) if EAL.does_asset_exist(path) else T.create_asset(name, MAT + '/' + folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(a, unreal.load_asset(MAT + '/Masters/' + master))
    for k, v in (tx or {}).items():
        MEL.set_material_instance_texture_parameter_value(a, k, tex(v))
        if MEL.get_material_instance_texture_parameter_value(a, k) != tex(v): unreal.log_error('AKMAT texture %s.%s not set' % (name, k))
    for k, v in kw.items():
        if isinstance(v, tuple): MEL.set_material_instance_vector_parameter_value(a, k, unreal.LinearColor(*v, 1) if len(v) == 3 else unreal.LinearColor(*v))
        else:
            MEL.set_material_instance_scalar_parameter_value(a, k, v)
            if abs(MEL.get_material_instance_scalar_parameter_value(a, k) - v) > 1e-4: unreal.log_error('AKMAT scalar %s.%s not set' % (name, k))
    MEL.update_material_instance(a); EAL.save_asset(path, False); COUNT[0] += 1
def st(x): return dict(Colour='T_AK_%s_BC' % x, Normal='T_AK_%s_N' % x, ORM='T_AK_%s_ORM' % x)
S = 'M_AK_Surface'
for n, tint, moss in (('Concrete', (.52, .51, .50), 0), ('Concrete_Dark', (.28, .29, .31), 0), ('Concrete_Mossy', (.44, .45, .42), .7)): mi('MI_AK_' + n, S, 'Concrete', st('Concrete'), Tint=tint, BaseTint=tint, MossAmount=moss, WornColour=(.34, .32, .29), Grime=.9, Leaks=1.0, Wet=.75, PuddleLevel=.64)
for n, tint, moss, gr in (('Pavers', (.50, .49, .48), .1, .8), ('Pavers_Mossy', (.42, .42, .39), .5, .9), ('Pavers_Dark', (.30, .31, .33), .1, .8), ('Pavers_Coral', (.50, .20, .18), .1, .8), ('Pavers_Lime', (.34, .42, .14), .1, .8)): mi('MI_AK_' + n, S, 'Concrete', st('Pavers'), Tint=tint, MossAmount=moss, Grime=gr, Wet=1.0, PuddleLevel=.56)
for c in COL:
    if c == 'White': continue
    mi('MI_AK_Plaster_' + c, S, 'Plaster', st('Plaster'), Tint=old(COL[c]), BaseTint=(.55, .52, .48), Leaks=.9); mi('MI_AK_Metal_' + c, S, 'Metal', st('Metal'), Tint=old(COL[c], .35, .75), Grime=.8, RoughScale=.9, WornMetal=.95, WornColour=(.40, .30, .22), EdgeWear=.9, Scratches=.5)
    mi('MI_AK_Plaster_%s_Filthy' % c, S, 'Plaster', st('Plaster'), Tint=old(COL[c], .72, .42), BaseTint=(.42, .39, .35), Grime=1.0, Leaks=1.0, MossAmount=.35); mi('MI_AK_Metal_%s_Clean' % c, S, 'Metal', st('Metal'), Tint=COL[c], Grime=.15, Leaks=.1, EdgeWear=.3, RoughScale=.7)
    mi('MI_AK_Shell_' + c, S, 'Shell', st('Metal'), Tint=old(COL[c], .50, .55), Grime=.8, Leaks=.6, EdgeWear=.55, WornColour=tuple(min(1, x * .6 + .22) for x in COL[c]), Tile=.5, RoughScale=.8)
mi('MI_AK_Asphalt', S, 'Concrete', st('Asphalt'), Tint=(1.7, 1.7, 1.75), SunBleach=0.0, Grime=.3); mi('MI_AK_Asphalt_Wet', S, 'Concrete', st('Asphalt'), Tint=(1.7, 1.7, 1.75), SunBleach=0.0, Grime=.5, Wet=1.0, PuddleLevel=.51)
mi('MI_AK_NightSky', 'M_AK_NightSky', 'Backdrop'); mi('MI_AK_Imposter', 'M_AK_Imposter', 'Backdrop')
for n, tint in (('Ink', (.055, .058, .062)), ('Gun', (.085, .092, .098)), ('Rust', (.16, .078, .042)), ('Tin', (.20, .21, .22))): mi('MI_AK_Trim_' + n, S, 'Metal', st('Trims'), Tint=tint, BaseTint=(.34, .33, .31), Grime=.7, Leaks=.5, EdgeWear=.9, WornMetal=.9, WornColour=(.30, .27, .24), RoughScale=1.0, DetailAmount=.25)  # the trim sheet, painted
mi('MI_AK_Steam', 'M_AK_Steam', 'Slum', Amount=.045); mi('MI_AK_Steam_Warm', 'M_AK_Steam', 'Slum', Tint=(1, .52, .22), Amount=.07)
for t, tint in (('Mirror', (.05, .75, 1)), ('Lung', (1, .35, .08)), ('Udon', (1, .35, .08)), ('Tatt', (1, .06, .42))): mi('MI_AK_Holo_' + t, 'M_AK_Holo', 'Signage', dict(Picture='T_AK_Neo_' + t), Tint=tint)
for n, tint, worn in (('Gun', (.060, .066, .070), (.24, .24, .23)), ('Olive', (.100, .105, .062), (.26, .22, .15))): mi('MI_AK_Metal_' + n, S, 'Metal', st('Metal'), Tint=tint, Grime=.7, Leaks=.9, Tile=2.0, RoughScale=.8, WornMetal=.9, WornColour=worn, EdgeWear=1.0, Scratches=.55)  # what the garrison brought
mi('MI_AK_Brushed_Steel', 'M_AK_Brushed', 'Metal'); mi('MI_AK_Brushed_Brass', 'M_AK_Brushed', 'Metal', Tint=(1.35, 1.0, .52))
for c in ('Lime', 'Coral', 'Orange', 'Bone', 'Slate'): mi('MI_AK_Cloth_Plain_' + c, 'M_AK_Cloth', 'Cloth', Tint=tuple(min(.85, x) for x in COL[c]), UsePicture=0.0, WidthCm=400.0, FrayedEnd=.6, FrayCm=10.0, Light=0.0)
# ---- the slum: rust, soot, wood, rubbish, fuel
for n, tint, kw in (('Rust', (.20, .095, .050), dict(WornColour=(.30, .13, .06), EdgeWear=1.0)), ('Soot', (.035, .030, .028), dict(WornColour=(.16, .08, .05), Soak=.3)), ('Tin', (.20, .215, .22), dict(WornColour=(.26, .13, .07), Scratches=.6)), ('Fuel', (.42, .035, .015), dict(WornColour=(.30, .16, .09)))): mi('MI_AK_Metal_' + n, S, 'Metal', st('Metal'), Tint=tint, Grime=1.0, Leaks=1.0, WornMetal=.6, **kw)
mi('MI_AK_Wood', S, 'Slum', st('Canvas'), Tint=(.15, .092, .052), BaseTint=(.15, .092, .052), Tile=.4, Grime=.9, EdgeWear=.4, WornColour=(.24, .16, .10)); mi('MI_AK_Bag', S, 'Slum', st('Concrete'), Tint=(.030, .031, .035), BaseTint=(.030, .031, .035), RoughScale=.38, EdgeWear=0.0, Mud=0.0, Soak=1.0); mi('MI_AK_Bag_Blue', S, 'Slum', st('Concrete'), Tint=(.03, .07, .13), BaseTint=(.03, .07, .13), RoughScale=.4, EdgeWear=0.0, Mud=0.0, Soak=1.0)
mi('MI_AK_Bedding', S, 'Slum', st('Canvas'), Tint=(.33, .30, .25), BaseTint=(.33, .30, .25), Grime=1.0, Soak=0.0); mi('MI_AK_Blanket', S, 'Slum', st('Canvas'), Tint=(.15, .055, .05), BaseTint=(.15, .055, .05), Grime=.8, Soak=0.0); mi('MI_AK_Bear', S, 'Slum', st('Canvas'), Tint=(.26, .13, .06), BaseTint=(.26, .13, .06), Tile=3.0, Soak=.3); mi('MI_AK_Rain', 'M_AK_Rain', 'Slum'); mi('MI_AK_Flowers', S, 'Slum', st('Canvas'), Tint=(.42, .02, .03), BaseTint=(.42, .02, .03), Soak=.3)
for t in TEX:
    if '_Banner_' in t: mi('MI_AK_Cloth_' + t.split('_')[-1], 'M_AK_Cloth', 'Cloth', dict(Picture=t))
for c, v in (('Teal', (.04, .85, .75)), ('Violet', (.45, .10, 1.0))): mi('MI_AK_Fungus_' + c, 'M_AK_Fungus', 'Glow', Tint=v, Strength=1.4 if c == 'Teal' else .8)
mi('MI_AK_Dust', 'M_AK_Dust', 'Glow')
mi('MI_AK_Rubber', S, 'Metal', st('Concrete'), Tint=(.05, .05, .055), BaseTint=(.05, .05, .055), EdgeWear=0.0, Tile=3.0); mi('MI_AK_Soil', S, 'Concrete', st('Concrete'), Tint=(.16, .11, .07), BaseTint=(.14, .10, .06), MossAmount=1.0, Tile=3.0, EdgeWear=0.0)
MURALS = ('Glitch', 'Loud', 'Wake', 'Nine', 'Fly', 'NoGods', 'Cat', 'Grin', 'Hand', 'Runner')  # make_graffiti.py
for g, base, size in (('DeadAir', 'Bone', (.98, .49)), ('Static', 'Slate', (.98, .49)), ('Louder', 'Bone', (.98, .49)), ('Khz', 'Purple', (.98, .49)), ('TvHead', 'Slate', (.8, .8)), ('Eye', 'Bone', (.85, .85)), ('Tags', 'Bone', (.98, .49)), ('NoSignal', 'Ink', (.98, .49)), ('Splash', 'Bone', (.85, .85)), ('Crown', 'Mint', (.9, .45)), ('Mama', 'Slate', (.8, .4)), ('Water', 'Bone', (.95, .47)), ('Who', 'Slate', (.95, .47)), ('Rent', 'Bone', (.95, .47)), ('Run', 'Ink', (.9, .45)), ('Still', 'Slate', (.98, .49)), ('Niko', 'Slate', (.92, .92))) + tuple((g, 'Ink' if i % 2 else 'Slate', (.98, .49)) for i, g in enumerate(MURALS)):
    mi('MI_AK_Wall_Graf_' + g, 'M_AK_SurfaceGraffiti', 'WallGraffiti', dict(st('Plaster'), Graffiti='T_AK_Graf_' + g), Tint=old(COL[base], .72, .42), BaseTint=(.42, .39, .35), Grime=1.0, Leaks=1.0, GraffitiSize=(size[0], size[1], 0), GraffitiCentre=(.5, .50, 0))
    mi('MI_AK_Concrete_Graf_' + g, 'M_AK_SurfaceGraffiti', 'WallGraffiti', dict(st('Concrete'), Graffiti='T_AK_Graf_' + g), Tint=(.50, .49, .48), BaseTint=(.50, .49, .48), Leaks=.9, GraffitiSize=(size[0], size[1], 0), GraffitiCentre=(.5, .50, 0))
    mi('MI_AK_Decal_Graf_' + g, 'M_AK_Decal', 'Decals', dict(Picture='T_AK_Graf_' + g), **(dict(Tint=(.80, .78, .76), Light=.42, Rough=.55) if g in MURALS else dict(Tint=(.55, .53, .50))))
for n, tint in (('Fair', (.72, .47, .37)), ('Tan', (.56, .34, .23)), ('Brown', (.30, .16, .10)), ('Dark', (.13, .070, .045))): mi('MI_AK_Skin_' + n, 'M_AK_Skin', 'Skin', Tint=tint)
for n, tint in (('Ivory', (.86, .78, .60)), ('Coral', (.80, .10, .10)), ('Lime', (.50, .78, .08))): mi('MI_AK_Wax_' + n, 'M_AK_Wax', 'Wax', Tint=tint, FlameGlow=.5)
for c in ('Lime', 'Coral', 'Purple', 'Orange', 'Bone'): mi('MI_AK_Vinyl_' + c, 'M_AK_Vinyl', 'Vinyl', Tint=COL[c])
for t in TEX:
    if '_Sign_' in t or '_Board_' in t or '_Blade_' in t or '_Banner_' in t: mi('MI' + t[1:], 'M_AK_Sign', 'Signage', dict(Picture=t), Light=.55 if '_Blade_' in t else .02, Tint=(.62, .60, .54) if '_Mil' in t else (.26, .25, .23), Grime=1.0)
    if '_Neo_' in t: mi('MI' + t[1:], 'M_AK_Sign', 'Signage', dict(Picture=t), Light=.7 if t.endswith(('Fine', 'God')) else 2.0, Grime=.35, Flicker=1.0 if t.endswith(('Hotel', 'Debt')) else 0.0)
    if '_Win_' in t: mi('MI' + t[1:], 'M_AK_Sign', 'Signage', dict(Picture=t), Light=1.1, Grime=.8)
    if t in ('T_AK_Tape', 'T_AK_Photo_Wall'): mi('MI' + t[1:], 'M_AK_Sign', 'Signage', dict(Picture=t), Light=0.0)
    if '_Mark_' in t: mi('MI_AK_Decal' + t[4:], 'M_AK_Decal', 'Decals', dict(Picture=t), Rough=.22 if t.endswith(('Blood', 'Drag')) else .8)
    if '_Poster_' in t: mi('MI_AK_Decal' + t[4:], 'M_AK_Decal', 'Decals', dict(Picture=t))
    if '_Screen_' in t: mi('MI' + t[1:], 'M_AK_Screen', 'Signage', dict(Picture=t), **(dict(Drift=(.37, .61, 0)) if 'Static' in t else {}))
    if '_Sten_' in t:
        for c in (('White', 'Ink') if 'Leak' not in t and 'Stain' not in t else ('Ink',)) + (('Lime', 'Orange') if 'Hazard' in t or 'Arrow' in t or 'Crosses' in t else ()): mi('MI_AK_Decal' + t[4:] + '_' + c, 'M_AK_Decal', 'Decals', dict(Picture=t), Tint=(.10, .075, .045) if 'Leak' in t or 'Stain' in t else tuple(x * .40 + .04 for x in COL[c]), Opacity=.7)
for c, k in (('Lime', 7), ('Coral', 7), ('Purple', 12), ('Mint', 6), ('Orange', 7), ('White', 9)): mi('MI_AK_Glow_' + c, 'M_AK_Glow', 'Glow', Tint=(1, .86, .68) if c == 'White' else COL[c], Strength=float(k))
mi('MI_AK_Glow_Sodium', 'M_AK_Glow', 'Glow', Tint=(1, .46, .13), Strength=16.0); mi('MI_AK_Glow_Sick', 'M_AK_Glow', 'Glow', Tint=(.62, 1, .55), Strength=9.0, Flicker=1.0); mi('MI_AK_Glow_Ember', 'M_AK_Glow', 'Glow', Tint=(1, .16, .02), Strength=9.0); mi('MI_AK_Glow_Cyan', 'M_AK_Glow', 'Glow', Tint=(.04, .75, 1), Strength=8.0)
mi('MI_AK_Glass', 'M_AK_Glass', 'Glass'); mi('MI_AK_Glass_Lime', 'M_AK_Glass', 'Glass', Tint=(.35, .7, .0), Opacity=.3)
for a, t in (('Ivy', 'Ivy'), ('Shrub', 'Shrub'), ('Grass', 'Grass')): mi('MI_AK_Leaf_' + a, 'M_AK_Leaf', 'Foliage', dict(Picture='T_AK_Leaf_' + t), Tint=(.55, .60, .50), Wind=.7 if a == 'Ivy' else 1.6)
mi('MI_AK_Leaf_Shrub_Dry', 'M_AK_Leaf', 'Foliage', dict(Picture='T_AK_Leaf_Shrub'), Tint=(.42, .24, .12)); mi('MI_AK_Facade', 'M_AK_Facade', 'Backdrop', Tint=(.10, .11, .13), Windows=1.1); mi('MI_AK_Facade_Dark', 'M_AK_Facade', 'Backdrop', Tint=(.05, .055, .07), Windows=1.7)
IDX = {p.split('/')[-1].split('.')[0]: p.split('.')[0] for p in EAL.list_assets(MAT, True, False)}
base = dict(Surface='MI_AK_Plaster_Bone', Trim='MI_AK_Trim_Ink', Accent='MI_AK_Metal_Lime', Glass='MI_AK_Glass', Glow='MI_AK_Glow_White', Sign='MI_AK_Sign_DeadAir', Leaf='MI_AK_Leaf_Shrub', Rubber='MI_AK_Rubber', Soil='MI_AK_Soil', Facade='MI_AK_Facade', Wax='MI_AK_Wax_Ivory', Fungus='MI_AK_Fungus_Teal', Dust='MI_AK_Dust', Rain='MI_AK_Rain', Holo='MI_AK_Holo_Mirror', Steam='MI_AK_Steam', Imposter='MI_AK_Imposter')
special = {'Barricade': dict(Surface='MI_AK_Metal_Rust', Accent='MI_AK_Metal_Tin', Trim='MI_AK_Trim_Tin', Soil='MI_AK_Wood'), 'ShackRow': dict(Surface='MI_AK_Metal_Rust', Accent='MI_AK_Metal_Tin', Trim='MI_AK_Trim_Rust', Soil='MI_AK_Wood', Sign='MI_AK_Win_Tv', Rubber='MI_AK_Cloth_Plain_Coral'), 'CarWreck': dict(Surface='MI_AK_Metal_Soot', Accent='MI_AK_Metal_Rust', Trim='MI_AK_Metal_Soot', Soil='MI_AK_Metal_Rust'), 'TrashPile': dict(Rubber='MI_AK_Bag', Accent='MI_AK_Bag_Blue', Soil='MI_AK_Wood', Trim='MI_AK_Trim_Tin'),
    'FuelBarrel': dict(Surface='MI_AK_Metal_Fuel', Accent='MI_AK_Metal_Orange'), 'FireDrum': dict(Surface='MI_AK_Metal_Soot', Glow='MI_AK_Glow_Ember', Soil='MI_AK_Wood'), 'StreetLamp': dict(Surface='MI_AK_Metal_Slate', Glow='MI_AK_Glow_Sodium'), 'Fusebox': dict(Surface='MI_AK_Metal_Slate', Glow='MI_AK_Glow_Orange'), 'Laundry': dict(Rubber='MI_AK_Cloth_Plain_Bone', Accent='MI_AK_Cloth_Plain_Coral', Sign='MI_AK_Cloth_Plain_Slate'), 'Tarp': dict(Rubber='MI_AK_Cloth_Plain_Slate', Soil='MI_AK_Wood'), 'ACUnit': dict(Surface='MI_AK_Metal_Tin', Accent='MI_AK_Metal_Ink'), 'Mattress': dict(Surface='MI_AK_Bedding', Rubber='MI_AK_Blanket', Accent='MI_AK_Bedding'), 'Tent': dict(Rubber='MI_AK_Bag_Blue', Accent='MI_AK_Blanket'),
    'Belongings': dict(Surface='MI_AK_Shell_Slate', Trim='MI_AK_Trim_Rust', Soil='MI_AK_Wood', Accent='MI_AK_Blanket', Sign='MI_AK_Photo_Wall', Rubber='MI_AK_Bag'), 'Bear': dict(Accent='MI_AK_Bear', Soil='MI_AK_Bedding'), 'Shrine': dict(Soil='MI_AK_Wood', Sign='MI_AK_Photo_Wall', Trim='MI_AK_Trim_Rust', Glow='MI_AK_Glow_Orange', Leaf='MI_AK_Metal_Slate', Accent='MI_AK_Flowers'), 'Tape': dict(Sign='MI_AK_Tape'), 'AK_Window': dict(Sign='MI_AK_Win_Argue', Surface='MI_AK_Concrete', Trim='MI_AK_Trim_Rust'), 'Floor': dict(Surface='MI_AK_Pavers'), 'Block': dict(Surface='MI_AK_Concrete'), 'Ramp': dict(Surface='MI_AK_Concrete', Accent='MI_AK_Metal_Orange'), 'Stairs': dict(Surface='MI_AK_Concrete', Accent='MI_AK_Metal_Orange'), 'Pillar': dict(Surface='MI_AK_Concrete', Accent='MI_AK_Metal_Orange'), 'Parapet': dict(Surface='MI_AK_Concrete'), 'Barrier': dict(Surface='MI_AK_Concrete', Trim='MI_AK_Trim_Gun', Glow='MI_AK_Glow_Orange'),
    'WallRun': dict(Surface='MI_AK_Metal_Ink', Sign='MI_AK_Board_Chevron'), 'Case_': dict(Surface='MI_AK_Shell_Coral', Accent='MI_AK_Metal_Ink', Trim='MI_AK_Trim_Gun', Glow='MI_AK_Glow_Mint'), 'Container': dict(Surface='MI_AK_Metal_Purple'), 'Inflatable': dict(Surface='MI_AK_Vinyl_Lime'), 'Planter': dict(Surface='MI_AK_Concrete_Mossy', Accent='MI_AK_Metal_Bone'), 'CRT': dict(Surface='MI_AK_Shell_Bone', Glow='MI_AK_Screen_Static'), 'Server': dict(Surface='MI_AK_Metal_Slate', Glow='MI_AK_Glow_Mint'),
    'HVAC': dict(Surface='MI_AK_Brushed_Steel', Accent='MI_AK_Metal_Orange'), 'Duct': dict(Surface='MI_AK_Brushed_Steel'), 'Pipes': dict(Surface='MI_AK_Metal_Coral'), 'Mast': dict(Accent='MI_AK_Metal_Coral', Glow='MI_AK_Glow_Coral', Surface='MI_AK_Metal_Bone'), 'Dish': dict(Surface='MI_AK_Brushed_Steel'), 'Vending': dict(Surface='MI_AK_Shell_Purple', Glow='MI_AK_Screen_Hello'), 'Bench': dict(Accent='MI_AK_Metal_Orange'), 'Awning': dict(Rubber='MI_AK_Cloth_Plain_Lime'), 'Neon': dict(Glow='MI_AK_Glow_Coral'),
    'Mega': dict(Glow='MI_AK_Glow_Cyan'), 'Rail_': dict(Surface='MI_AK_Metal_Slate', Glow='MI_AK_Glow_Cyan'), 'RailPylon': dict(Surface='MI_AK_Concrete_Dark', Glow='MI_AK_Glow_Coral'), 'Train': dict(Surface='MI_AK_Metal_Bone', Glow='MI_AK_Glow_Sodium', Accent='MI_AK_Metal_Coral'), 'Flyer': dict(Surface='MI_AK_Metal_Ink', Glow='MI_AK_Glow_Cyan', Accent='MI_AK_Glow_Coral'), 'Billboard': dict(Sign='MI_AK_Neo_Orbit', Glow='MI_AK_Glow_Cyan'),
    'CoverWall': dict(Glow='MI_AK_Glow_Orange'), 'Mil_': dict(Surface='MI_AK_Metal_Gun', Trim='MI_AK_Trim_Gun', Accent='MI_AK_Metal_Orange', Glow='MI_AK_Glow_Orange', Sign='MI_AK_Sign_Mil1', Rubber='MI_AK_Rubber'), 'Candles': dict(Glow='MI_AK_Glow_Orange'), 'Blade': dict(Sign='MI_AK_Blade_Radio'), 'Screen': dict(Sign='MI_AK_Screen_Bars'), 'Banner': dict(Sign='MI_AK_Cloth_TuneIn'), 'Ivy': dict(Leaf='MI_AK_Leaf_Ivy'), 'Grass': dict(Leaf='MI_AK_Leaf_Grass')}
bad = 0
for p in EAL.list_assets(ROOT + '/Meshes', True, False):
    m = unreal.load_asset(p.split('.')[0]); n = m.get_name(); use = dict(base)
    for k, v in special.items():
        if k in n: use.update(v)
    slots = [str(x.get_editor_property('material_slot_name')) for x in m.get_editor_property('static_materials')]
    for i, sl in enumerate(slots):
        a = unreal.load_asset(IDX[use[sl]]); m.set_material(i, a)
        if m.get_material(i) != a: bad += 1
    if not {'Glass', 'Dust', 'Rain', 'Holo', 'Steam', 'Imposter'} & set(slots) and ('Leaf' not in slots or 'Shrine' in n):
        ns = m.get_editor_property('nanite_settings'); ns.set_editor_property('enabled', True); m.set_editor_property('nanite_settings', ns)
    EAL.save_asset(p.split('.')[0], False)
unreal.log('AKCHECK instances %d, mesh slots wrong %d' % (COUNT[0], bad))
