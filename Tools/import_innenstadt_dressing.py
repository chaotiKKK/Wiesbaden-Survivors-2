"""Import the authored Innenstadt paving and the three painted roof modules."""

import json
import os
from pathlib import Path
import sys

import unreal


PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))

from import_armored_tank import digest, require
from import_starter_weapons import mesh_import_options, verify_render_colors


FOLDER = "/Game/Art/Arena/Innenstadt"
ROOFS = ("RoofSlate", "RoofTile", "RoofCourt")
GROUND_TEXTURE = "T_WS2InnenstadtGround"
GROUND_MATERIAL = "M_WS2InnenstadtGround"
ROOF_MATERIAL = "M_WS2InnenstadtRoofs"
GROUND_UV = "return World.xy / float2(1700.0, 1400.0) + 0.5;"
ROOF_BASE_GAIN = 0.27
ASSETS = unreal.EditorAssetLibrary
MATERIALS = unreal.MaterialEditingLibrary
PROPERTIES = unreal.MaterialProperty


def import_source(source, name, options=None):
    require(source.is_file(), f"Missing Innenstadt source: {source}")
    task = unreal.AssetImportTask()
    task.filename = source.as_posix()
    task.destination_path = FOLDER
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = False
    if options is not None:
        task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    expected = f"{FOLDER}/{name}.{name}"
    paths = [str(path) for path in task.imported_object_paths]
    require(paths == [expected], f"Unexpected import destinations for {name}: {paths}")
    return unreal.load_asset(expected)


def material(name, shading_model):
    path = f"{FOLDER}/{name}"
    if ASSETS.does_asset_exist(path):
        asset = ASSETS.load_asset(path)
    else:
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    require(isinstance(asset, unreal.Material), f"Invalid Innenstadt material: {path}")
    asset.set_editor_property("shading_model", shading_model)
    MATERIALS.delete_all_material_expressions(asset)
    return asset


def build_ground(texture):
    ground = material(GROUND_MATERIAL, unreal.MaterialShadingModel.MSM_UNLIT)
    world = MATERIALS.create_material_expression(ground, unreal.MaterialExpressionWorldPosition, -720, 20)
    coordinates = MATERIALS.create_material_expression(ground, unreal.MaterialExpressionCustom, -470, 20)
    coordinates.set_editor_property("description", "Innenstadt arena coordinates")
    coordinates.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    world_input = unreal.CustomInput()
    world_input.set_editor_property("input_name", "World")
    coordinates.set_editor_property("inputs", [world_input])
    coordinates.set_editor_property("code", GROUND_UV)

    sample = MATERIALS.create_material_expression(ground, unreal.MaterialExpressionTextureSample, -230, 20)
    sample.set_editor_property("texture", texture)
    sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    require(MATERIALS.connect_material_expressions(world, "", coordinates, "World")
            and MATERIALS.connect_material_expressions(coordinates, "", sample, "UVs")
            and MATERIALS.connect_material_property(sample, "RGB", PROPERTIES.MP_EMISSIVE_COLOR),
            "Could not connect the Innenstadt paving material")
    MATERIALS.recompile_material(ground)
    return ground


def build_roof():
    roof = material(ROOF_MATERIAL, unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    colors = MATERIALS.create_material_expression(roof, unreal.MaterialExpressionVertexColor, -500, 10)
    gain = MATERIALS.create_material_expression(roof, unreal.MaterialExpressionMultiply, -275, 10)
    gain.set_editor_property("const_b", ROOF_BASE_GAIN)
    gain.set_editor_property("desc", "Keep sunlit roofs below character and warning highlights")
    roughness = MATERIALS.create_material_expression(roof, unreal.MaterialExpressionConstant, -320, 130)
    roughness.set_editor_property("r", 0.78)
    specular = MATERIALS.create_material_expression(roof, unreal.MaterialExpressionConstant, -320, 240)
    specular.set_editor_property("r", 0.14)
    require(MATERIALS.connect_material_expressions(colors, "", gain, "A")
            and MATERIALS.connect_material_property(gain, "", PROPERTIES.MP_BASE_COLOR)
            and MATERIALS.connect_material_property(roughness, "", PROPERTIES.MP_ROUGHNESS)
            and MATERIALS.connect_material_property(specular, "", PROPERTIES.MP_SPECULAR),
            "Could not connect the painted roof material")
    MATERIALS.recompile_material(roof)
    return roof


def verify_roof(mesh, paint, name, source):
    require(isinstance(mesh, unreal.StaticMesh), f"Missing {name} static mesh")
    triangles = mesh.get_num_triangles(0)
    require(mesh.get_num_lods() == 1 and 150 <= triangles <= 1800, f"{name} exceeds its roof geometry budget")
    require(mesh.get_num_sections(0) == 1 and len(mesh.get_editor_property("static_materials")) == 1
            and mesh.get_material(0) == paint, f"{name} must have one painted material slot")
    box = mesh.get_bounding_box()
    low = [box.min.x, box.min.y, box.min.z]
    high = [box.max.x, box.max.y, box.max.z]
    require(abs(low[2]) <= 0.5 and 150.0 <= high[2] <= 620.0, f"{name} has an invalid floor pivot or height")
    for axis in (0, 1):
        require(abs(high[axis] + low[axis]) <= 1.0 and 180.0 <= high[axis] - low[axis] <= 540.0,
                f"{name} has an invalid centered footprint: {low} to {high}")
    return {"asset": mesh.get_path_name(), "triangles": triangles, "boundsCm": [low, high],
            "materialSlots": 1, "lod0PaintSwatches": verify_render_colors(mesh, name),
            "sourceSha256": digest(source)}


def main():
    verify_only = os.environ.get("WS2_CITY_VERIFY") == "1"
    report_path = Path(os.environ.get("WS2_CITY_REPORT", str(PROJECT / "Build/innenstadt-import.json")))
    require(report_path.is_absolute(), "WS2_CITY_REPORT must be an absolute path")
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report = {"result": "FAIL", "mode": "verify" if verify_only else "import", "roofs": {}}
    try:
        ground_path = PROJECT / "Art/Textures/Arena/Innenstadt" / f"{GROUND_TEXTURE}.png"
        if verify_only:
            texture = ASSETS.load_asset(f"{FOLDER}/{GROUND_TEXTURE}")
            ground = ASSETS.load_asset(f"{FOLDER}/{GROUND_MATERIAL}")
            paint = ASSETS.load_asset(f"{FOLDER}/{ROOF_MATERIAL}")
        else:
            texture = import_source(ground_path, GROUND_TEXTURE)
            require(isinstance(texture, unreal.Texture2D), "Paving source did not import as a Texture2D")
            texture.set_editor_property("srgb", True)
            texture.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
            texture.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
            ground = build_ground(texture)
            paint = build_roof()

        require(isinstance(texture, unreal.Texture2D) and isinstance(ground, unreal.Material)
                and isinstance(paint, unreal.Material), "Missing saved Innenstadt materials or texture")
        dims = [texture.blueprint_get_size_x(), texture.blueprint_get_size_y()]
        require(dims == [2048, 2048] and texture.get_editor_property("srgb")
                and texture.get_editor_property("address_x") == unreal.TextureAddress.TA_CLAMP
                and texture.get_editor_property("address_y") == unreal.TextureAddress.TA_CLAMP,
                "Unexpected paving dimensions or sampling")
        emissive = MATERIALS.get_material_property_input_node(ground, PROPERTIES.MP_EMISSIVE_COLOR)
        require(isinstance(emissive, unreal.MaterialExpressionTextureSample)
                and emissive.get_editor_property("texture") == texture, "The ground must sample the imported paving")
        gain = MATERIALS.get_material_property_input_node(paint, PROPERTIES.MP_BASE_COLOR)
        require(isinstance(gain, unreal.MaterialExpressionMultiply)
                and abs(gain.get_editor_property("const_b") - ROOF_BASE_GAIN) <= 0.001,
                "The saved roofs must use the calibrated vertex paint gain")
        report["ground"] = {"asset": texture.get_path_name(), "material": ground.get_path_name(),
                            "dimensions": dims, "sourceSha256": digest(ground_path)}
        report["roofBaseGain"] = ROOF_BASE_GAIN

        objects = [texture, ground, paint]
        for key in ROOFS:
            name = f"SM_Innenstadt_{key}"
            source = PROJECT / "Art/Export/Arena/Innenstadt" / f"{name}.fbx"
            if verify_only:
                mesh = ASSETS.load_asset(f"{FOLDER}/{name}")
            else:
                mesh = import_source(source, name, mesh_import_options())
                require(isinstance(mesh, unreal.StaticMesh), f"The source for {name} is not a static mesh")
                mesh.set_material(0, paint)
            report["roofs"][key] = verify_roof(mesh, paint, name, source)
            objects.append(mesh)

        if not verify_only:
            for asset in objects:
                require(ASSETS.save_loaded_asset(asset), f"Could not save {asset.get_path_name()}")
        report["result"] = "PASS"
        unreal.log(f"WS2_INNENSTADT_ART_OK {report['mode']} roofs={len(ROOFS)} ground=2048x2048")
    except Exception as error:
        report["error"] = str(error)
        raise
    finally:
        report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
