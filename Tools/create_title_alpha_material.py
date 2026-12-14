import unreal

OUT_WATERMARK = "/Game/Art/Invasion/M_TitleAlphaCapture"
OUT_CLOUD = "/Game/Art/Invasion/M_TitleStormCloudAlt"
TEX = "/Game/Art/Invasion/T_InvasionCloud.T_InvasionCloud"

tools = unreal.AssetToolsHelpers.get_asset_tools()

def fresh(path, name):
    if unreal.load_asset(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    return tools.create_asset(name, "/Game/Art/Invasion", unreal.Material, unreal.MaterialFactoryNew())

# --- Watermark: alpha = (1 - A) * Saturate(edge / Feather). Capture stores
# --- inv opacity in A, so (1-A) is the real opacity: empty sky is 0 everywhere.
# --- Multiplying by the feather ramp fades every pixel to transparent at the
# --- border. (Max would make the whole interior opaque - the old rectangle.)
mat = fresh(OUT_WATERMARK, "M_TitleAlphaCapture")
mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("two_sided", True)

sample = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -800, 0)
sample.set_editor_property("parameter_name", "SceneTexture")

inv = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -480, 120)
unreal.MaterialEditingLibrary.connect_material_expressions(sample, "A", inv, "")

# Feather ramp from TexCoord: edge = min(U, 1-U, V, 1-V); alpha = edge / Feather
texcoord = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -800, 320)
# U component
comp_u = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -640, 300)
comp_u.set_editor_property("r", True); comp_u.set_editor_property("g", False)
comp_u.set_editor_property("b", False); comp_u.set_editor_property("a", False)
unreal.MaterialEditingLibrary.connect_material_expressions(texcoord, "", comp_u, "")
one_u = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -480, 300)
unreal.MaterialEditingLibrary.connect_material_expressions(comp_u, "", one_u, "")
min_u = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionMin, -300, 300)
unreal.MaterialEditingLibrary.connect_material_expressions(comp_u, "", min_u, "A")
unreal.MaterialEditingLibrary.connect_material_expressions(one_u, "", min_u, "B")
# V component
comp_v = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -640, 460)
comp_v.set_editor_property("r", False); comp_v.set_editor_property("g", True)
comp_v.set_editor_property("b", False); comp_v.set_editor_property("a", False)
unreal.MaterialEditingLibrary.connect_material_expressions(texcoord, "", comp_v, "")
one_v = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -480, 460)
unreal.MaterialEditingLibrary.connect_material_expressions(comp_v, "", one_v, "")
min_v = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionMin, -300, 460)
unreal.MaterialEditingLibrary.connect_material_expressions(comp_v, "", min_v, "A")
unreal.MaterialEditingLibrary.connect_material_expressions(one_v, "", min_v, "B")
edge = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionMin, -120, 380)
unreal.MaterialEditingLibrary.connect_material_expressions(min_u, "", edge, "A")
unreal.MaterialEditingLibrary.connect_material_expressions(min_v, "", edge, "B")

feather = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -800, 600)
feather.set_editor_property("parameter_name", "Feather")
feather.set_editor_property("default_value", 0.045)
div = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionDivide, 60, 380)
unreal.MaterialEditingLibrary.connect_material_expressions(edge, "", div, "A")
unreal.MaterialEditingLibrary.connect_material_expressions(feather, "", div, "B")
saturate = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionSaturate, 200, 380)
unreal.MaterialEditingLibrary.connect_material_expressions(div, "", saturate, "")

mx = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionMultiply, 360, 240)
unreal.MaterialEditingLibrary.connect_material_expressions(inv, "", mx, "A")
unreal.MaterialEditingLibrary.connect_material_expressions(saturate, "", mx, "B")

unreal.MaterialEditingLibrary.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
unreal.MaterialEditingLibrary.connect_material_property(mx, "", unreal.MaterialProperty.MP_OPACITY)
unreal.EditorAssetLibrary.save_loaded_asset(mat)
unreal.log("TITLE_ALPHA_WATERMARK_OK " + OUT_WATERMARK)

# --- Cloud: unlit translucent, texture RGB tinted by Color param, opacity from texture A.
cloud = fresh(OUT_CLOUD, "M_TitleStormCloudAlt")
cloud.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
cloud.set_editor_property("two_sided", True)
cloud.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

tex = unreal.load_asset(TEX)
csample = unreal.MaterialEditingLibrary.create_material_expression(cloud, unreal.MaterialExpressionTextureSample, -600, 0)
csample.set_editor_property("texture", tex)
cparam = unreal.MaterialEditingLibrary.create_material_expression(cloud, unreal.MaterialExpressionVectorParameter, -600, 240)
cparam.set_editor_property("parameter_name", "Color")
cparam.set_editor_property("default_value", unreal.LinearColor(0.34, 0.20, 0.58, 1.0))
mul = unreal.MaterialEditingLibrary.create_material_expression(cloud, unreal.MaterialExpressionMultiply, -260, 80)
unreal.MaterialEditingLibrary.connect_material_expressions(csample, "RGB", mul, "A")
unreal.MaterialEditingLibrary.connect_material_expressions(cparam, "", mul, "B")
unreal.MaterialEditingLibrary.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
const = unreal.MaterialEditingLibrary.create_material_expression(cloud, unreal.MaterialExpressionConstant, -600, 440)
const.set_editor_property("r", 0.85)
mul2 = unreal.MaterialEditingLibrary.create_material_expression(cloud, unreal.MaterialExpressionMultiply, -260, 400)
unreal.MaterialEditingLibrary.connect_material_expressions(csample, "A", mul2, "A")
unreal.MaterialEditingLibrary.connect_material_expressions(const, "", mul2, "B")
unreal.MaterialEditingLibrary.connect_material_property(mul2, "", unreal.MaterialProperty.MP_OPACITY)
unreal.EditorAssetLibrary.save_loaded_asset(cloud)
unreal.log("TITLE_ALPHA_CLOUD_OK " + OUT_CLOUD)
