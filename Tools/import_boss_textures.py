"""Import the boss base/glow textures and build /Game/Art/Bosses/M_WS2BossSurface.

UnrealEditor-Cmd.exe <project> -run=pythonscript -script="Tools/import_boss_textures.py"

The material is lit, supports instanced static meshes and exposes:
  BaseTex / GlowTex  texture parameters, set per boss on a dynamic instance
  Tint               vector parameter, the boss colour from bosses.json
  GlowStrength       scalar parameter, emissive multiplier
  Charge             scalar parameter, 0..1 attack windup from the boss renderer
Its emissive pulse uses the material Time node, so the glow animates even on a
static instanced mesh. Missing textures or material leave the old flat tint
path in the game untouched.
"""
import json
import os
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
SOURCE = PROJECT / "Art" / "Textures" / "Bosses"
MANIFEST = PROJECT / "Art" / "Export" / "Bosses" / "boss_texture_manifest.json"
FOLDER = "/Game/Art/Bosses/Textures"
MATERIAL_FOLDER = "/Game/Art/Bosses"
MATERIAL_NAME = "M_WS2BossSurface"
ASSETS = unreal.EditorAssetLibrary
MATERIALS = unreal.MaterialEditingLibrary
PROPERTIES = unreal.MaterialProperty


def require(condition, message):
    if not condition:
        raise RuntimeError(f"[import_boss_textures] {message}")


def import_textures(textures):
    tasks = []
    for entry in textures:
        source = PROJECT / entry["png"]
        require(source.is_file(), f"missing source texture {source}")
        task = unreal.AssetImportTask()
        task.filename = str(source)
        task.destination_path = FOLDER
        task.destination_name = entry["asset"]
        task.automated = True
        task.replace_existing = True
        task.save = True
        tasks.append(task)
    if tasks:
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    imported = {}
    for entry in textures:
        path = f"{FOLDER}/{entry['asset']}"
        require(ASSETS.does_asset_exist(path), f"texture did not import: {path}")
        texture = ASSETS.load_asset(path)
        require(isinstance(texture, unreal.Texture2D), f"not a Texture2D: {path}")
        imported[entry["asset"]] = texture
    return imported


def build_material(textures):
    path = f"{MATERIAL_FOLDER}/{MATERIAL_NAME}"
    material = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else (
        unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            MATERIAL_NAME, MATERIAL_FOLDER, unreal.Material, unreal.MaterialFactoryNew()))
    require(isinstance(material, unreal.Material), f"Invalid boss surface material: {path}")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("used_with_instanced_static_meshes", True)
    MATERIALS.delete_all_material_expressions(material)

    def node(cls, x, y, **settings):
        expression = MATERIALS.create_material_expression(material, cls, x, y)
        for key, value in settings.items():
            expression.set_editor_property(key, value)
        return expression

    def wire(source, output, target, input_name):
        require(MATERIALS.connect_material_expressions(source, output, target, input_name),
                f"Unable to wire {source.get_class().get_name()} to {input_name}")

    base_tex = node(unreal.MaterialExpressionTextureSampleParameter2D, -1050, -260,
                    parameter_name="BaseTex", texture=textures.get("T_Boss_Kurhaus_Base"))
    glow_tex = node(unreal.MaterialExpressionTextureSampleParameter2D, -1050, 40,
                    parameter_name="GlowTex", texture=textures.get("T_Boss_Kurhaus_Glow"))
    tint = node(unreal.MaterialExpressionVectorParameter, -1040, -460,
                parameter_name="Tint", default_value=unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    base_gain = node(unreal.MaterialExpressionMultiply, -760, -300, const_b=1.25)
    base_color = node(unreal.MaterialExpressionMultiply, -520, -320)
    time = node(unreal.MaterialExpressionTime, -1320, 250)
    pulse_rate = node(unreal.MaterialExpressionMultiply, -1120, 250, const_b=2.2)
    pulse_sine = node(unreal.MaterialExpressionSine, -940, 250)
    pulse_scale = node(unreal.MaterialExpressionMultiply, -760, 250, const_b=0.30)
    pulse_base = node(unreal.MaterialExpressionAdd, -590, 250, const_b=0.70)
    charge = node(unreal.MaterialExpressionScalarParameter, -940, 470,
                  parameter_name="Charge", default_value=0.0)
    charge_gain = node(unreal.MaterialExpressionMultiply, -760, 470, const_b=1.8)
    pulse_total = node(unreal.MaterialExpressionAdd, -430, 330)
    strength = node(unreal.MaterialExpressionScalarParameter, -760, 660,
                    parameter_name="GlowStrength", default_value=1.55)
    glow_gain = node(unreal.MaterialExpressionMultiply, -250, 420)
    emissive = node(unreal.MaterialExpressionMultiply, -80, 220)
    roughness = node(unreal.MaterialExpressionConstant, -340, -110, r=0.62)
    specular = node(unreal.MaterialExpressionConstant, -340, -15, r=0.22)
    metallic = node(unreal.MaterialExpressionConstant, -340, 80, r=0.18)

    wire(base_tex, "RGB", base_gain, "A")
    wire(base_gain, "", base_color, "A")
    wire(tint, "", base_color, "B")
    wire(time, "", pulse_rate, "A")
    wire(pulse_rate, "", pulse_sine, "")
    wire(pulse_sine, "", pulse_scale, "A")
    wire(pulse_scale, "", pulse_base, "A")
    wire(charge, "", charge_gain, "A")
    wire(pulse_base, "", pulse_total, "A")
    wire(charge_gain, "", pulse_total, "B")
    wire(glow_tex, "RGB", glow_gain, "A")
    wire(pulse_total, "", glow_gain, "B")
    wire(glow_gain, "", emissive, "A")
    wire(strength, "", emissive, "B")
    for source, prop in ((base_color, PROPERTIES.MP_BASE_COLOR), (roughness, PROPERTIES.MP_ROUGHNESS),
                         (specular, PROPERTIES.MP_SPECULAR), (metallic, PROPERTIES.MP_METALLIC),
                         (emissive, PROPERTIES.MP_EMISSIVE_COLOR)):
        require(MATERIALS.connect_material_property(source, "", prop), f"Unable to set boss surface {prop}")
    MATERIALS.recompile_material(material)
    ASSETS.save_loaded_asset(material)
    return material


def main():
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    textures = {entry["asset"]: entry for entry in manifest["textures"]}
    require(len(textures) == 16, f"expected 16 boss textures, found {len(textures)}")
    imported = import_textures(list(textures.values()))
    material = build_material(imported)
    check = ASSETS.load_asset(f"{MATERIAL_FOLDER}/{MATERIAL_NAME}")
    require(isinstance(check, unreal.Material), "boss surface did not reload")
    require(check.get_editor_property("used_with_instanced_static_meshes"),
            "boss surface needs the ISM shader permutation")
    require(check.get_editor_property("shading_model") == unreal.MaterialShadingModel.MSM_DEFAULT_LIT,
            "boss surface must receive world lighting")
    for prop in (PROPERTIES.MP_BASE_COLOR, PROPERTIES.MP_EMISSIVE_COLOR):
        require(isinstance(MATERIALS.get_material_property_input_node(check, prop), unreal.MaterialExpressionMultiply),
                f"missing textured input {prop}")
    unreal.log("[import_boss_textures] BOSS TEXTURE IMPORT OK textures=16 material="
               f"{MATERIAL_FOLDER}/{MATERIAL_NAME}")
    print(f"[import_boss_textures] BOSS TEXTURE IMPORT OK textures={len(imported)}")


if __name__ == "__main__":
    main()
