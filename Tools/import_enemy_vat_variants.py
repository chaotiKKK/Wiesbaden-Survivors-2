"""Import or verify authored arena enemy meshes, atlases and material."""

import json
import os
from pathlib import Path
import sys

import unreal

PROJECT = Path(unreal.Paths.project_dir()).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))

from build_vat_assets import build_material, report as material_report
from import_armored_tank import (
    absolute, digest, import_target, read_sources, require,
    texture_settings, verify_mesh, verify_texture,
)
from import_starter_weapons import verify_render_colors
from ue_import import fbx_options


TARGETS = {
    "infantry": ("SM_RunnerFeral", "SM_WalkerWeathered"),
    "swarm": ("SM_SwarmBrood",),
    "shooter": ("SM_ShooterLookout",),
    "healer": ("SM_HealerMedic",),
    "ranged_art": ("SM_SpitterReservoir", "SM_EnemyMortar"),
    "tank_paint": ("SM_TankFieldArmor",),
}
MATERIAL_PATH = "/Game/Art/M_WS2CrowdVAT"
PROTECTED = (
    "Content/Art/M_WS2VAT.uasset",
    "Content/Art/Enemies/Slice/SM_Runner.uasset",
    "Content/Art/Enemies/Slice/SM_Walker.uasset",
    "Content/Art/Enemies/Slice/SM_TankArmored.uasset",
    "Content/Art/VAT/SM_Runner_VAT.uasset",
    "Content/Art/VAT/SM_Walker_VAT.uasset",
    "Content/Art/VAT/SM_TankArmored_VAT.uasset",
)


def asset_file(package):
    return PROJECT / "Content" / (package.removeprefix("/Game/") + ".uasset")


def verify_material(material):
    require(isinstance(material, unreal.Material), "Infantry VAT material is missing")
    require(material.get_editor_property("used_with_instanced_static_meshes"),
            "Infantry VAT material cannot render on an instanced mesh")
    editor = unreal.MaterialEditingLibrary
    transform = editor.get_material_property_input_node(
        material, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    require(isinstance(transform, unreal.MaterialExpressionTransform)
            and transform.get_editor_property("transform_source_type")
            == unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE
            and transform.get_editor_property("transform_type")
            == unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD,
            "Infantry VAT displacement must transform from instance to world space")


def main():
    out = absolute(os.environ["WS2_ENEMY_VARIANT_REPORT"])
    require(out.suffix == ".json" and not out.is_relative_to(PROJECT), "Use a JSON report outside the project")
    require(not out.exists(), "Choose a new report destination")
    out.parent.mkdir(parents=True, exist_ok=True)
    verify_only = os.environ.get("WS2_ENEMY_VARIANT_VERIFY") == "1"
    target = os.environ.get("WS2_ENEMY_VARIANT_TARGET", "infantry")
    require(target in TARGETS, f"Unknown enemy variant target: {target}")
    names = TARGETS[target]
    reuse_material = target != "infantry"
    protected = PROTECTED
    if reuse_material:
        protected += (
            "Content/Art/M_WS2CrowdVAT.uasset",
            "Content/Art/Enemies/Slice/SM_RunnerFeral.uasset",
            "Content/Art/Enemies/Slice/SM_WalkerWeathered.uasset",
            "Content/Art/Enemies/Slice/SM_Swarm.uasset",
            "Content/Art/Enemies/Slice/SM_Shooter.uasset",
            "Content/Art/VAT/SM_RunnerFeral_VAT.uasset",
            "Content/Art/VAT/SM_WalkerWeathered_VAT.uasset",
            "Content/Art/VAT/SM_Swarm_VAT.uasset",
            "Content/Art/VAT/SM_Shooter_VAT.uasset",
        )
    if target in {"shooter", "healer"}:
        protected += (
            "Content/Art/Enemies/Slice/SM_SwarmBrood.uasset",
            "Content/Art/VAT/SM_SwarmBrood_VAT.uasset",
        )
    if target == "healer":
        protected += (
            "Content/Art/Enemies/Slice/SM_Healer.uasset",
            "Content/Art/Enemies/Slice/SM_ShooterLookout.uasset",
            "Content/Art/VAT/SM_Healer_VAT.uasset",
            "Content/Art/VAT/SM_ShooterLookout_VAT.uasset",
        )
    if target == "ranged_art":
        protected += tuple(
            path
            for name in ("SM_Spitter", "SM_Mortar", "SM_HealerMedic", "SM_ShooterLookout", "SM_SwarmBrood")
            for path in (f"Content/Art/Enemies/Slice/{name}.uasset", f"Content/Art/VAT/{name}_VAT.uasset")
        )
    if target == "tank_paint":
        protected += ("Content/Art/Enemies/Slice/SM_Tank.uasset", "Content/Art/VAT/SM_Tank_VAT.uasset")
    report = {"result": "FAIL", "mode": "verify" if verify_only else "import", "target": target, "assets": {}}
    triangle_limit = {"swarm": 600, "shooter": 850, "healer": 1500, "ranged_art": 850, "tank_paint": 400}.get(target, 900)
    legacy = {path: digest(PROJECT / path) for path in protected}
    try:
        entries = {}
        for name in names:
            fbx = PROJECT / f"Art/Export/Enemies/Slice/{name}.fbx"
            png = PROJECT / f"Art/Textures/VAT/{name}_VAT.png"
            metadata = png.with_suffix(".json")
            data = read_sources(fbx, png, metadata, asset=name)
            if target == "tank_paint":
                previous = metadata.with_name("SM_TankArmored_VAT.json")
                base = json.loads(previous.read_text(encoding="utf-8-sig"))
                keys = ("atlasSha256", "atlasWidth", "frames", "fps", "extentUnits", "unrealBaseVerticesCm", "triangles")
                require(all(data[key] == base[key] for key in keys), "Tank paint changed the original animation or geometry")
            entries[name] = (fbx, png, data)

        mesh_paths = {name: f"/Game/Art/Enemies/Slice/{name}" for name in names}
        atlas_paths = {name: f"/Game/Art/VAT/{name}_VAT" for name in names}
        if not verify_only:
            targets = (*mesh_paths.values(), *atlas_paths.values())
            if not reuse_material:
                targets += (MATERIAL_PATH,)
            require(all(not asset_file(path).exists() and not unreal.EditorAssetLibrary.does_asset_exist(path)
                        for path in targets), "Authored variant already exists. Use verify mode to inspect it.")
        if verify_only or reuse_material:
            material = unreal.load_asset(MATERIAL_PATH)
        else:
            material = build_material(MATERIAL_PATH, instance_palette=True, save=False)
            require(not material_report["failed"], material_report["failed"])
        verify_material(material)
        loaded = [] if reuse_material else [material]
        settings = texture_settings()
        for name, (fbx, png, data) in entries.items():
            if verify_only:
                mesh = unreal.load_asset(mesh_paths[name])
                atlas = unreal.load_asset(atlas_paths[name])
            else:
                options = fbx_options(chained_lods=False)
                options.lod_number = 1
                mesh_settings = options.static_mesh_import_data
                mesh_settings.generate_lightmap_u_vs = False
                mesh_settings.auto_generate_collision = False
                mesh_settings.build_nanite = False
                mesh_settings.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
                mesh = import_target(fbx, mesh_paths[name], options)
                atlas = import_target(png, atlas_paths[name])
                for key, value in settings.items():
                    atlas.set_editor_property(key, value)
                mesh.set_material(0, material)
            obj = out.with_name(f"{out.stem}_{name}.obj")
            require(not obj.exists(), f"Choose a new proof OBJ path: {obj}")
            report["assets"][name] = {
                "mesh": verify_mesh(mesh, data, obj, max_triangles=triangle_limit),
                "atlas": verify_texture(atlas, data, settings),
            }
            require(len(mesh.get_editor_property("static_materials")) == 1 and mesh.get_material(0) == material,
                    f"{name} must use one draw section with the instance palette material")
            if target == "tank_paint":
                swatches = verify_render_colors(mesh, mesh_paths[name])
                require(swatches >= 6, f"{name} must render the distinct armor paint tones")
                report["assets"][name]["mesh"]["paintSwatches"] = swatches
                report["assets"][name]["atlas"]["sourceSha256"] = data["atlasSha256"]
            loaded.extend((mesh, atlas))
        report["material"] = material.get_path_name()
        if not verify_only:
            for asset in loaded:
                require(unreal.EditorAssetLibrary.save_loaded_asset(asset, only_if_is_dirty=False),
                        f"Could not save {asset.get_path_name()}")
        require(legacy == {path: digest(PROJECT / path) for path in protected}, "A protected asset changed")
        report["result"] = "PASS"
    except Exception as error:
        report["error"] = str(error)
        unreal.log_error(f"WS2_INFANTRY_ASSETS_FAILED {error}")
        raise
    finally:
        out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"WS2_INFANTRY_ASSETS_OK mode={report['mode']} report={out}")


if __name__ == "__main__":
    main()
