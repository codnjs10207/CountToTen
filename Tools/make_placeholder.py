"""임시 3D 방과 임시 이레의 메시, 카툰 재질을 /Game/Placeholder에 만든다.

UnrealEditor-Cmd CountToTen.uproject -run=pythonscript -script=<이 파일의 절대 경로>
    -EnablePlugins=PythonScriptPlugin,GeometryScripting
"""
import math
import unreal

ROOT = "/Game/Placeholder"
prim = unreal.GeometryScript_Primitives
OPTIONS = unreal.GeometryScriptPrimitiveOptions()
IDENTITY = unreal.Transform()


def save_mesh(name, build):
    path = f"{ROOT}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    mesh = unreal.DynamicMesh()
    build(mesh)
    unreal.GeometryScript_Normals.compute_split_normals(
        mesh, unreal.GeometryScriptSplitNormalsOptions(), unreal.GeometryScriptCalculateNormalsOptions())
    options = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.enable_collision = False
    options.enable_recompute_tangents = True
    unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, options)
    assert unreal.EditorAssetLibrary.save_asset(path, False), path


def circle(radius, sides=10, squash=1.0):
    return [unreal.Vector2D(math.cos(a) * radius, math.sin(a) * radius * squash)
            for a in (2 * math.pi * i / sides for i in range(sides))]


def curve(points, steps=14):
    """점들을 지나는 부드러운 곡선"""
    out = []
    padded = [points[0]] + points + [points[-1]]
    for i in range(1, len(padded) - 2):
        a, b, c, d = padded[i - 1:i + 3]
        for s in range(steps):
            t = s / steps
            out.append(unreal.Vector(*(
                0.5 * (2 * b[k] + (c[k] - a[k]) * t + (2 * a[k] - 5 * b[k] + 4 * c[k] - d[k]) * t * t
                       + (3 * b[k] - a[k] - 3 * c[k] + d[k]) * t ** 3) for k in range(3))))
    out.append(unreal.Vector(*points[-1]))
    return out


def tube(mesh, points, radius, start=1.0, end=1.0, sides=10, squash=1.0, loop=False):
    prim.append_simple_swept_polygon(mesh, OPTIONS, IDENTITY, circle(radius, sides, squash), curve(points),
                                     loop, True, start, end, 0.0, 1.0)


def revolve(mesh, profile, degrees=360.0, steps=32, yaw=0.0):
    options = unreal.GeometryScriptRevolveOptions()
    options.revolve_degrees = degrees
    options.degree_offset = yaw
    prim.append_revolve_path(mesh, OPTIONS, IDENTITY, [unreal.Vector2D(r, z) for r, z in profile],
                             options, steps, True)


def cube(mesh):
    prim.append_box(mesh, OPTIONS, IDENTITY, 100, 100, 100, 0, 0, 0, unreal.GeometryScriptPrimitiveOriginMode.CENTER)


def ball(mesh):
    prim.append_sphere_lat_long(mesh, OPTIONS, IDENTITY, 50, 16, 24, unreal.GeometryScriptPrimitiveOriginMode.CENTER)


def limb(mesh):
    """+X로 뻗은 길이 27의 팔 토막"""
    tube(mesh, [(0, 0, 0), (9, 0, 0), (18, 0, 0), (27, 0, 0)], 4.2, 1.0, 0.72)


def link(mesh):
    pts = [(math.cos(a) * 2.2 + (3.0 if math.cos(a) > 0 else -3.0), math.sin(a) * 2.6, 0)
           for a in (2 * math.pi * i / 16 + 0.01 for i in range(16))]
    prim.append_simple_swept_polygon(mesh, OPTIONS, IDENTITY, circle(0.85, 6), [unreal.Vector(*p) for p in pts],
                                     True, False, 1.0, 1.0, 0.0, 1.0)


def padlock(mesh):
    revolve(mesh, [(0, -5), (4.9, -5), (5.4, -4.4), (5.4, 3.6), (4.9, 4.2), (0, 4.2)])
    tube(mesh, [(0, -3.4, 3), (0, -3.4, 7), (0, -2, 9.6), (0, 0, 10.4), (0, 2, 9.6), (0, 3.4, 7), (0, 3.4, 3)], 0.95)


def body(mesh):
    revolve(mesh, [(0, 0), (44, 0), (40, 12), (31, 45), (24, 78), (19, 92), (14, 103), (15.5, 114), (18, 124),
                   (17.5, 132), (12, 139), (6, 143), (5.4, 152), (0, 152)], steps=40)


def hair_back(mesh):
    # 얼굴 쪽(+X)만 트인 긴 머리
    revolve(mesh, [(0, 28), (7, 27), (12, 22), (14.5, 13), (15, 2), (17, -14), (22, -40), (27, -70), (28, -92),
                   (22, -108), (18, -109), (22, -90), (20, -60), (14, -20), (12.6, 4), (0, 6)],
            degrees=228.0, steps=28, yaw=66.0)


def hair_front(mesh):
    # 정수리를 덮는 앞머리
    for y, tip in ((-8.5, 9), (-5, 12), (-1.5, 9.5), (2, 13), (5.5, 10), (9, 8)):
        tube(mesh, [(0, y * 0.25, 27.5), (8, y * 0.7, 24), (12.6, y, 17), (12.4, y * 1.12, tip)], 3.6, 1.0, 0.12, 8, 0.6)


def hair_side(mesh):
    for side in (-1, 1):
        tube(mesh, [(1, side * 3, 27), (6, side * 10.5, 21), (8.5, side * 12.8, 6), (10, side * 12.5, -14),
                    (12, side * 13.5, -36), (10, side * 16, -58)], 3.8, 1.0, 0.1, 8, 0.6)
        tube(mesh, [(0, side * 3, 27), (1, side * 12, 20), (2, side * 15, 2), (4, side * 18, -24),
                    (2, side * 25, -56), (0, side * 24, -84)], 4.4, 1.0, 0.1, 8, 0.6)


def horn_long(mesh):
    tube(mesh, [(0, 8, 21), (0, 18, 24), (-1, 25, 31), (-1, 26, 41), (0, 20, 50)], 4.6, 1.0, 0.06, 12)


def horn_broken(mesh):
    tube(mesh, [(0, -8, 21), (0, -12, 23.5), (0, -16, 26.5)], 4.4, 1.0, 0.82, 7)


def ring(mesh):
    prim.append_torus(mesh, OPTIONS, IDENTITY, unreal.GeometryScriptRevolveOptions(), 100, 1.2, 72, 6,
                      unreal.GeometryScriptPrimitiveOriginMode.CENTER)


def mouth(mesh):
    tube(mesh, [(-0.6, -3.2, 0.7), (0, -1.6, 0), (0.1, 0, -0.2), (0, 1.6, 0), (-0.6, 3.2, 0.7)], 0.34, 1.0, 1.0, 6)


def node(mat, cls, x, y, **props):
    n = unreal.MaterialEditingLibrary.create_material_expression(mat, cls, x, y)
    for key, value in props.items():
        n.set_editor_property(key, value)
    return n


def new_material(name):
    path = f"{ROOT}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT, unreal.Material, unreal.MaterialFactoryNew())


def finish(mat):
    unreal.MaterialEditingLibrary.recompile_material(mat)
    assert unreal.EditorAssetLibrary.save_asset(mat.get_path_name(), False)


def solid():
    lib, mp = unreal.MaterialEditingLibrary, unreal.MaterialProperty
    mat = new_material("M_Solid")
    mat.set_editor_property("two_sided", True)
    unreal.MaterialEditingLibrary.set_material_usage(mat, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    color = node(mat, unreal.MaterialExpressionVectorParameter, -500, 0, parameter_name="Color",
                 default_value=unreal.LinearColor(0.5, 0.5, 0.5, 1))
    glow = node(mat, unreal.MaterialExpressionScalarParameter, -500, 250, parameter_name="Glow", default_value=0.0)
    mul = node(mat, unreal.MaterialExpressionMultiply, -250, 200)
    lib.connect_material_expressions(color, "", mul, "A")
    lib.connect_material_expressions(glow, "", mul, "B")
    lib.connect_material_property(color, "", mp.MP_BASE_COLOR)
    lib.connect_material_property(mul, "", mp.MP_EMISSIVE_COLOR)
    lib.connect_material_property(node(mat, unreal.MaterialExpressionConstant, -250, 350, r=1.0), "", mp.MP_ROUGHNESS)
    lib.connect_material_property(node(mat, unreal.MaterialExpressionConstant, -250, 450, r=0.0), "", mp.MP_SPECULAR)
    finish(mat)


TOON = """
float2 uv = GetDefaultSceneTextureUV(Parameters, 14);
float2 px = View.BufferSizeAndInvSize.zw * max(View.ViewSizeAndInvSize.y / 900.0, 1.0);
// 빛의 세기만 세 단계로 나누고 색은 그대로 둔다.
float base = max(dot(Base.rgb, float3(0.3, 0.6, 0.1)), 0.004);
float lum = max(dot(Scene.rgb, float3(0.3, 0.6, 0.1)), 0.0001);
float light = lum / base;
float band = 0.05 + 0.19 * smoothstep(0.08, 0.12, light) + 0.56 * smoothstep(0.38, 0.46, light);
band = lerp(band, light, smoothstep(1.6, 2.4, light));
float3 color = Scene.rgb * (band / light);
// 깊이와 노멀이 꺾이는 곳에 먹선
float2 o[4] = { float2(1, 0), float2(-1, 0), float2(0, 1), float2(0, -1) };
float dz = 0, dn = 0;
for (int i = 0; i < 4; ++i)
{
    float2 at = uv + o[i] * px;
    dz += SceneTextureLookup(at, 1, false).r - Depth.r;
    dn += 1 - saturate(dot(SceneTextureLookup(at, 8, false).xyz, Normal.xyz));
}
float edge = max(step(0.02 * Depth.r + 1.0, abs(dz)), step(0.55, dn));
return lerp(color, float3(0.006, 0.003, 0.008), edge * 0.92);
"""


def toon():
    lib, mp = unreal.MaterialEditingLibrary, unreal.MaterialProperty
    mat = new_material("M_Toon")
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM)
    custom = node(mat, unreal.MaterialExpressionCustom, -300, 0, code=TOON,
                  output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs, sources = [], []
    for index, (name, texture) in enumerate((("Scene", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0),
                                             ("Base", unreal.SceneTextureId.PPI_BASE_COLOR),
                                             ("Depth", unreal.SceneTextureId.PPI_SCENE_DEPTH),
                                             ("Normal", unreal.SceneTextureId.PPI_WORLD_NORMAL))):
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
        sources.append((name, node(mat, unreal.MaterialExpressionSceneTexture, -700, index * 200, scene_texture_id=texture)))
    custom.set_editor_property("inputs", inputs)
    for name, source in sources:
        assert lib.connect_material_expressions(source, "Color", custom, name), name
    lib.connect_material_property(custom, "", mp.MP_EMISSIVE_COLOR)
    finish(mat)


for mesh_name, builder in {"SM_Cube": cube, "SM_Ball": ball, "SM_Limb": limb, "SM_Link": link, "SM_Lock": padlock,
                           "SM_Body": body, "SM_HairBack": hair_back, "SM_HairFront": hair_front, "SM_HairSide": hair_side,
                           "SM_HornLong": horn_long, "SM_HornBroken": horn_broken, "SM_Ring": ring,
                           "SM_Mouth": mouth}.items():
    save_mesh(mesh_name, builder)
solid()
toon()
unreal.log("CTT placeholder done")
