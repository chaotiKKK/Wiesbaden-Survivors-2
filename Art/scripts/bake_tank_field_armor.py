"""Paint the editable Panzer plates and export their topology-compatible VAT mesh.

blender --background --python Art/scripts/bake_tank_field_armor.py -- \
    --source Art/Source/enemy_tank_armored.blend --output-dir <new-directory> \
    --painted-source <editable-output.blend> --previews

Use the painted blend as --source to rebake edited corner colors. The legacy
FBX and atlas are read as controls and are never regenerated in place.
"""

import argparse
import hashlib
import json
from pathlib import Path
import sys

import bpy
from io_scene_fbx import parse_fbx

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import bake_tank_armored as vat
from bake_runner_feral import make_camera


ASSET = "SM_TankFieldArmor"
COLOR_ATTRIBUTE = "WS2Color"
PALETTE = {
    "plate_top": "7D8688",
    "plate_bevel": "626E74",
    "plate_edge": "49555A",
    "plate_lower": "394247",
    "ridge_top": "6C787E",
    "ridge_edge": "505E63",
    "ridge_brushed": "818789",
    "copper_insert": "A17D61",
    "copper_edge": "685646",
    "keel_top": "566267",
    "keel_edge": "465257",
    "front_grille": "6C8C8B",
    "frame_cap": "5E6A70",
    "frame_side": "434C50",
    "tread": "30393D",
    "tread_edge": "3D484A",
}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def rgb_srgb(swatch):
    code = PALETTE[swatch]
    return (*tuple(int(code[index:index + 2], 16) / 255.0 for index in (0, 2, 4)), 1.0)


def plate_swatch(part, polygon):
    upwards = polygon.normal.z
    if "shoulder armor" in part:
        if upwards >= 0.88:
            return "plate_top"
        if upwards >= 0.38:
            return "plate_bevel"
        return "plate_edge" if polygon.center.z >= 0.055 else "plate_lower"
    if "pressure ridge" in part:
        if "." not in part:
            return "copper_insert" if upwards >= 0.77 else "copper_edge"
        if upwards >= 0.77:
            return "ridge_brushed" if part.endswith(".002") else "ridge_top"
        return "ridge_edge"
    if "ground skid" in part:
        return "tread_edge" if upwards >= 0.8 else "tread"
    if part == "central keel":
        return "keel_top" if upwards >= 0.59 else "keel_edge"
    if part.endswith("crossbeam"):
        if upwards >= 0.98 and part.startswith("forward"):
            return "front_grille"
        return "frame_cap" if upwards >= 0.5 else "frame_side"
    raise ValueError(f"No paint plan for original armor part {part}")


def paint_material():
    material = bpy.data.materials.new("Field armor painted slate")
    material.use_nodes = True
    node = material.node_tree.nodes.new("ShaderNodeVertexColor")
    node.layer_name = COLOR_ATTRIBUTE
    surface = material.node_tree.nodes.get("Principled BSDF")
    material.node_tree.links.new(node.outputs["Color"], surface.inputs["Base Color"])
    surface.inputs["Roughness"].default_value = 0.69
    surface.inputs["Metallic"].default_value = 0.12
    return material


def source_paint(parts):
    existing = [part.data.color_attributes.get(COLOR_ATTRIBUTE) for part in parts]
    if all(existing):
        return
    if any(existing):
        raise ValueError("Editable source has missing paint on some parts")
    material = paint_material()
    for part in parts:
        mesh = part.data
        paint = mesh.color_attributes.new(name=COLOR_ATTRIBUTE, type="BYTE_COLOR", domain="CORNER")
        mesh.color_attributes.active_color = paint
        mesh.materials.clear()
        mesh.materials.append(material)
        for polygon in mesh.polygons:
            swatch = plate_swatch(part.name.casefold(), polygon)
            for loop_index in polygon.loop_indices:
                paint.data[loop_index].color_srgb = rgb_srgb(swatch)


def apply_source_paint(actor, parts):
    expected = []
    for part in parts:
        mesh = part.data
        mesh.calc_loop_triangles()
        paint = mesh.color_attributes[COLOR_ATTRIBUTE]
        if paint.domain != "CORNER" or paint.data_type != "BYTE_COLOR":
            raise ValueError(f"{part.name}: expected byte paint per mesh corner")
        expected.extend(tuple(paint.data[corner].color_srgb)
                        for triangle in mesh.loop_triangles for corner in triangle.loops)
    layer = actor.data.color_attributes.new(name=COLOR_ATTRIBUTE, type="BYTE_COLOR", domain="CORNER")
    actor.data.color_attributes.active_color = layer
    for target, swatch in zip(layer.data, expected, strict=True):
        target.color_srgb = swatch
    actor.data.materials.append(paint_material())
    return [tuple(value.color) for value in layer.data]


def parsed_geometry(path):
    root, _ = parse_fbx.parse(str(path))
    return vat.child(vat.child(root, b"Objects"), b"Geometry")


def verify_legacy_geometry(path, original):
    new, old = parsed_geometry(path), parsed_geometry(original)
    coords, originals = [vat.child(geom, b"Vertices").props[0] for geom in (new, old)]
    max_delta = max(abs(a - b) for a, b in zip(coords, originals, strict=True))
    if max_delta > 0.00001:
        raise ValueError(f"FBX controls drifted by {max_delta:.9f} cm")
    if vat.child(new, b"PolygonVertexIndex").props != vat.child(old, b"PolygonVertexIndex").props:
        raise ValueError("Paint bake changed face-corner topology")
    layers = [vat.child(geom, b"LayerElementUV") for geom in (new, old)]
    for name in (b"Name", b"MappingInformationType", b"ReferenceInformationType", b"UV", b"UVIndex"):
        if vat.child(layers[0], name).props != vat.child(layers[1], name).props:
            raise ValueError(f"Paint bake changed atlas UV0 {name!r}")
    return max_delta


def verify_fbx_paint(path, expected):
    layer = vat.child(parsed_geometry(path), b"LayerElementColor")
    if vat.child(layer, b"MappingInformationType").props[0] != b"ByPolygonVertex":
        raise ValueError("Expected FBX vertex paint per polygon corner")
    colors = vat.child(layer, b"Colors").props[0]
    reference = vat.child(layer, b"ReferenceInformationType").props[0]
    if reference == b"IndexToDirect":
        indices = vat.child(layer, b"ColorIndex").props[0]
    elif reference == b"Direct":
        indices = range(len(colors) // 4)
    else:
        raise ValueError(f"Unexpected FBX color indexing {reference!r}")
    mapped = [tuple(colors[4 * index:4 * index + 4]) for index in indices]
    max_error = max(abs(a - b) for color, target in zip(mapped, expected, strict=True)
                    for a, b in zip(color, target, strict=True))
    if max_error > 0.001 or len(set(mapped)) != len(set(expected)) or len(set(mapped)) < 6:
        raise ValueError(f"FBX paint is incomplete or modified: {max_error:.6f}")
    return len(set(mapped)), max_error


def render_previews(destination, actor, parts):
    for part in parts:
        part.hide_render = True
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.resolution_x = 600
    scene.render.resolution_y = 600
    scene.view_settings.view_transform = "Standard"
    shading = scene.display.shading
    shading.light = "STUDIO"
    shading.color_type = "VERTEX"
    shading.show_cavity = True
    shading.cavity_type = "BOTH"
    shading.background_type = "WORLD"
    scene.world = bpy.data.worlds.new("Dusk park preview")
    scene.world.color = (0.038, 0.051, 0.039)
    scene.display.shading.show_shadows = False
    actor.hide_render = False
    cameras = (
        ("field-armor-tactical", (0.011, 0.008, 1.26), (0.0, 0.0, 0.08)),
        ("field-armor-detail", (0.78, -0.83, 0.61), (0.0, 0.0, 0.09)),
    )
    for name, position, target in cameras:
        scene.camera = make_camera(name, position, target, 0.73)
        scene.render.filepath = str(destination / f"{name}.png")
        bpy.ops.render.render(write_still=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=Path)
    parser.add_argument("--output-dir", required=True, type=Path)
    parser.add_argument("--painted-source", type=Path)
    parser.add_argument("--previews", action="store_true")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    source = args.source.resolve(strict=True)
    destination = args.output_dir.resolve()
    painted = args.painted_source.resolve() if args.painted_source else None
    if painted and (painted.exists() or painted.suffix.casefold() != ".blend"):
        raise ValueError("Choose a fresh .blend path for the painted source")
    destination.mkdir(parents=True, exist_ok=False)

    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False, use_scripts=False)
    parts = sorted((obj for obj in bpy.context.scene.objects if obj.type == "MESH"), key=lambda obj: obj.name)
    source_paint(parts)
    if painted:
        painted.parent.mkdir(parents=True, exist_ok=True)
        bpy.context.preferences.filepaths.save_version = 0
        bpy.ops.wm.save_as_mainfile(filepath=str(painted), compress=True)

    actor, points, part_names, triangles = vat.make_base_mesh()
    actor.name = actor.data.name = ASSET
    if (len(points), len(triangles), vat.FRAMES) != (204, 356, 24):
        raise ValueError("Paint bake changed the prior Panzer geometry or frame budget")
    expected = apply_source_paint(actor, parts)
    bpy.ops.object.select_all(action="DESELECT")
    actor.select_set(True)
    bpy.context.view_layer.objects.active = actor
    fbx, atlas = destination / f"{ASSET}.fbx", destination / f"{ASSET}_VAT.png"
    bpy.ops.export_scene.fbx(
        filepath=str(fbx), use_selection=True, object_types={"MESH"},
        axis_forward="Y", axis_up="Z", global_scale=1.0, apply_unit_scale=False,
        apply_scale_options="FBX_SCALE_NONE", bake_space_transform=True,
        bake_anim=False, use_mesh_modifiers=False, use_triangles=False,
        colors_type="LINEAR", prioritize_active_color=True,
    )
    art = Path(__file__).resolve().parents[1]
    old_stem = vat.ASSET
    vat.verify_fbx(fbx, points, triangles)
    geometry_delta = verify_legacy_geometry(fbx, art / "Export/Enemies/Slice" / f"{old_stem}.fbx")
    color_count, color_error = verify_fbx_paint(fbx, expected)
    extent, low, high, max_error = vat.write_atlas(atlas, points, part_names)
    atlas_hash = digest(atlas)
    if atlas_hash != digest(art / "Textures/VAT" / f"{old_stem}_VAT.png"):
        raise ValueError("Paint bake changed the pixels of the existing movement atlas")

    metadata = {
        "asset": ASSET, "frames": vat.FRAMES, "fps": vat.FPS, "atlasWidth": len(points),
        "vertexCounts": [len(points)], "triangles": len(triangles), "materialSlots": 1,
        "extent": extent, "extentUnits": [value * 100 for value in extent],
        "boundsMin": low, "boundsMax": high,
        "rowOrder": "top-down (frame 0 is the first PNG scanline)",
        "offsetAxes": "Unreal X,Y,Z from Blender X,-Y,Z; extent in m and extentUnits in cm",
        "baseVertices": points,
        "unrealBaseVerticesCm": [[x * 100, -y * 100, z * 100] for x, y, z in points],
        "maxAtlasDecodeErrorMeters": max_error,
        "cornerColorAttribute": COLOR_ATTRIBUTE, "cornerColors": color_count,
        "maxLinearColorQuantizationError": color_error,
        "maxControlPointDeltaCm": geometry_delta, "sameLegacyAtlas": True,
        "sourceSha256": digest(painted or source), "fbxSha256": digest(fbx), "atlasSha256": atlas_hash,
    }
    (destination / f"{ASSET}_VAT.json").write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    print(f"WS2_FIELD_ARMOR_OK triangles={len(triangles)} atlas={len(points)}x{vat.FRAMES} colors={color_count}",
          flush=True)
    if args.previews:
        render_previews(destination, actor, parts)


if __name__ == "__main__":
    main()
