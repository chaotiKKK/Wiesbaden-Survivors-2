"""Create low-cost arena materials for wind, cloud cover and fountain ripples."""

from pathlib import Path

import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
DEST = "/Game/Art/Invasion"
ASSETS = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
EDIT = ue.MaterialEditingLibrary
PROP = ue.MaterialProperty


def material(name, translucent=False):
    path = f"{DEST}/{name}"
    value = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else (
        TOOLS.create_asset(name, DEST, ue.Material, ue.MaterialFactoryNew()))
    EDIT.delete_all_material_expressions(value)
    value.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    value.set_editor_property("used_with_instanced_static_meshes", True)
    if translucent:
        value.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
    return value


def node(mat, expression, x, y, **settings):
    value = EDIT.create_material_expression(mat, getattr(ue, f"MaterialExpression{expression}"), x, y)
    for name, setting in settings.items():
        value.set_editor_property(name, setting)
    return value


def wire(source, target, label, channel=""):
    if not EDIT.connect_material_expressions(source, channel, target, label):
        raise RuntimeError(f"Cannot connect {source} to {target}.{label}")


def output(expression, output_property, channel=""):
    if not EDIT.connect_material_property(expression, channel, output_property):
        raise RuntimeError(f"Cannot connect {expression} to {output_property}")


def expression(mat, x, y, code, inputs, kind=ue.CustomMaterialOutputType.CMOT_FLOAT1):
    names = []
    for name, _, _ in inputs:
        entry = ue.CustomInput()
        entry.set_editor_property("input_name", name)
        names.append(entry)
    value = node(mat, "Custom", x, y, code=code, output_type=kind, inputs=names)
    for name, source, channel in inputs:
        wire(source, value, name, channel)
    return value


def define_cloud():
    source = ROOT / "Content/Data/InvasionCloud.png"
    task = ue.AssetImportTask()
    for key, value in {"filename": str(source), "destination_path": DEST,
                       "destination_name": "T_InvasionCloud", "automated": True,
                       "replace_existing": True, "save": False}.items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    texture = ASSETS.load_asset(f"{DEST}/T_InvasionCloud")
    texture.set_editor_property("address_x", ue.TextureAddress.TA_CLAMP)
    texture.set_editor_property("address_y", ue.TextureAddress.TA_CLAMP)
    mat = material("M_InvasionCloud", True)
    color = node(mat, "VectorParameter", -440, -140, parameter_name="CloudTint",
                 default_value=ue.LinearColor(.15, .26, .40, 1))
    sample = node(mat, "TextureSample", -440, 70, texture=texture)
    alpha = node(mat, "ScalarParameter", -440, 330, parameter_name="Density", default_value=.24)
    opacity = node(mat, "Multiply", -150, 100)
    wire(sample, opacity, "A", "A")
    wire(alpha, opacity, "B")
    output(color, PROP.MP_EMISSIVE_COLOR, "RGB")
    output(opacity, PROP.MP_OPACITY)
    EDIT.recompile_material(mat)


def define_wind():
    mat = material("M_InvasionWind")
    height = node(mat, "ScalarParameter", -590, 290, parameter_name="TreeHeight", default_value=120.0)
    seed = node(mat, "ScalarParameter", -590, 425, parameter_name="WindPhase", default_value=1.0)
    time = node(mat, "Time", -590, 125)
    position = node(mat, "WorldPosition", -590, 0)
    offset = expression(mat, -230, 160, """
        float Tip = smoothstep(TreeHeight * .42, TreeHeight, World.z);
        float Gust = .68 + .32 * sin(Clock * .49 + Phase * .53);
        float Bend = (sin(Clock * 1.65 + Phase) + .28 * sin(Clock * 3.13 + Phase * 1.72)) * Gust;
        return Tip * float3(Bend * 5.2, Bend * 1.85 + sin(Clock * 2.4 + Phase) * 1.24, 0);
        """, [("World", position, ""), ("Clock", time, ""), ("TreeHeight", height, ""), ("Phase", seed, "")],
                        ue.CustomMaterialOutputType.CMOT_FLOAT3)
    color = node(mat, "VectorParameter", -590, -250, parameter_name="Color",
                 default_value=ue.LinearColor(.13, .22, .15, 1))
    paint = node(mat, "VertexColor", -590, -105)
    tint = node(mat, "Multiply", -150, -220)
    wire(color, tint, "A", "RGB")
    wire(paint, tint, "B")
    output(tint, PROP.MP_EMISSIVE_COLOR)
    output(offset, PROP.MP_WORLD_POSITION_OFFSET)
    EDIT.recompile_material(mat)


def define_ripple():
    mat = material("M_InvasionRipple", True)
    uv = node(mat, "TextureCoordinate", -560, 80)
    ripple = expression(mat, -245, 100, """
        float R = length((UV - .5) * 2.0);
        float Rim = smoothstep(.66, .84, R) * (1.0 - smoothstep(.86, .96, R));
        return Rim * (.18 + .09 * sin(UV.x * 36 + UV.y * 19));
        """, [("UV", uv, "")])
    tint = node(mat, "Constant3Vector", -300, -170, constant=ue.LinearColor(.26, .75, .85, 1))
    output(tint, PROP.MP_EMISSIVE_COLOR)
    output(ripple, PROP.MP_OPACITY)
    EDIT.recompile_material(mat)


ASSETS.make_directory(DEST)
define_cloud()
define_wind()
define_ripple()
ASSETS.save_directory(DEST, only_if_is_dirty=True, recursive=True)
ue.log("WS2 INVASION ENVIRONMENT ASSETS READY")
