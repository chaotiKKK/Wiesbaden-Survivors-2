"""Import and verify the authored weapon impact, splash and muzzle flipbook.

Run in UnrealEditor-Cmd with -run=pythonscript and this file as -script.
WS2_WEAPON_FX_VERIFY=1 checks existing assets without saving packages.
WS2_WEAPON_FX_REPORT optionally names a fresh absolute JSON path outside the project.
"""

import json
import os
from pathlib import Path
import struct
import sys

import unreal


PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))

from import_armored_tank import absolute, digest, import_target, require, verify_texture


FOLDER = "/Game/Art/Weapons"
TEXTURE_NAME = "T_WS2WeaponFxAtlas"
MATERIAL_NAME = "M_WS2WeaponFX"
TEXTURE_PATH = f"{FOLDER}/{TEXTURE_NAME}"
MATERIAL_PATH = f"{FOLDER}/{MATERIAL_NAME}"
SOURCE = PROJECT / "Art" / "Textures" / "Weapons" / f"{TEXTURE_NAME}.png"
ATLAS_SIZE = 512
SCALAR_DEFAULTS = {"Row": 0.0, "Frame": 0.0, "Intensity": 1.0}
ROW_NAMES = ["muzzle", "impact", "fluid", "shockwave"]


def read_source():
    with SOURCE.open("rb") as image:
        header = image.read(33)
    require(len(header) == 33 and header[:16] == b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR",
            "Invalid weapon FX PNG header")
    require(struct.unpack(">IIBB", header[16:26]) == (ATLAS_SIZE, ATLAS_SIZE, 8, 6),
            "Weapon FX source must be 512x512 RGBA8")
    return digest(SOURCE)


def texture_settings():
    return {
        "srgb": False,
        "compression_settings": unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP,
        "filter": unreal.TextureFilter.TF_BILINEAR,
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        "address_x": unreal.TextureAddress.TA_CLAMP,
        "address_y": unreal.TextureAddress.TA_CLAMP,
    }


def material_settings():
    return {
        "blend_mode": unreal.BlendMode.BLEND_ADDITIVE,
        "shading_model": unreal.MaterialShadingModel.MSM_UNLIT,
        "two_sided": True,
        "used_with_instanced_static_meshes": True,
    }


def build_material(texture):
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        MATERIAL_NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    require(isinstance(material, unreal.Material), "Weapon FX material creation failed")
    for name, value in material_settings().items():
        material.set_editor_property(name, value)

    library = unreal.MaterialEditingLibrary
    create = library.create_material_expression
    texcoord = create(material, unreal.MaterialExpressionTextureCoordinate, -800, -240)
    scalar_nodes = {}
    for index, (name, value) in enumerate(SCALAR_DEFAULTS.items()):
        parameter = create(material, unreal.MaterialExpressionScalarParameter, -800, 180 * index - 70)
        parameter.set_editor_property("parameter_name", name)
        parameter.set_editor_property("default_value", value)
        scalar_nodes[name] = parameter

    tint = create(material, unreal.MaterialExpressionVectorParameter, 130, 100)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))

    cell_uv = create(material, unreal.MaterialExpressionCustom, -550, -140)
    cell_uv.set_editor_property("description", "Weapon FX frame UVs")
    cell_uv.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    input_names = ("UV", "Frame", "Row")
    inputs = [unreal.CustomInput() for _ in input_names]
    for pin, name in zip(inputs, input_names):
        pin.set_editor_property("input_name", name)
    cell_uv.set_editor_property("inputs", inputs)
    # UV edges sample the centre of the edge texel, inside the authored 8 px gutter.
    cell_uv.set_editor_property("code", (
        "float2 Cell = clamp(floor(float2(Frame, Row) + 0.5), 0.0, 3.0);\n"
        "return (Cell * 128.0 + 0.5 + saturate(UV) * 127.0) / 512.0;"
    ))

    sample = create(material, unreal.MaterialExpressionTextureSample, -280, -140)
    sample.set_editor_property("texture", texture)
    sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    nonnegative = create(material, unreal.MaterialExpressionMax, -550, 255)
    nonnegative.set_editor_property("const_b", 0.0)
    brightness = create(material, unreal.MaterialExpressionMultiply, -25, -100)
    emissive = create(material, unreal.MaterialExpressionMultiply, 375, -100)

    connections = (
        (texcoord, "", cell_uv, "UV"),
        (scalar_nodes["Frame"], "", cell_uv, "Frame"),
        (scalar_nodes["Row"], "", cell_uv, "Row"),
        (cell_uv, "", sample, "UVs"),
        (scalar_nodes["Intensity"], "", nonnegative, "A"),
        (sample, "R", brightness, "A"),
        (nonnegative, "", brightness, "B"),
        (brightness, "", emissive, "A"),
        (tint, "", emissive, "B"),
    )
    for origin, output, target, slot in connections:
        require(library.connect_material_expressions(origin, output, target, slot),
                f"Weapon FX graph connection failed for {target.get_name()}.{slot}")
    require(library.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
            "Could not connect weapon FX emissive output")
    library.recompile_material(material)
    return material


def verify_material(material, texture):
    require(isinstance(material, unreal.Material), "Weapon FX material is missing")
    for name, expected in material_settings().items():
        require(material.get_editor_property(name) == expected, f"Weapon FX material setting differs: {name}")

    library = unreal.MaterialEditingLibrary
    require(set(map(str, library.get_scalar_parameter_names(material))) == SCALAR_DEFAULTS.keys(),
            "Weapon FX scalar parameters differ from Row, Frame and Intensity")
    require(set(map(str, library.get_vector_parameter_names(material))) == {"Tint"},
            "Weapon FX material must expose the Tint vector")
    for name, expected in SCALAR_DEFAULTS.items():
        value = library.get_material_default_scalar_parameter_value(material, name)
        require(value == expected, f"Unexpected weapon FX default for {name}: {value}")
    emissive = library.get_material_property_input_node(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    require(isinstance(emissive, unreal.MaterialExpressionMultiply), "Weapon FX emissive path is missing")
    graph_inputs = library.get_inputs_for_material_expression
    brightness = next((pin for pin in graph_inputs(material, emissive)
                       if isinstance(pin, unreal.MaterialExpressionMultiply)), None)
    require(brightness is not None, "Weapon FX brightness should feed emissive output")
    sample = next((pin for pin in graph_inputs(material, brightness)
                   if isinstance(pin, unreal.MaterialExpressionTextureSample)), None)
    require(sample is not None and sample.get_editor_property("texture") == texture,
            "Weapon FX emissive path must sample the authored atlas")


def main():
    report_path = os.environ.get("WS2_WEAPON_FX_REPORT")
    if report_path:
        report_path = absolute(report_path)
        require(report_path.suffix == ".json" and not report_path.is_relative_to(PROJECT),
                "Use a JSON report destination outside the project")
        require(not report_path.exists(), f"Use a fresh report path: {report_path}")
        report_path.parent.mkdir(parents=True, exist_ok=True)

    verify_only = os.environ.get("WS2_WEAPON_FX_VERIFY") == "1"
    mode = "verify" if verify_only else "import"
    report = {"result": "FAIL", "mode": mode}
    assets = unreal.EditorAssetLibrary
    try:
        report["sourceSha256"] = read_source()
        settings = texture_settings()
        if verify_only:
            texture = assets.load_asset(TEXTURE_PATH)
            material = assets.load_asset(MATERIAL_PATH)
        else:
            for path in (TEXTURE_PATH, MATERIAL_PATH):
                package = PROJECT / "Content" / (path.removeprefix("/Game/") + ".uasset")
                require(not package.exists() and not assets.does_asset_exist(path),
                        f"Weapon FX asset already exists. Verify with WS2_WEAPON_FX_VERIFY=1: {path}")
            texture = import_target(SOURCE, TEXTURE_PATH)
            for name, value in settings.items():
                texture.set_editor_property(name, value)
            material = build_material(texture)

        report["textureSettings"] = verify_texture(
            texture, {"atlasWidth": ATLAS_SIZE, "frames": ATLAS_SIZE}, settings)
        verify_material(material, texture)
        if not verify_only:
            for asset in (texture, material):
                require(assets.save_loaded_asset(asset), f"Could not save {asset.get_path_name()}")
        report.update(result="PASS", texture=texture.get_path_name(), material=material.get_path_name(),
                      dimensions=[ATLAS_SIZE, ATLAS_SIZE], rows=ROW_NAMES, framesPerRow=4)
        unreal.log(f"WS2_WEAPON_FX_ASSETS_OK mode={mode} dimensions={ATLAS_SIZE}x{ATLAS_SIZE} cells=16")
    except Exception as error:
        report["error"] = str(error)
        raise
    finally:
        if report_path:
            report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
