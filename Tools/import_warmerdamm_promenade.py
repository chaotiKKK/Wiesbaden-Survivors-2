"""Import or independently verify two authored Warmer Damm promenade meshes.

Run this script with UnrealEditor-Cmd -run=pythonscript. Set
WS2_PARK_PROMENADE_REPORT to a fresh absolute JSON path outside the project.
WS2_PARK_PROMENADE_VERIFY=1 checks saved packages without modifying them.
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
from import_warmerdamm_moving_planter import PAINT_PATH, verify_paint


FOLDER = "/Game/Art/Arena/Warmerdamm"
PACKAGE_DIR = PROJECT / "Content/Art/Arena/Warmerdamm"
SOURCE_DIR = PROJECT / "Art/Export/Arena/Warmerdamm"
SOURCE_HASH_TAG = "WS2SourceSha256"
SPECS = {
    "SM_Warmerdamm_ParkShelter": (((-100.0, -80.0, 0.0), (100.0, 80.0, 165.0)), 1800),
    "SM_Warmerdamm_PromenadeLamp": (((-22.5, -22.5, 0.0), (22.5, 22.5, 334.0)), 900),
}
BOUNDS_TOLERANCE_CM = 0.08
ASSETS = unreal.EditorAssetLibrary


def require_bounds(bounds, expected, label):
    require(len(bounds) == 2 and all(len(point) == 3 for point in bounds)
            and all(abs(axis - target) <= BOUNDS_TOLERANCE_CM
                    for actual, want in zip(bounds, expected) for axis, target in zip(actual, want)),
            f"{label} must have centered XY bounds and a floor pivot. Expected {expected}, found {bounds}")


def source_geometry(source, expected_bounds, limit):
    with source.open("rb") as stream:
        header = stream.read(20)
        require(len(header) == 20, f"Incomplete GLB header: {source}")
        magic, version, length, chunk_size, chunk_type = struct.unpack("<4sIIII", header)
        require(magic == b"glTF" and version == 2 and length == source.stat().st_size
                and chunk_type == 0x4E4F534A and 0 < chunk_size <= length - 20,
                f"Invalid glTF 2.0 container: {source}")
        document = json.loads(stream.read(chunk_size))

    meshes = document.get("meshes", [])
    require(len(meshes) == 1 and len(meshes[0].get("primitives", [])) == 1,
            f"{source.name} must supply one mesh and one primitive")
    require(len(document.get("materials", [])) == 1
            and not document.get("images") and not document.get("textures"),
            f"{source.name} must supply one paint material with no textures")
    primitive = meshes[0]["primitives"][0]
    attributes = primitive["attributes"]
    require(primitive.get("mode", 4) == 4 and primitive.get("material") == 0
            and "POSITION" in attributes and "COLOR_0" in attributes,
            f"{source.name} must supply triangle geometry with COLOR_0")

    accessors = document["accessors"]
    points = accessors[attributes["POSITION"]]
    colors = accessors[attributes["COLOR_0"]]
    elements = accessors[primitive["indices"]]["count"] if "indices" in primitive else points["count"]
    require(points["type"] == "VEC3" and colors["type"] in ("VEC3", "VEC4")
            and 0 < points["count"] == colors["count"] and 0 < elements <= limit * 3 and elements % 3 == 0,
            f"{source.name} has invalid geometry or exceeds its {limit}-triangle budget")
    # glTF stores meters with Y up. Both fixtures are symmetric in X and depth.
    bounds = [[point[index] * 100.0 for index in (0, 2, 1)] for point in (points["min"], points["max"])]
    require_bounds(bounds, expected_bounds, source.name)
    return {"path": source.relative_to(PROJECT).as_posix(), "sha256": digest(source),
            "coloredVertices": colors["count"], "triangles": elements // 3, "boundsCm": bounds}


def protected_hashes():
    files = sorted(path for path in PACKAGE_DIR.rglob("*.uasset") if path.stem not in SPECS)
    names = {path.stem for path in files if path.parent == PACKAGE_DIR}
    require({"SM_Warmerdamm_Bandstand", "SM_Warmerdamm_Lamp", "SM_Warmerdamm_Wayfinder",
             "SM_Warmerdamm_MusicPavilion", PAINT_PATH.rsplit("/", 1)[1]}.issubset(names),
            "At least one existing Warmer Damm prop or the shared paint package is missing")
    return {path.relative_to(PACKAGE_DIR).as_posix(): digest(path) for path in files}


def import_mesh(source, package, paint, source_info):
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
    ASSETS.set_metadata_tag(mesh, SOURCE_HASH_TAG, source_info["sha256"])
    return mesh


def verify_mesh(mesh, name, package, paint, source_info):
    require(isinstance(mesh, unreal.StaticMesh) and mesh.get_path_name() == f"{package}.{name}",
            f"Missing static mesh: {package}")
    require(ASSETS.get_metadata_tag(mesh, SOURCE_HASH_TAG) == source_info["sha256"],
            f"{package} does not match the current GLB")
    require(mesh.get_num_lods() == 1, f"{package} must contain one authored LOD")
    triangles = mesh.get_num_triangles(0)
    require(triangles == source_info["triangles"],
            f"{package} imported {triangles} triangles instead of {source_info['triangles']}")
    require(mesh.get_num_sections(0) == 1 and len(mesh.get_editor_property("static_materials")) == 1
            and mesh.get_material(0) == paint, f"{package} must bind the shared paint in one section")

    box = mesh.get_bounding_box()
    bounds = [(box.min.x, box.min.y, box.min.z), (box.max.x, box.max.y, box.max.z)]
    require_bounds(bounds, SPECS[name][0], package)
    return {"asset": mesh.get_path_name(), "lodCount": 1, "triangles": triangles, "sections": 1,
            "materialSlots": 1, "boundsCm": bounds,
            "extentCm": [high - low for low, high in zip(*bounds)],
            "lod0PaintSwatches": verify_render_colors(mesh, package)}


def main():
    report_env = os.environ.get("WS2_PARK_PROMENADE_REPORT")
    require(report_env, "Set WS2_PARK_PROMENADE_REPORT to a new absolute path outside the project")
    output = absolute(report_env)
    require(output.suffix.lower() == ".json" and not output.is_relative_to(PROJECT),
            f"Use a new JSON path outside the project: {output}")
    output.parent.mkdir(parents=True, exist_ok=True)
    verify_only = os.environ.get("WS2_PARK_PROMENADE_VERIFY") == "1"
    mode = "verify" if verify_only else "import"
    report = {"result": "FAIL", "mode": mode}

    with output.open("x", encoding="utf-8") as file:
        try:
            protected = protected_hashes()
            sources = {name: SOURCE_DIR / f"{name}.glb" for name in SPECS}
            report["source"] = {name: source_geometry(source, *SPECS[name]) for name, source in sources.items()}
            paint = ASSETS.load_asset(PAINT_PATH)
            report["material"] = verify_paint(paint)
            files = {name: PACKAGE_DIR / f"{name}.uasset" for name in sources}
            existing = {name: digest(path) for name, path in files.items() if path.is_file()}
            if verify_only:
                require(existing.keys() == files.keys(), "One or both saved promenade meshes are missing")

            pending = []
            report["mesh"] = {}
            for name, source in sources.items():
                package = f"{FOLDER}/{name}"
                source_info = report["source"][name]
                if name in existing:
                    mesh = ASSETS.load_asset(package)
                else:
                    require(not ASSETS.does_asset_exist(package), f"Unexpected unsaved package {package}")
                    mesh = import_mesh(source, package, paint, source_info)
                    pending.append(mesh)
                report["mesh"][name] = verify_mesh(mesh, name, package, paint, source_info)

            for mesh in pending:
                require(ASSETS.save_loaded_asset(mesh, only_if_is_dirty=False),
                        f"Could not save {mesh.get_path_name()}")
            require(protected_hashes() == protected, "An existing Warmer Damm package changed on disk")
            report["protectedPackageSha256"] = protected
            report["packageSha256"] = {name: digest(path) for name, path in files.items()}
            require(all(report["packageSha256"][name] == sha256 for name, sha256 in existing.items()),
                    "A saved promenade mesh changed during verification")
            report["result"] = "PASS"
        except Exception as error:
            report["error"] = str(error)
            raise
        finally:
            json.dump(report, file, indent=2)
            file.write("\n")
    unreal.log(f"WS2_PARK_PROMENADE_OK mode={mode} report={output}")


if __name__ == "__main__":
    main()
