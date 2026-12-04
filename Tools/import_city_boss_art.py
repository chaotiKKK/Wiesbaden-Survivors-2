"""Import and check the two painted Innenstadt boss meshes and their shared material."""

import json
import os
from pathlib import Path
import sys

import unreal

PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))

from import_armored_tank import digest, require
from import_starter_weapons import mesh_import_options, read_lod0_color_channels


FOLDER = "/Game/Art/Bosses/Innenstadt"
PAINT = "M_WS2CityBossPaint"
MESHES = {"SM_KurhausColossus": (130.0, 170.0), "SM_MarktturmGuardian": (180.0, 225.0)}
ASSETS = unreal.EditorAssetLibrary
MATERIALS = unreal.MaterialEditingLibrary
PROPERTIES = unreal.MaterialProperty


def build_paint():
    path = f"{FOLDER}/{PAINT}"
    paint = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else (
        unreal.AssetToolsHelpers.get_asset_tools().create_asset(PAINT, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    )
    require(isinstance(paint, unreal.Material), f"Invalid boss paint: {path}")
    paint.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    paint.set_editor_property("used_with_instanced_static_meshes", True)
    MATERIALS.delete_all_material_expressions(paint)

    def node(cls, x, y, **settings):
        expression = MATERIALS.create_material_expression(paint, cls, x, y)
        for key, value in settings.items():
            expression.set_editor_property(key, value)
        return expression

    colors = node(unreal.MaterialExpressionVertexColor, -800, -220)
    base_color = node(unreal.MaterialExpressionMultiply, -510, -245, const_b=0.43)
    roughness = node(unreal.MaterialExpressionConstant, -340, -110, r=0.67)
    specular = node(unreal.MaterialExpressionConstant, -340, -15, r=0.19)
    charge = node(unreal.MaterialExpressionPerInstanceCustomData, -1050, 270, data_index=0, const_default_value=0.0)
    interpolated = node(unreal.MaterialExpressionVertexInterpolator, -810, 260)
    charge_gain = node(unreal.MaterialExpressionMultiply, -615, 270, const_b=0.82)
    core_gain = node(unreal.MaterialExpressionAdd, -415, 270, const_b=0.19)
    masked_color = node(unreal.MaterialExpressionMultiply, -500, 60)
    emissive = node(unreal.MaterialExpressionMultiply, -175, 150)
    wires = (
        (colors, "", base_color, "A"),
        (charge, "", interpolated, ""),
        (interpolated, "PS", charge_gain, "A"),
        (charge_gain, "", core_gain, "A"),
        (colors, "", masked_color, "A"),
        (colors, "A", masked_color, "B"),
        (masked_color, "", emissive, "A"),
        (core_gain, "", emissive, "B"),
    )
    for source, output, target, input_name in wires:
        require(MATERIALS.connect_material_expressions(source, output, target, input_name),
                f"Unable to wire boss paint {source.get_class().get_name()} to {input_name}")
    for source, prop in ((base_color, PROPERTIES.MP_BASE_COLOR), (roughness, PROPERTIES.MP_ROUGHNESS),
                         (specular, PROPERTIES.MP_SPECULAR), (emissive, PROPERTIES.MP_EMISSIVE_COLOR)):
        require(MATERIALS.connect_material_property(source, "", prop), f"Unable to set boss paint {prop}")
    MATERIALS.recompile_material(paint)
    return paint


def verify_paint(paint):
    require(isinstance(paint, unreal.Material), "Boss paint did not reload")
    require(paint.get_editor_property("used_with_instanced_static_meshes"), "Boss paint needs the ISM shader permutation")
    require(paint.get_editor_property("shading_model") == unreal.MaterialShadingModel.MSM_DEFAULT_LIT,
            "Boss paint must receive world lighting")
    for prop in (PROPERTIES.MP_BASE_COLOR, PROPERTIES.MP_EMISSIVE_COLOR):
        require(isinstance(MATERIALS.get_material_property_input_node(paint, prop), unreal.MaterialExpressionMultiply),
                f"Missing painted input {prop}")


def import_mesh(source, name):
    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = FOLDER
    task.destination_name = name
    task.options = mesh_import_options()
    task.automated = True
    task.replace_existing = True
    task.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    path = f"{FOLDER}/{name}.{name}"
    require(list(task.imported_object_paths) == [path], f"Unexpected import destinations for {name}: {task.imported_object_paths}")
    return unreal.load_asset(path)


def inspect_mesh(mesh, name, source, paint):
    require(isinstance(mesh, unreal.StaticMesh), f"Missing boss mesh {name}")
    triangles = mesh.get_num_triangles(0)
    require(mesh.get_num_lods() == 1 and 900 <= triangles <= 3400, f"{name} exceeds geometry budget: {triangles}")
    require(mesh.get_num_sections(0) == 1 and len(mesh.get_editor_property("static_materials")) == 1
            and mesh.get_material(0) == paint, f"{name} must use one instance-painted section")
    box = mesh.get_bounding_box()
    low = [box.min.x, box.min.y, box.min.z]
    high = [box.max.x, box.max.y, box.max.z]
    height_min, height_max = MESHES[name]
    require(abs(low[2]) < 0.6 and height_min <= high[2] <= height_max, f"Unexpected pivot or height for {name}: {low}, {high}")
    for i in range(2):
        require(abs(high[i] + low[i]) < 1.0 and 150.0 <= high[i] - low[i] <= 260.0,
                f"Unexpected footprint for {name}: {low}, {high}")
    channels = read_lod0_color_channels(mesh, name)
    swatches = len({tuple(channels[i:i + 3]) for i in range(0, len(channels), 4)})
    alpha = channels[3::4]
    lit_fraction = sum(value > 0.05 for value in alpha) / len(alpha)
    require(swatches >= 10 and 0.005 <= lit_fraction <= 0.22 and max(alpha) >= 0.5,
            f"Missing paint or accent mask for {name}: swatches={swatches} lit_fraction={lit_fraction}")
    return {"asset": mesh.get_path_name(), "triangles": triangles, "boundsCm": [low, high], "rgbSwatches": swatches,
            "alphaValues": sorted(set(alpha)), "litVertexFraction": lit_fraction, "sourceSha256": digest(source)}


def main():
    verify = os.environ.get("WS2_CITY_BOSS_VERIFY") == "1"
    report_path = Path(os.environ.get("WS2_CITY_BOSS_REPORT", PROJECT / "Build/city-boss-art.json"))
    require(report_path.is_absolute(), "WS2_CITY_BOSS_REPORT must be an absolute path")
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report = {"result": "FAIL", "mode": "verify" if verify else "import", "meshes": {}}
    try:
        paint = ASSETS.load_asset(f"{FOLDER}/{PAINT}") if verify else build_paint()
        verify_paint(paint)
        report["material"] = paint.get_path_name()
        assets = [paint]
        for name in MESHES:
            source = PROJECT / "Art/Export/Bosses/Innenstadt" / f"{name}.fbx"
            require(source.is_file(), f"Missing FBX source: {source}")
            mesh = ASSETS.load_asset(f"{FOLDER}/{name}") if verify else import_mesh(source, name)
            if not verify and isinstance(mesh, unreal.StaticMesh):
                mesh.set_material(0, paint)
            report["meshes"][name] = inspect_mesh(mesh, name, source, paint)
            assets.append(mesh)
        if not verify:
            for asset in assets:
                require(ASSETS.save_loaded_asset(asset), f"Unable to save {asset.get_path_name()}")
        report["result"] = "PASS"
        unreal.log(f"WS2_CITY_BOSS_ART_OK {report['mode']} meshes={len(MESHES)}")
    except Exception as error:
        report["error"] = str(error)
        raise
    finally:
        report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
