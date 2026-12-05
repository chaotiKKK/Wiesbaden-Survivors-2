"""Export the Panzer workshop model and its paired WS2 vertex animation atlas.

blender -b --python Art/scripts/bake_tank_armored.py -- \
    --source <editable-panzer.blend> --output-dir <scratch-directory>

The source must contain the authored shoulder, skid, keel and crossbeam
meshes. Outputs are a static FBX, a linear RGBA8 PNG and JSON, all for one LOD0.
"""
import argparse
from collections import Counter
import hashlib
import json
from math import pi, sin, tau
from pathlib import Path
import struct
import sys
import zlib

import bpy
from io_scene_fbx import parse_fbx


ASSET = "SM_TankArmored"
FRAMES = 24
FPS = 24


def make_base_mesh():
    points = []
    parts = []
    triangles = []
    sources = sorted(
        (obj for obj in bpy.context.scene.objects if obj.type == "MESH"),
        key=lambda obj: obj.name,
    )
    part_names = [obj.name.casefold() for obj in sources]
    required = ("left shoulder armor", "right shoulder armor", "central keel",
                "forward crossbeam", "rear crossbeam")
    if any(name not in part_names for name in required):
        raise ValueError("Source is missing one or more authored Panzer mesh parts")

    for source in sources:
        if source.modifiers or source.data.shape_keys is not None:
            raise ValueError(f"{source.name}: apply modifiers and shape keys before baking")
        start = len(points)
        points.extend(tuple(source.matrix_world @ vertex.co) for vertex in source.data.vertices)
        parts.extend([source.name.casefold()] * len(source.data.vertices))
        source.data.calc_loop_triangles()
        triangles.extend(tuple(start + index for index in tri.vertices)
                         for tri in source.data.loop_triangles)

    if not points or not 0 < len(triangles) <= 3000:
        raise ValueError(f"Invalid prototype topology: {len(points)} vertices, {len(triangles)} triangles")
    if abs(min(point[2] for point in points)) > 1e-6:
        raise ValueError("Source Z=0 must be the resting ground plane before baking")

    mesh = bpy.data.meshes.new(ASSET)
    mesh.from_pydata(points, [], triangles)
    mesh.update()
    obj = bpy.data.objects.new(ASSET, mesh)
    bpy.context.collection.objects.link(obj)
    uv = mesh.uv_layers.new(name="VATIndex")
    for loop in mesh.loops:
        uv.uv[loop.index].vector = ((loop.vertex_index + 0.5) / len(points), 0.5)
    return obj, points, parts, triangles


def displacement(point, part, phase):
    """Weight shifts cycle around rest. Skids remain on the ground."""
    if phase == 0.0:
        return (0.0, 0.0, 0.0)

    x, y, z = point
    stride = sin(phase)
    side = -1 if part.startswith("left ") else 1
    shoulder = "armor" in part or "ridge" in part or "skid" in part
    shoulder_lag = sin(phase + side * pi / 4) - sin(side * pi / 4)
    crown = min(1.0, z / 0.17)
    if "skid" in part:
        # Each tread is the grounded counter-motion beneath its shoulder.
        dx = 0.003 * side * shoulder_lag
        dy = 0.010 * shoulder_lag + 0.006 * stride
        dz = 0.0
    else:
        dx = -0.004 * sin(phase * 2) + (0.006 * side * shoulder_lag if shoulder else 0.0)
        dy = 0.018 * stride + (0.009 * shoulder_lag if shoulder else 0.0)
        # Chassis pitches front/rear while its heavier crown compresses on the rebound.
        dz = crown * (-y * 0.065 * stride + 0.007 * stride * stride)
        if shoulder:
            dz += crown * (0.005 * shoulder_lag + x * 0.024 * sin(phase * 2))

    # FBX uses native right-handed X/Y/Z and Unreal's FBX converter negates Y.
    return (dx, -dy, dz)


def png_chunk(tag, data):
    body = tag + data
    return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))


def write_atlas(path, points, parts):
    rows = [
        [displacement(point, part, frame * tau / FRAMES)
         for point, part in zip(points, parts, strict=True)]
        for frame in range(FRAMES)
    ]
    low = [min(offset[axis] for row in rows for offset in row) for axis in range(3)]
    high = [max(offset[axis] for row in rows for offset in row) for axis in range(3)]
    extent = [max(abs(a), abs(b), 1e-5) for a, b in zip(low, high, strict=True)]
    pixels = bytearray()
    for row in rows:
        pixels.append(0)  # PNG scanline filter NONE
        for offset in row:
            rgb = [round(255 * (0.5 + value / (2 * e)))
                   for value, e in zip(offset, extent, strict=True)]
            pixels.extend((*rgb, 255))
    data = b"\x89PNG\r\n\x1a\n"
    data += png_chunk(b"IHDR", struct.pack(">IIBBBBB", len(points), FRAMES, 8, 6, 0, 0, 0))
    data += png_chunk(b"IDAT", zlib.compress(pixels, 9))
    data += png_chunk(b"IEND", b"")
    path.write_bytes(data)

    # Decode the actual saved bytes against the shader math and source rows.
    blob = path.read_bytes()
    cursor = 8
    chunks = {}
    while cursor < len(blob):
        amount, tag = struct.unpack_from(">I4s", blob, cursor)
        payload = blob[cursor + 8:cursor + 8 + amount]
        if png_chunk(tag, payload) != blob[cursor:cursor + amount + 12]:
            raise ValueError("PNG chunk checksum differs after writing")
        chunks[tag] = payload
        cursor += amount + 12
    if set(chunks) != {b"IHDR", b"IDAT", b"IEND"}:
        raise ValueError("Linear atlas must contain only IHDR, IDAT and IEND")
    if struct.unpack(">IIBBBBB", chunks[b"IHDR"]) != (len(points), FRAMES, 8, 6, 0, 0, 0):
        raise ValueError("Expected exact width, frame count and linear RGBA8")
    decoded = zlib.decompress(chunks[b"IDAT"])
    scanline = len(points) * 4 + 1
    worst = [0.0, 0.0, 0.0]
    for frame, row in enumerate(rows):
        start = frame * scanline
        if decoded[start] != 0:
            raise ValueError("Expected raw atlas scanlines")
        for column, expected in enumerate(row):
            pixel = decoded[start + 1 + 4 * column:start + 5 + 4 * column]
            if pixel[3] != 255 or (frame == 0 and pixel[:3] != b"\x80\x80\x80"):
                raise ValueError("Unexpected alpha channel or neutral first frame")
            for axis, e in enumerate(extent):
                value = (pixel[axis] / 255.0 - 0.5) * 2 * e
                error = abs(value - expected[axis])
                if error > e / 255 + 1e-10:
                    raise ValueError("Atlas pixel does not decode to its vertex and frame")
                worst[axis] = max(worst[axis], error)
    return extent, low, high, worst


def child(element, name):
    return next(item for item in element.elems if item.id == name)


def verify_fbx(path, points, triangles):
    """Verify control points, transformed axes, UV0 and faces in the binary FBX."""
    root, _ = parse_fbx.parse(str(path))
    properties = child(child(root, b"GlobalSettings"), b"Properties70")
    values = {entry.props[0]: entry.props[-1] for entry in properties.elems}
    expected_axes = {
        b"UpAxis": 2, b"UpAxisSign": 1,
        b"FrontAxis": 1, b"FrontAxisSign": -1,
        b"CoordAxis": 0, b"CoordAxisSign": 1,
        b"UnitScaleFactor": 1.0,
    }
    if any(values.get(key) != expected for key, expected in expected_axes.items()):
        raise ValueError("FBX coordinate flags or declared centimeters changed")

    objects = child(root, b"Objects")
    geometries = [item for item in objects.elems if item.id == b"Geometry"]
    models = [item for item in objects.elems if item.id == b"Model"]
    if len(geometries) != 1 or len(models) != 1:
        raise ValueError("Expected only one FBX geometry and one model")
    model_properties = {
        item.props[0]: item.props[4:] for item in child(models[0], b"Properties70").elems
    }
    for name, identity in ((b"Lcl Translation", [0, 0, 0]),
                           (b"Lcl Rotation", [0, 0, 0]),
                           (b"Lcl Scaling", [1, 1, 1])):
        if any(abs(actual - expected) > 1e-5 for actual, expected in
               zip(model_properties.get(name, identity), identity, strict=True)):
            raise ValueError(f"FBX model transform is not baked: {name!r}")

    geometry = geometries[0]
    coordinates = child(geometry, b"Vertices").props[0]
    face_corners = child(geometry, b"PolygonVertexIndex").props[0]
    layer = child(geometry, b"LayerElementUV")
    mapping = child(layer, b"MappingInformationType").props[0]
    reference = child(layer, b"ReferenceInformationType").props[0]
    if mapping != b"ByPolygonVertex" or reference not in (b"IndexToDirect", b"Direct"):
        raise ValueError("Expected UV0 by polygon corner")
    uv_pairs = child(layer, b"UV").props[0]
    uv_indices = child(layer, b"UVIndex").props[0] if reference == b"IndexToDirect" else None
    if len(coordinates) != 3 * len(points) or len(face_corners) != 3 * len(triangles):
        raise ValueError("FBX vertex or triangle count differs from bake mesh")
    if uv_indices is not None and len(uv_indices) != len(face_corners):
        raise ValueError("FBX UV0 does not cover all face corners")
    face = []
    actual_faces = []
    columns = set()
    for corner, encoded in enumerate(face_corners):
        index = -encoded - 1 if encoded < 0 else encoded
        uv_index = uv_indices[corner] if uv_indices is not None else corner
        u, v = uv_pairs[2 * uv_index:2 * uv_index + 2]
        column = int(u * len(points))
        if (not 0 <= column < len(points) or
                abs(u - (column + 0.5) / len(points)) > 1e-6 or abs(v - 0.5) > 1e-6):
            raise ValueError(f"Corner {corner} lost its texel-centered UV0")
        expected = points[column]
        exported = coordinates[3 * index:3 * index + 3]
        if any(abs(value - source * 100.0) > 0.001 for value, source in
               zip(exported, expected, strict=True)):
            raise ValueError(f"Corner {corner}: UV addresses a different atlas vertex")
        columns.add(column)
        face.append(column)
        if encoded < 0:
            if len(face) != 3:
                raise ValueError("Non-triangular face in VAT FBX export")
            actual_faces.append(tuple(sorted(face)))
            face.clear()
    if face or len(columns) != len(points) or Counter(actual_faces) != Counter(
        tuple(sorted(triangle)) for triangle in triangles
    ):
        raise ValueError("Exported faces do not match bake geometry")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=Path)
    parser.add_argument("--output-dir", required=True, type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    source = args.source.resolve(strict=True)
    destination = args.output_dir.resolve()
    fbx = destination / f"{ASSET}.fbx"
    atlas = destination / f"{ASSET}_VAT.png"
    metadata = destination / f"{ASSET}_VAT.json"
    if not source.is_file() or source.suffix.casefold() != ".blend":
        raise ValueError("Expected editable Panzer .blend source")
    if any(path.exists() for path in (fbx, atlas, metadata)):
        raise FileExistsError("Use a fresh scratch directory for the generated FBX, PNG and JSON")
    source_sha256 = hashlib.sha256(source.read_bytes()).hexdigest()
    destination.mkdir(parents=True, exist_ok=True)

    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False, use_scripts=False)
    obj, points, parts, triangles = make_base_mesh()
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=str(fbx), use_selection=True, object_types={"MESH"},
        axis_forward="Y", axis_up="Z", global_scale=1.0, apply_unit_scale=False,
        apply_scale_options="FBX_SCALE_NONE", bake_space_transform=True,
        bake_anim=False, use_mesh_modifiers=False, use_triangles=False,
    )
    verify_fbx(fbx, points, triangles)
    extent, low, high, max_error = write_atlas(atlas, points, parts)

    unreal_base = [[point[0] * 100.0, -point[1] * 100.0, point[2] * 100.0] for point in points]
    receipt = {
        "asset": ASSET, "frames": FRAMES, "fps": FPS, "atlasWidth": len(points),
        "vertexCounts": [len(points)], "triangles": len(triangles),
        "extent": extent, "extentUnits": [e * 100 for e in extent],
        "boundsMin": low, "boundsMax": high,
        "rowOrder": "top-down (frame 0 is the first PNG scanline)",
        "offsetAxes": "Unreal X,Y,Z from Blender X,-Y,Z; extent in meters, shader extentUnits in cm",
        "baseVertices": points, "unrealBaseVerticesCm": unreal_base,
        "maxAtlasDecodeErrorMeters": max_error,
        "sourceSha256": source_sha256,
        "fbxSha256": hashlib.sha256(fbx.read_bytes()).hexdigest(),
        "atlasSha256": hashlib.sha256(atlas.read_bytes()).hexdigest(),
    }
    metadata.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    print(f"WS2_TANK_VAT_OK {len(triangles)} triangles, {len(points)}x{FRAMES} linear RGBA8; {metadata}")


if __name__ == "__main__":
    main()
