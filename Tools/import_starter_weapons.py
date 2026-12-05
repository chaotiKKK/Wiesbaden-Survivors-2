"""Import or verify the authored WiesbadenSurvivors2 starter weapon assets.

Run in UnrealEditor-Cmd with -run=pythonscript and this file as -script.
WS2_WEAPON_ART_VERIFY=1 checks saved packages without writing asset files.
WS2_WEAPON_ART_IMPORT=dart adds only the new dart pair using the existing weapon paint.
WS2_WEAPON_ART_REPLACE=loeschwasser or sniper updates just that starter mesh and icon.
WS2_WEAPON_ART_REPORT optionally names a fresh absolute JSON path outside the project.
"""

import json
import os
from pathlib import Path
import re
import struct
import sys
from tempfile import TemporaryDirectory

import unreal


PROJECT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))

from import_armored_tank import absolute, digest, import_target, require
from ue_import import fbx_options


WEAPON_IDS = (
    "pistol", "smg", "shotgun", "chaingun", "sniper", "railgun", "loeschwasser",
    "nunchaku", "tesla", "musiknoten", "wrench", "sonic", "ratschlaege", "hammer",
    "dart",
)
RETAINED_WEAPON_IDS = {"nunchaku"}
WEAPONS_FOLDER = "/Game/Art/Weapons"
STARTER_FOLDER = f"{WEAPONS_FOLDER}/Starter"
MATERIAL_NAME = "M_WS2WeaponPaint"
MATERIAL_PATH = f"{WEAPONS_FOLDER}/{MATERIAL_NAME}"
SPRITE_SIZE = 256
MAX_TRIANGLES = 650
ROUGHNESS = 0.68


def asset_file(package_path):
    return PROJECT / "Content" / (package_path.removeprefix("/Game/") + ".uasset")


def read_sources():
    roster = json.loads((PROJECT / "Content/Data/characters.json").read_text(encoding="utf-8-sig"))
    starters = {hero["startWeapon"] for hero in roster}
    covered = starters | RETAINED_WEAPON_IDS
    expected = set(WEAPON_IDS)
    require(covered == expected, f"Starter roster differs: missing={expected - covered}, new={covered - expected}")

    sources = {}
    for weapon in WEAPON_IDS:
        mesh_name = f"SM_WS2Starter_{weapon}"
        sprite_name = f"T_WS2Starter_{weapon}"
        fbx = PROJECT / "Art/Export/Weapons/Starter" / f"{mesh_name}.fbx"
        sprite = PROJECT / "Art/Textures/Weapons/Starter" / f"{sprite_name}.png"
        require(fbx.is_file() and fbx.stat().st_size > 1024, f"Missing or incomplete weapon FBX: {fbx}")
        require(sprite.is_file(), f"Missing weapon sprite: {sprite}")
        with sprite.open("rb") as image:
            header = image.read(33)
        require(len(header) == 33 and header[:16] == b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR",
                f"Invalid PNG header: {sprite}")
        require(struct.unpack(">IIBB", header[16:26]) == (SPRITE_SIZE, SPRITE_SIZE, 8, 6),
                f"Expected a {SPRITE_SIZE}x{SPRITE_SIZE} RGBA8 sprite: {sprite}")
        sources[weapon] = (fbx, sprite, f"{STARTER_FOLDER}/{mesh_name}", f"{STARTER_FOLDER}/{sprite_name}")
    return sources


def mesh_import_options():
    options = fbx_options(chained_lods=False)
    options.lod_number = 1
    settings = options.static_mesh_import_data
    settings.generate_lightmap_u_vs = False
    settings.auto_generate_collision = False
    settings.build_nanite = False
    settings.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
    return options


def sprite_settings():
    return {
        "srgb": True,
        "compression_settings": unreal.TextureCompressionSettings.TC_EDITOR_ICON,
        "compression_no_alpha": False,
        "lod_group": unreal.TextureGroup.TEXTUREGROUP_UI,
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        "filter": unreal.TextureFilter.TF_BILINEAR,
        "address_x": unreal.TextureAddress.TA_CLAMP,
        "address_y": unreal.TextureAddress.TA_CLAMP,
    }


def build_material():
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        MATERIAL_NAME, WEAPONS_FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    require(isinstance(material, unreal.Material), "Weapon paint material creation failed")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    editor = unreal.MaterialEditingLibrary
    paint = editor.create_material_expression(material, unreal.MaterialExpressionVertexColor, -320, 0)
    roughness = editor.create_material_expression(material, unreal.MaterialExpressionConstant, -320, 175)
    roughness.set_editor_property("r", ROUGHNESS)
    require(editor.connect_material_property(paint, "", unreal.MaterialProperty.MP_BASE_COLOR),
            "Could not connect vertex color to weapon paint")
    require(editor.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS),
            "Could not connect weapon paint roughness")
    editor.recompile_material(material)
    return material


def verify_material(material):
    require(isinstance(material, unreal.Material), f"Missing weapon paint material: {MATERIAL_PATH}")
    require(material.get_editor_property("shading_model") == unreal.MaterialShadingModel.MSM_DEFAULT_LIT,
            "Weapon paint must respond to level lighting")
    require(material.get_editor_property("used_with_instanced_static_meshes"),
            "Weapon paint must support instanced meshes")
    get_input = unreal.MaterialEditingLibrary.get_material_property_input_node
    inputs = unreal.MaterialProperty
    require(isinstance(get_input(material, inputs.MP_BASE_COLOR), unreal.MaterialExpressionVertexColor),
            "Weapon paint base color must use FBX vertex colors")
    roughness = get_input(material, inputs.MP_ROUGHNESS)
    require(isinstance(roughness, unreal.MaterialExpressionConstant)
            and abs(roughness.get_editor_property("r") - ROUGHNESS) <= 0.001,
            "Weapon paint has unexpected roughness")
    require(get_input(material, inputs.MP_WORLD_POSITION_OFFSET) is None,
            "Weapon paint must preserve the static mesh shape")
    return material.get_path_name()


def read_lod0_color_channels(mesh, package):
    # The FBX exporter reads LOD0's color vertex buffer in commandlets.
    # EditorStaticMeshLibrary delegates to the unavailable editor subsystem.
    options = unreal.FbxExportOption()
    options.set_editor_property("ascii", True)
    options.set_editor_property("vertex_color", True)
    options.set_editor_property("export_source_mesh", False)
    options.set_editor_property("level_of_detail", False)
    options.set_editor_property("collision", False)
    with TemporaryDirectory(prefix="ws2-weapon-art-") as folder:
        path = Path(folder) / "lod0.fbx"
        task = unreal.AssetExportTask()
        task.object = mesh
        task.filename = str(path)
        task.automated = True
        task.prompt = False
        task.replace_identical = False
        task.exporter = unreal.StaticMeshExporterFBX()
        task.options = options
        require(unreal.Exporter.run_asset_export_task(task) and path.is_file(),
                f"{package} could not export LOD0 for vertex-paint verification")
        data = path.read_text(encoding="utf-8-sig")
    colors = re.search(r"\bColors\s*:\s*\*(\d+)\s*\{\s*a\s*:\s*([^}]+)\}", data)
    require(colors is not None and "LayerElementColor:" in data, f"{package} has no LOD0 vertex colors")
    channels = [round(float(component), 5) for component in colors[2].strip().rstrip(",").split(",")]
    require(len(channels) == int(colors[1]) and len(channels) % 4 == 0,
            f"{package} exported malformed LOD0 RGBA channels")
    return channels


def verify_render_colors(mesh, package):
    channels = read_lod0_color_channels(mesh, package)
    swatches = {tuple(channels[index:index + 3]) for index in range(0, len(channels), 4)}
    require(len(swatches) >= 3, f"{package} lost its vertex paint palette: {len(swatches)} color(s)")
    return len(swatches)


def verify_mesh(mesh, material, package, weapon):
    require(isinstance(mesh, unreal.StaticMesh), f"Missing starter static mesh: {package}")
    require(mesh.get_num_lods() == 1, f"{package} must contain one authored LOD")
    triangles = mesh.get_num_triangles(0)
    require(0 < triangles <= MAX_TRIANGLES, f"{package} triangle count out of budget: {triangles}")
    require(len(mesh.get_editor_property("static_materials")) == 1 and mesh.get_material(0) == material,
            f"{package} must use the shared paint material in slot zero")
    require(mesh.get_num_sections(0) == 1, f"{package} must have one painted draw section")

    box = mesh.get_bounding_box()
    minimum = [box.min.x, box.min.y, box.min.z]
    maximum = [box.max.x, box.max.y, box.max.z]
    if weapon == "dart":
        valid_length = -17 <= minimum[0] <= -14 and 12 <= maximum[0] <= 15
    else:
        valid_length = -33 <= minimum[0] <= -5 and 22 <= maximum[0] <= 67 and maximum[0] > abs(minimum[0])
    require(valid_length,
            f"{package} has an invalid grip origin or forward axis: {minimum} to {maximum} cm")
    for axis in (1, 2):
        require(-25 <= minimum[axis] < 0 < maximum[axis] <= 25,
                f"{package} exceeds the authored size envelope: {minimum} to {maximum} cm")
    palette_size = verify_render_colors(mesh, package)
    return {"asset": mesh.get_path_name(), "lodCount": 1, "triangles": triangles, "materialSlots": 1,
            "vertexColors": True, "lod0PaintSwatches": palette_size, "boundsCm": [minimum, maximum]}


def verify_sprite(sprite, settings, package):
    require(isinstance(sprite, unreal.Texture2D), f"Missing starter sprite: {package}")
    size = [sprite.blueprint_get_size_x(), sprite.blueprint_get_size_y()]
    require(size == [SPRITE_SIZE, SPRITE_SIZE], f"{package} has unexpected dimensions: {size}")
    for name, expected in settings.items():
        actual = sprite.get_editor_property(name)
        require(actual == expected, f"{package} {name} differs: {actual} != {expected}")
    return {"asset": sprite.get_path_name(), "dimensions": size, "srgb": True, "format": "RGBA8"}


def main():
    report_path = os.environ.get("WS2_WEAPON_ART_REPORT")
    if report_path:
        report_path = absolute(report_path)
        require(report_path.suffix.lower() == ".json" and not report_path.is_relative_to(PROJECT),
                "Use a JSON report destination outside the project")
        require(not report_path.exists(), f"Use a fresh report path: {report_path}")
        report_path.parent.mkdir(parents=True, exist_ok=True)

    verify_only = os.environ.get("WS2_WEAPON_ART_VERIFY") == "1"
    import_only = os.environ.get("WS2_WEAPON_ART_IMPORT")
    replace_only = os.environ.get("WS2_WEAPON_ART_REPLACE")
    require(import_only in (None, "dart") and not (verify_only and import_only),
            "WS2_WEAPON_ART_IMPORT only supports dart in import mode")
    require(replace_only in (None, "loeschwasser", "sniper") and not (replace_only and (verify_only or import_only)),
            "WS2_WEAPON_ART_REPLACE only supports loeschwasser or sniper without another mode")
    use_saved_material = verify_only or import_only is not None or replace_only is not None
    mode = "verify" if verify_only else f"replace-{replace_only}" if replace_only else "import-dart" if import_only else "import"
    report = {"result": "FAIL", "mode": mode, "assets": {}, "saved": []}
    assets = unreal.EditorAssetLibrary
    try:
        sources = read_sources()
        selected = replace_only or import_only
        if selected:
            sources = {selected: sources[selected]}
        packages = [MATERIAL_PATH]
        for _, _, mesh_path, sprite_path in sources.values():
            packages.extend((mesh_path, sprite_path))
        for package in packages:
            if verify_only or replace_only or (use_saved_material and package == MATERIAL_PATH):
                require(asset_file(package).is_file(), f"Missing saved starter package: {package}")
            else:
                require(not asset_file(package).exists() and not assets.does_asset_exist(package),
                        f"Starter package already exists. Verify with WS2_WEAPON_ART_VERIFY=1: {package}")

        material = assets.load_asset(MATERIAL_PATH) if use_saved_material else build_material()
        report["material"] = verify_material(material)
        loaded = [] if use_saved_material else [(MATERIAL_PATH, material)]
        settings = sprite_settings()
        for weapon, (fbx, png, mesh_path, sprite_path) in sources.items():
            if verify_only:
                mesh = assets.load_asset(mesh_path)
                sprite = assets.load_asset(sprite_path)
            else:
                if replace_only:
                    saved_mesh = assets.load_asset(mesh_path)
                    require(isinstance(saved_mesh, unreal.StaticMesh) and saved_mesh.get_material(0) == material,
                            f"Refusing to replace an unmanaged starter mesh: {mesh_path}")
                    require(isinstance(assets.load_asset(sprite_path), unreal.Texture2D),
                            f"Refusing to replace an unmanaged starter sprite: {sprite_path}")
                mesh = import_target(fbx, mesh_path, mesh_import_options(), replace_existing=bool(replace_only))
                require(isinstance(mesh, unreal.StaticMesh), f"Starter FBX import failed: {fbx}")
                mesh.set_material(0, material)
                sprite = import_target(png, sprite_path, replace_existing=bool(replace_only))
                require(isinstance(sprite, unreal.Texture2D), f"Starter sprite import failed: {png}")
                for key, value in settings.items():
                    sprite.set_editor_property(key, value)

            report["assets"][weapon] = {
                "fbxSha256": digest(fbx),
                "spriteSha256": digest(png),
                "mesh": verify_mesh(mesh, material, mesh_path, weapon),
                "sprite": verify_sprite(sprite, settings, sprite_path),
            }
            loaded.extend(((mesh_path, mesh), (sprite_path, sprite)))

        if not verify_only:
            for package, asset in loaded:
                require(assets.save_loaded_asset(asset, only_if_is_dirty=False),
                        f"Could not save starter package: {package}")
                report["saved"].append(package)
        for package in packages:
            require(asset_file(package).is_file(), f"Missing starter package on disk: {package}")
        report["result"] = "PASS"
        unreal.log(f"WS2_WEAPON_ART_OK mode={mode} meshes={len(sources)} sprites={len(sources)}")
    except Exception as error:
        report["error"] = str(error)
        unreal.log_error(f"WS2_WEAPON_ART_FAILED mode={mode} {error}")
        raise
    finally:
        if report_path:
            report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
