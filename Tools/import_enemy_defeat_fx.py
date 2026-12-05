"""Import or verify the defeat flipbook and the solid fragment assets."""

from pathlib import Path
import os
import sys

import unreal


PROJECT = Path(unreal.Paths.project_dir()).resolve()
sys.path.insert(0, str(PROJECT / "Tools"))
from import_armored_tank import digest, import_target, require, verify_texture
from ue_import import fbx_options


FOLDER = "/Game/Art/FX"
TEXTURE_NAME = "T_WS2EnemyDefeatAtlas"
MATERIAL_NAME = "M_WS2EnemyDefeat"
SOURCE = PROJECT / "Art" / "Textures" / "FX" / f"{TEXTURE_NAME}.png"
FRAGMENT_MATERIAL = "M_WS2EnemyDefeatFragment"
FRAGMENT_SIZES_CM = {
    "SM_WS2Defeat_AlloyPlate": ((85, 120), (55, 90), (10, 32)),
    "SM_WS2Defeat_Shard": ((48, 85), (35, 67), (80, 120)),
}


def texture_settings():
    return {
        "srgb": False,
        "compression_settings": unreal.TextureCompressionSettings.TC_MASKS,
        "filter": unreal.TextureFilter.TF_BILINEAR,
        "mip_gen_settings": unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,
        "address_x": unreal.TextureAddress.TA_CLAMP,
        "address_y": unreal.TextureAddress.TA_CLAMP,
    }


def make_material(texture):
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    library = unreal.MaterialEditingLibrary
    material = tools.create_asset(MATERIAL_NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    require(isinstance(material, unreal.Material), "Could not create enemy defeat material")
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    def create(kind, x, y):
        return library.create_material_expression(material, kind, x, y)

    def connect(source, pin, target, slot=""):
        require(library.connect_material_expressions(source, pin, target, slot),
                f"Enemy defeat material: {target.get_name()} connection failed")

    uv = create(unreal.MaterialExpressionTextureCoordinate, -900, -310)
    interpolated = []
    for index in range(3):
        data = create(unreal.MaterialExpressionPerInstanceCustomData, -900, -120 + 130 * index)
        data.set_editor_property("data_index", index)
        interp = create(unreal.MaterialExpressionVertexInterpolator, -680, -120 + 130 * index)
        connect(data, "", interp, "VS")
        interpolated.append(interp)

    cell = create(unreal.MaterialExpressionCustom, -400, -150)
    cell.set_editor_property("description", "Enemy defeat flipbook cell")
    cell.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    inputs = []
    for name in ("UV", "Row", "Frame"):
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    cell.set_editor_property("inputs", inputs)
    cell.set_editor_property("code",
        "float2 XY = clamp(floor(float2(Frame, Row) + 0.5), 0.0, 3.0);\n"
        "return (XY * 128.0 + 0.5 + saturate(UV) * 127.0) / 512.0;")
    connect(uv, "", cell, "UV")
    connect(interpolated[0], "", cell, "Row")
    connect(interpolated[1], "", cell, "Frame")
    mask = create(unreal.MaterialExpressionTextureSample, -130, -120)
    mask.set_editor_property("texture", texture)
    mask.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    connect(cell, "", mask, "UVs")
    opacity = create(unreal.MaterialExpressionMultiply, 170, -120)
    connect(mask, "R", opacity, "A")
    connect(interpolated[2], "", opacity, "B")
    tint = create(unreal.MaterialExpressionVectorParameter, 170, -310)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    require(library.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY),
            "Could not connect defeat opacity")
    require(library.connect_material_property(tint, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
            "Could not connect defeat tint")
    library.recompile_material(material)
    return material


def make_fragment_material():
    library = unreal.MaterialEditingLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset(FRAGMENT_MATERIAL, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    require(isinstance(material, unreal.Material), "Could not create defeat fragment material")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("used_with_instanced_static_meshes", True)
    tint = library.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -520, -150)
    tint.set_editor_property("parameter_name", "Color")
    tint.set_editor_property("default_value", unreal.LinearColor(0.27, 0.30, 0.33, 1.0))
    ambient = library.create_material_expression(material, unreal.MaterialExpressionMultiply, -280, 0)
    ambient.set_editor_property("const_b", 0.08)
    require(library.connect_material_expressions(tint, "", ambient, "A"), "Could not set fragment ambient tint")
    inputs = {
        unreal.MaterialProperty.MP_BASE_COLOR: tint,
        unreal.MaterialProperty.MP_EMISSIVE_COLOR: ambient,
    }
    for prop, value in ((unreal.MaterialProperty.MP_ROUGHNESS, 0.48), (unreal.MaterialProperty.MP_METALLIC, 0.26)):
        node = library.create_material_expression(material, unreal.MaterialExpressionConstant, -280, len(inputs) * 90)
        node.set_editor_property("r", value)
        inputs[prop] = node
    for prop, node in inputs.items():
        require(library.connect_material_property(node, "", prop), f"Could not wire fragment {prop}")
    library.recompile_material(material)
    return material


def import_fragments(verify_only):
    assets = unreal.EditorAssetLibrary
    sources = {name: PROJECT / "Art" / "Export" / "FX" / f"{name}.fbx" for name in FRAGMENT_SIZES_CM}
    for source in sources.values():
        require(source.is_file(), f"Missing authored defeat mesh {source}")
    material_path = f"{FOLDER}/{FRAGMENT_MATERIAL}"
    material = assets.load_asset(material_path) if assets.does_asset_exist(material_path) else None
    pending = []
    if material is None and not verify_only:
        material = make_fragment_material()
        pending.append(material)
    require(isinstance(material, unreal.Material)
            and material.get_editor_property("shading_model") == unreal.MaterialShadingModel.MSM_DEFAULT_LIT
            and material.get_editor_property("used_with_instanced_static_meshes"), "Invalid fragment material")
    tint = unreal.MaterialEditingLibrary.get_material_property_input_node(material, unreal.MaterialProperty.MP_BASE_COLOR)
    require(isinstance(tint, unreal.MaterialExpressionVectorParameter)
            and str(tint.get_editor_property("parameter_name")) == "Color", "Fragment material is missing the runtime tint")
    summaries = []
    for name, source in sources.items():
        package = f"{FOLDER}/{name}"
        mesh = assets.load_asset(package) if assets.does_asset_exist(package) else None
        if mesh is None and not verify_only:
            options = fbx_options(chained_lods=False)
            options.lod_number = 1
            settings = options.static_mesh_import_data
            settings.auto_generate_collision = False
            settings.build_nanite = False
            settings.generate_lightmap_u_vs = False
            settings.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
            mesh = import_target(source, package, options)
            require(isinstance(mesh, unreal.StaticMesh), f"Missing fragment {package}")
            mesh.set_material(0, material)
            pending.append(mesh)
        require(isinstance(mesh, unreal.StaticMesh) and mesh.get_num_lods() == 1, f"Invalid LODs in {package}")
        triangles = mesh.get_num_triangles(0)
        require(0 < triangles <= 64 and mesh.get_num_sections(0) == 1
                and len(mesh.get_editor_property("static_materials")) == 1, f"Excess geometry in {package}")
        require(mesh.get_material(0) == material, f"Unexpected material in {package}")
        bounds = mesh.get_bounding_box()
        dimensions = tuple(float(getattr(bounds.max, axis) - getattr(bounds.min, axis)) for axis in "xyz")
        require(all(low <= size <= high for size, (low, high) in zip(dimensions, FRAGMENT_SIZES_CM[name])),
                f"Wrong Unreal scale for {package}: {dimensions}")
        require(all(abs(getattr(bounds.min, axis) + getattr(bounds.max, axis)) < 14 for axis in "xyz"),
                f"Unexpected pivot in {package}")
        summaries.append(f"{name} tris={triangles} size_cm={dimensions} sha256={digest(source)}")
    for asset in pending:
        require(assets.save_loaded_asset(asset), f"Could not save {asset.get_name()}")
    for summary in summaries:
        unreal.log(f"WS2_ENEMY_DEFEAT_FRAGMENT_OK {summary}")


def main():
    verify_only = os.environ.get("WS2_ENEMY_DEFEAT_VERIFY") == "1"
    if os.environ.get("WS2_ENEMY_DEFEAT_FRAGMENTS") == "1":
        import_fragments(verify_only)
        return
    assets = unreal.EditorAssetLibrary
    texture_path = f"{FOLDER}/{TEXTURE_NAME}"
    material_path = f"{FOLDER}/{MATERIAL_NAME}"
    require(SOURCE.is_file(), f"Missing generated defeat atlas {SOURCE}")
    settings = texture_settings()
    if verify_only:
        texture = assets.load_asset(texture_path)
        material = assets.load_asset(material_path)
    else:
        require(not assets.does_asset_exist(texture_path) and not assets.does_asset_exist(material_path),
                "Defeat assets already exist. Use WS2_ENEMY_DEFEAT_VERIFY=1 to inspect them.")
        texture = import_target(SOURCE, texture_path)
        for name, value in settings.items():
            texture.set_editor_property(name, value)
        material = make_material(texture)
        for asset in (texture, material):
            require(assets.save_loaded_asset(asset), f"Could not save {asset.get_name()}")
    verify_texture(texture, {"atlasWidth": 512, "frames": 512}, settings)
    require(isinstance(material, unreal.Material)
            and material.get_editor_property("used_with_instanced_static_meshes")
            and material.get_editor_property("blend_mode") == unreal.BlendMode.BLEND_TRANSLUCENT,
            "Enemy defeat material verification failed")
    unreal.log(f"WS2_ENEMY_DEFEAT_ASSETS_OK sha256={digest(SOURCE)} cells=16")


if __name__ == "__main__":
    main()
