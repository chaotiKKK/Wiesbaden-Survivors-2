"""Import or independently verify the authored Warmer Damm moving planter.

Run inside UnrealEditor-Cmd with -run=pythonscript and this file as -script.
WS2_PARK_PLANTER_REPORT must be a new absolute JSON path outside the project.
WS2_PARK_PLANTER_VERIFY=1 checks the saved packages without modifying them.
"""

import json
import os
from pathlib import Path
import struct
import sys

import unreal


PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))

from import_armored_tank import absolute, digest, import_target, require
from import_starter_weapons import verify_render_colors


FOLDER = "/Game/Art/Arena/Warmerdamm"
MESH_NAME = "SM_Warmerdamm_MovingPlanter"
PAINT_NAME = "M_WS2MovingPlanterPaint"
MESH_PATH = f"{FOLDER}/{MESH_NAME}"
PAINT_PATH = f"{FOLDER}/{PAINT_NAME}"
SOURCE = PROJECT / f"Art/Export/Arena/Warmerdamm/{MESH_NAME}.glb"
SOURCE_HASH_TAG = "WS2SourceSha256"
PACKAGE_DIR = PROJECT / "Content/Art/Arena/Warmerdamm"
TARGET_BOUNDS = ((-125.0, -23.0, 0.0), (125.0, 23.0, 58.0))
MAX_TRIANGLES = 1400
BASE_COLOR_GAIN = 0.38
ROUGHNESS = 0.82
SPECULAR = 0.16
ASSETS = unreal.EditorAssetLibrary
MATERIALS = unreal.MaterialEditingLibrary
PROPERTIES = unreal.MaterialProperty


def source_geometry():
    with SOURCE.open("rb") as stream:
        header = stream.read(20)
        require(len(header) == 20, f"Incomplete GLB header: {SOURCE}")
        magic, version, length, chunk_size, chunk_type = struct.unpack("<4sIII4s", header)
        require(magic == b"glTF" and version == 2 and length == SOURCE.stat().st_size
                and chunk_type == b"JSON" and 0 < chunk_size <= length - 20,
                f"Invalid glTF 2.0 container: {SOURCE}")
        document = json.loads(stream.read(chunk_size))

    meshes = document.get("meshes", [])
    require(len(meshes) == 1 and len(meshes[0]["primitives"]) == 1,
            "The moving planter must supply one mesh and one primitive")
    require(not document.get("images") and not document.get("textures"),
            "The moving planter uses painted vertices without texture dependencies")
    primitive = meshes[0]["primitives"][0]
    attributes = primitive["attributes"]
    require(primitive.get("mode", 4) == 4 and "POSITION" in attributes and "COLOR_0" in attributes,
            "The moving planter requires triangle geometry with COLOR_0")
    accessors = document["accessors"]
    positions = accessors[attributes["POSITION"]]["count"]
    colors = accessors[attributes["COLOR_0"]]["count"]
    elements = accessors[primitive["indices"]]["count"] if "indices" in primitive else positions
    require(0 < positions == colors and 0 < elements <= MAX_TRIANGLES * 3 and elements % 3 == 0,
            f"Unexpected moving planter geometry: positions={positions}, colors={colors}, elements={elements}")
    return {"path": SOURCE.relative_to(PROJECT).as_posix(), "sha256": digest(SOURCE),
            "coloredVertices": colors, "triangles": elements // 3}


def legacy_hashes():
    names = ["SM_Warmerdamm_Hedge", *(f"SM_Warmerdamm_Hedge_LOD{lod}" for lod in range(1, 4))]
    return {f"{name}.uasset": digest(PACKAGE_DIR / f"{name}.uasset") for name in names}


def import_mesh():
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    material_settings = pipeline.get_editor_property("material_pipeline")
    material_settings.set_editor_property("import_materials", False)
    material_settings.get_editor_property("texture_pipeline").set_editor_property("import_textures", False)
    mesh_settings = pipeline.get_editor_property("mesh_pipeline")
    mesh_settings.set_editor_property("collision", False)
    mesh_settings.set_editor_property("build_nanite", False)
    options = unreal.InterchangePipelineStackOverride()
    options.add_pipeline(pipeline)
    return import_target(SOURCE, MESH_PATH, options)


def create_paint():
    paint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        PAINT_NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    require(isinstance(paint, unreal.Material), f"Could not create {PAINT_PATH}")
    paint.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    color = MATERIALS.create_material_expression(paint, unreal.MaterialExpressionVertexColor, -540, 0)
    gain = MATERIALS.create_material_expression(paint, unreal.MaterialExpressionMultiply, -310, 0)
    gain.set_editor_property("const_b", BASE_COLOR_GAIN)
    require(MATERIALS.connect_material_expressions(color, "", gain, "A")
            and MATERIALS.connect_material_property(gain, "", PROPERTIES.MP_BASE_COLOR),
            "Could not connect the moving planter's vertex paint")
    for prop, value, height in ((PROPERTIES.MP_ROUGHNESS, ROUGHNESS, 150),
                                (PROPERTIES.MP_SPECULAR, SPECULAR, 250)):
        constant = MATERIALS.create_material_expression(paint, unreal.MaterialExpressionConstant, -310, height)
        constant.set_editor_property("r", value)
        require(MATERIALS.connect_material_property(constant, "", prop), f"Could not connect {prop}")
    MATERIALS.recompile_material(paint)
    return paint


def verify_paint(paint):
    require(isinstance(paint, unreal.Material) and paint.get_path_name() == f"{PAINT_PATH}.{PAINT_NAME}",
            f"Missing moving planter material: {PAINT_PATH}")
    require(paint.get_editor_property("shading_model") == unreal.MaterialShadingModel.MSM_DEFAULT_LIT,
            "The planter paint must respond to arena lighting")
    base = MATERIALS.get_material_property_input_node(paint, PROPERTIES.MP_BASE_COLOR)
    require(isinstance(base, unreal.MaterialExpressionMultiply)
            and abs(base.get_editor_property("const_b") - BASE_COLOR_GAIN) < 0.001
            and any(isinstance(node, unreal.MaterialExpressionVertexColor)
                    for node in MATERIALS.get_inputs_for_material_expression(paint, base)),
            "The moving planter must use the calibrated vertex paint as its base color")
    for prop, expected in ((PROPERTIES.MP_ROUGHNESS, ROUGHNESS), (PROPERTIES.MP_SPECULAR, SPECULAR)):
        node = MATERIALS.get_material_property_input_node(paint, prop)
        require(isinstance(node, unreal.MaterialExpressionConstant)
                and abs(node.get_editor_property("r") - expected) < 0.001,
                f"The moving planter has an unexpected material input for {prop}")
    require(MATERIALS.get_material_property_input_node(paint, PROPERTIES.MP_WORLD_POSITION_OFFSET) is None,
            "The moving planter material must preserve the authored footprint")
    return {"asset": paint.get_path_name(), "baseColorGain": BASE_COLOR_GAIN,
            "roughness": ROUGHNESS, "specular": SPECULAR}


def verify_mesh(mesh, paint, source):
    require(isinstance(mesh, unreal.StaticMesh) and mesh.get_path_name() == f"{MESH_PATH}.{MESH_NAME}",
            f"Missing moving planter static mesh: {MESH_PATH}")
    require(ASSETS.get_metadata_tag(mesh, SOURCE_HASH_TAG) == source["sha256"],
            "The saved moving planter does not match the current GLB")
    require(mesh.get_num_lods() == 1, "The moving planter must have one authored LOD")
    triangles = mesh.get_num_triangles(0)
    require(triangles == source["triangles"], f"Moving planter imported {triangles} triangles instead of {source['triangles']}")
    require(mesh.get_num_sections(0) == 1 and len(mesh.get_editor_property("static_materials")) == 1
            and mesh.get_material(0) == paint, "The moving planter must have one dedicated paint section")

    box = mesh.get_bounding_box()
    bounds = [(box.min.x, box.min.y, box.min.z), (box.max.x, box.max.y, box.max.z)]
    tolerances = (1.25, 0.23, 0.29)
    require(all(abs(value - expected) <= tolerance
                for actual, target in zip(bounds, TARGET_BOUNDS)
                for value, expected, tolerance in zip(actual, target, tolerances)),
            f"Invalid moving planter bounds or floor pivot in cm: {bounds}")
    return {"asset": mesh.get_path_name(), "lodCount": 1, "triangles": triangles, "sections": 1,
            "materialSlots": 1, "boundsCm": bounds,
            "extentCm": [high - low for low, high in zip(*bounds)],
            "lod0PaintSwatches": verify_render_colors(mesh, MESH_PATH)}


def main():
    report_env = os.environ.get("WS2_PARK_PLANTER_REPORT")
    require(report_env, "Set WS2_PARK_PLANTER_REPORT to a new absolute path outside the project")
    output = absolute(report_env)
    require(output.suffix.lower() == ".json" and not output.is_relative_to(PROJECT) and not output.exists(),
            f"Use a new JSON path outside the project: {output}")
    output.parent.mkdir(parents=True, exist_ok=True)
    verify_only = os.environ.get("WS2_PARK_PLANTER_VERIFY") == "1"
    mode = "verify" if verify_only else "import"
    report = {"result": "FAIL", "mode": mode}

    try:
        before = legacy_hashes()
        report["source"] = source_geometry()
        packages = {path: PACKAGE_DIR / f"{path.rsplit('/', 1)[1]}.uasset" for path in (MESH_PATH, PAINT_PATH)}
        if verify_only:
            require(all(file.is_file() for file in packages.values()), "Missing saved moving planter packages")
            package_hashes = {path: digest(file) for path, file in packages.items()}
            mesh = ASSETS.load_asset(MESH_PATH)
            paint = ASSETS.load_asset(PAINT_PATH)
        else:
            require(not any(file.exists() or ASSETS.does_asset_exist(path) for path, file in packages.items()),
                    "Moving planter package already exists. Use WS2_PARK_PLANTER_VERIFY=1 to verify it")
            mesh = import_mesh()
            require(isinstance(mesh, unreal.StaticMesh), f"Could not import {SOURCE}")
            paint = create_paint()
            mesh.set_material(0, paint)
            ASSETS.set_metadata_tag(mesh, SOURCE_HASH_TAG, report["source"]["sha256"])

        report["material"] = verify_paint(paint)
        report["mesh"] = verify_mesh(mesh, paint, report["source"])
        if not verify_only:
            for asset in (paint, mesh):
                require(ASSETS.save_loaded_asset(asset, only_if_is_dirty=False),
                        f"Could not save {asset.get_path_name()}")
        require(legacy_hashes() == before, "A legacy Warmer Damm hedge package changed")
        report["legacyHedgeSha256"] = before
        report["packageSha256"] = {path: digest(file) for path, file in packages.items()}
        if verify_only:
            require(report["packageSha256"] == package_hashes, "A verified moving planter package changed on disk")
        report["result"] = "PASS"
    except Exception as error:
        report["error"] = str(error)
        raise
    finally:
        with output.open("x", encoding="utf-8") as file:
            json.dump(report, file, indent=2)
            file.write("\n")
    unreal.log(f"WS2_PARK_PLANTER_OK mode={mode} report={output}")


if __name__ == "__main__":
    main()
