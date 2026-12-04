"""Import and verify the painted Kurpark pieces and the arena-aligned ground."""

import json
import os
from pathlib import Path
import struct
import sys

import unreal


PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))

from import_armored_tank import digest, import_target, require
from import_starter_weapons import verify_render_colors
from import_warmerdamm_moving_planter import PAINT_PATH, verify_paint


FOLDER = "/Game/Art/Arena/Kurpark"
SOURCES = PROJECT / "Art/Export/Arena/Kurpark"
ART = PROJECT / "Content/Art/Arena/Kurpark"
TEXTURE = "T_WS2KurparkCourtyard"
MATERIAL = "M_WS2KurparkCourtyard"
MESHES = {
    "Pavilion": 2250, "Fountain": 1250, "Tree": 1000, "Bench": 700,
    "Lantern": 900, "Planter": 1000, "Fence": 1100,
}
ASSETS = unreal.EditorAssetLibrary
MATERIALS = unreal.MaterialEditingLibrary
SOURCE_SHA = "WS2SourceSha256"


def geometry(path, budget):
    with path.open("rb") as stream:
        magic, version, byte_count, json_size, chunk_type = struct.unpack("<4sIIII", stream.read(20))
        require((magic, version, byte_count, chunk_type)
                == (b"glTF", 2, path.stat().st_size, 0x4E4F534A), f"Invalid GLB: {path}")
        source = json.loads(stream.read(json_size))
    require(len(source.get("meshes", [])) == 1 and not source.get("textures"), f"Unexpected GLB layout: {path}")
    primitive, = source["meshes"][0]["primitives"]
    fields = primitive["attributes"]
    accessors = source["accessors"]
    position = accessors[fields["POSITION"]]
    paint = accessors[fields["COLOR_0"]]
    count = accessors[primitive["indices"]]["count"]
    require(0 < count <= budget * 3 and count % 3 == 0 and paint["count"] == position["count"],
            f"Missing painted triangles or budget exceeded: {path}")
    return {"sourceSha256": digest(path), "triangles": count // 3,
            "boundsCm": [[point[i] * 100.0 for i in (0, 2, 1)] for point in (position["min"], position["max"])]}


def import_mesh(name, source, info, paint):
    package = f"{FOLDER}/{name}"
    if ASSETS.does_asset_exist(package):
        return ASSETS.load_asset(package)

    pipeline = unreal.InterchangeGenericAssetsPipeline()
    material_settings = pipeline.get_editor_property("material_pipeline")
    material_settings.set_editor_property("import_materials", False)
    material_settings.get_editor_property("texture_pipeline").set_editor_property("import_textures", False)
    mesh_settings = pipeline.get_editor_property("mesh_pipeline")
    mesh_settings.set_editor_property("collision", False)
    mesh_settings.set_editor_property("build_nanite", False)
    options = unreal.InterchangePipelineStackOverride()
    options.add_pipeline(pipeline)
    mesh = import_target(source, package, options)
    require(isinstance(mesh, unreal.StaticMesh), f"Could not import {source}")
    mesh.set_material(0, paint)
    ASSETS.set_metadata_tag(mesh, SOURCE_SHA, info["sourceSha256"])
    return mesh


def verify_mesh(mesh, name, info, paint):
    require(isinstance(mesh, unreal.StaticMesh) and mesh.get_path_name() == f"{FOLDER}/{name}.{name}",
            f"Missing mesh {name}")
    require(ASSETS.get_metadata_tag(mesh, SOURCE_SHA) == info["sourceSha256"], f"Outdated source {name}")
    require(mesh.get_num_lods() == 1 and mesh.get_num_triangles(0) == info["triangles"],
            f"Triangle/LOD mismatch for {name}")
    require(mesh.get_num_sections(0) == 1 and mesh.get_material(0) == paint, f"Paint section mismatch in {name}")
    box = mesh.get_bounding_box()
    # Interchange mirrors an axis from glTF into Unreal. The extents and floor
    # pivot still match the source, including small asymmetry in the canopy.
    actual_extents = [hi - lo for lo, hi in zip((box.min.x, box.min.y, box.min.z),
                                               (box.max.x, box.max.y, box.max.z), strict=True)]
    expected_extents = [hi - lo for lo, hi in zip(*info["boundsCm"], strict=True)]
    require(abs(box.min.z) < 0.1 and all(abs(a - b) < 0.1 for a, b in
            zip(actual_extents, expected_extents, strict=True)), f"Unexpected pivot or dimensions: {name}")
    return {**info, "dimensionsCm": actual_extents, "paintSwatches": verify_render_colors(mesh, name)}


def import_ground():
    assets = unreal.AssetToolsHelpers.get_asset_tools()
    source = PROJECT / f"Art/Textures/Arena/Kurpark/{TEXTURE}.png"
    texture_path = f"{FOLDER}/{TEXTURE}"
    if ASSETS.does_asset_exist(texture_path):
        texture = ASSETS.load_asset(texture_path)
    else:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(source))
        task.set_editor_property("destination_path", FOLDER)
        task.set_editor_property("destination_name", TEXTURE)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", False)
        assets.import_asset_tasks([task])
        texture = ASSETS.load_asset(texture_path)
        require(isinstance(texture, unreal.Texture2D), "Kurpark texture missing")
        for key, value in (("srgb", True), ("address_x", unreal.TextureAddress.TA_CLAMP),
                           ("address_y", unreal.TextureAddress.TA_CLAMP)):
            texture.set_editor_property(key, value)
        ASSETS.set_metadata_tag(texture, SOURCE_SHA, digest(source))
    require(isinstance(texture, unreal.Texture2D)
            and (texture.blueprint_get_size_x(), texture.blueprint_get_size_y()) == (2048, 2048)
            and ASSETS.get_metadata_tag(texture, SOURCE_SHA) == digest(source), "Wrong or stale Kurpark texture")

    material_path = f"{FOLDER}/{MATERIAL}"
    material = ASSETS.load_asset(material_path) if ASSETS.does_asset_exist(material_path) else None
    if material is None:
        material = assets.create_asset(MATERIAL, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
        require(isinstance(material, unreal.Material), "Could not create Kurpark ground material")
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        world = MATERIALS.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -740, 0)
        coordinates = MATERIALS.create_material_expression(material, unreal.MaterialExpressionCustom, -500, 0)
        coordinates.set_editor_property("description", "Kurpark 1900 x 1500 cm world-aligned floor")
        coordinates.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
        world_input = unreal.CustomInput()
        world_input.set_editor_property("input_name", "World")
        coordinates.set_editor_property("inputs", [world_input])
        coordinates.set_editor_property("code", "return World.xy / float2(1900.0, 1500.0) + 0.5;")
        sample = MATERIALS.create_material_expression(material, unreal.MaterialExpressionTextureSample, -240, 0)
        sample.set_editor_property("texture", texture)
        sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        require(MATERIALS.connect_material_expressions(world, "", coordinates, "World")
                and MATERIALS.connect_material_expressions(coordinates, "", sample, "UVs")
                and MATERIALS.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
                "Could not construct Kurpark ground mapping")
        MATERIALS.recompile_material(material)
    sample = MATERIALS.get_material_property_input_node(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    require(isinstance(sample, unreal.MaterialExpressionTextureSample)
            and sample.get_editor_property("texture") == texture, "Kurpark material does not bind its texture")
    return texture, material


def main():
    report_path = Path(os.environ["WS2_KURPARK_COURTYARD_REPORT"]).resolve()
    require(not report_path.is_relative_to(PROJECT) and not report_path.exists(), "Use a fresh external report path")
    new_names = {TEXTURE, MATERIAL} | {f"SM_Kurpark_Courtyard{piece}" for piece in MESHES}
    protected = {path: digest(path) for path in ART.glob("*.uasset") if path.stem not in new_names}
    result = {"result": "FAIL", "meshes": {}}
    with report_path.open("x", encoding="utf-8") as file:
        try:
            paint = ASSETS.load_asset(PAINT_PATH)
            result["paint"] = verify_paint(paint)
            assets = []
            for piece, budget in MESHES.items():
                name = f"SM_Kurpark_Courtyard{piece}"
                source = SOURCES / f"{name}.glb"
                info = geometry(source, budget)
                mesh = import_mesh(name, source, info, paint)
                result["meshes"][name] = verify_mesh(mesh, name, info, paint)
                assets.append(mesh)
            texture, material = import_ground()
            assets.extend((texture, material))
            for asset in assets:
                require(ASSETS.save_loaded_asset(asset, only_if_is_dirty=False), f"Save failed: {asset.get_name()}")
            require(all(digest(path) == old for path, old in protected.items()), "An existing Kurpark asset changed")
            result["assets"] = {name: digest(ART / f"{name}.uasset") for name in sorted(new_names)}
            result["result"] = "PASS"
        except Exception as error:
            result["error"] = str(error)
            raise
        finally:
            json.dump(result, file, indent=2)
            file.write("\n")
    unreal.log(f"WS2_KURPARK_COURTYARD_OK report={report_path}")


if __name__ == "__main__":
    main()
