"""Author, export, and check two centered original WS2 defeat fragments in Blender."""

import argparse
from collections import Counter
import hashlib
import json
from math import radians
from pathlib import Path
import sys

import bpy
from io_scene_fbx import parse_fbx
from mathutils import Vector


PLATE = "SM_WS2Defeat_AlloyPlate"
SHARD = "SM_WS2Defeat_Shard"
MAX_TRIANGLES = 64


def stitch_rings(faces, lower, upper):
    for index, (bottom, top) in enumerate(zip(lower, upper, strict=True)):
        after = (index + 1) % len(lower)
        faces.extend(((bottom, lower[after], upper[after]), (bottom, upper[after], top)))


def plate_geometry():
    # Counterclockwise outline, with the torn edge on the positive X side.
    rim = [(-0.53, -0.15), (-0.34, -0.38), (0.18, -0.36), (0.52, -0.19),
           (0.41, -0.03), (0.53, 0.12), (0.20, 0.37), (-0.16, 0.34), (-0.48, 0.19)]
    lower_z = [-0.075, -0.090, -0.061, -0.043, -0.092, -0.045, -0.053, -0.085, -0.052]
    rim_z = [-0.015, -0.018, 0.006, 0.054, -0.027, 0.058, 0.043, 0.003, 0.021]
    crown_z = [0.028, 0.010, 0.058, 0.103, 0.024, 0.120, 0.099, 0.049, 0.071]
    vertices = [(x * 0.96, y * 0.96, z) for (x, y), z in zip(rim, lower_z, strict=True)]
    vertices += [(x, y, z) for (x, y), z in zip(rim, rim_z, strict=True)]
    vertices += [(x * 0.81 - 0.008, y * 0.79, z) for (x, y), z in zip(rim, crown_z, strict=True)]
    vertices += [(0.01, -0.01, -0.072), (-0.035, 0.035, 0.144)]
    count = len(rim)
    faces = []
    stitch_rings(faces, range(count), range(count, count * 2))
    stitch_rings(faces, range(count, count * 2), range(count * 2, count * 3))
    for index in range(count):
        after = (index + 1) % count
        faces.append((count * 3, after, index))
        faces.append((count * 3 + 1, count * 2 + index, count * 2 + after))
    return vertices, faces


def shard_geometry():
    # The low profile is broad and torn; a displaced tip defines the taper.
    lower = [(-0.32, -0.05, -0.30), (-0.10, -0.22, -0.36), (0.21, -0.10, -0.39),
             (0.16, 0.16, -0.33), (-0.14, 0.23, -0.31)]
    middle = [(-0.37, -0.06, -0.06), (-0.12, -0.26, 0.00), (0.21, -0.16, 0.09),
              (0.26, 0.11, 0.04), (-0.07, 0.26, -0.01)]
    upper = [(-0.07, -0.13, 0.27), (0.12, -0.12, 0.23), (0.28, 0.01, 0.30),
             (0.18, 0.17, 0.31), (0.00, 0.12, 0.23)]
    vertices = lower + middle + upper + [(-0.23, 0.02, -0.51), (0.32, 0.15, 0.50)]
    count = len(lower)
    faces = []
    stitch_rings(faces, range(count), range(count, count * 2))
    stitch_rings(faces, range(count, count * 2), range(count * 2, count * 3))
    for index in range(count):
        after = (index + 1) % count
        faces.append((count * 3, after, index))
        faces.append((count * 3 + 1, count * 2 + index, count * 2 + after))
    return vertices, faces


def centered(vertices):
    centers = [(min(axis) + max(axis)) * 0.5 for axis in zip(*vertices, strict=True)]
    return [tuple(value - center for value, center in zip(point, centers, strict=True)) for point in vertices]


def plain_material(name, color, metallic, roughness):
    material = bpy.data.materials.new(name)
    material.diffuse_color = (*color, 1.0)
    material.use_nodes = True
    shader = material.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1.0)
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    return material


def mesh_object(name, vertices, faces, material):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    if mesh.validate(verbose=True, clean_customdata=False):
        raise ValueError(f"{name} required geometry repair")
    uv = mesh.uv_layers.new(name="UV0")
    for face in mesh.polygons:
        normal_axis = max(range(3), key=lambda axis: abs(face.normal[axis]))
        u_axis, v_axis = [axis for axis in range(3) if axis != normal_axis]
        for loop_index in face.loop_indices:
            vertex = mesh.vertices[mesh.loops[loop_index].vertex_index].co
            uv.uv[loop_index].vector = (0.5 + vertex[u_axis] * 0.8, 0.5 + vertex[v_axis] * 0.8)
    mesh.materials.append(material)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return obj


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha256(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def child(parent, node_id):
    return next(node for node in parent.elems if node.id == node_id)


def export_fbx(obj, path):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    settings = dict(use_selection=True, object_types={"MESH"}, axis_forward="Y", axis_up="Z",
                    global_scale=1.0, apply_unit_scale=False, apply_scale_options="FBX_SCALE_NONE",
                    bake_space_transform=True, bake_anim=False, use_mesh_modifiers=False,
                    use_triangles=False, mesh_smooth_type="OFF", use_tspace=False)
    require(bpy.ops.export_scene.fbx(filepath=str(path), **settings) == {"FINISHED"}, f"FBX export failed: {path}")


def validate_fbx(obj, path):
    root, version = parse_fbx.parse(str(path))
    nodes = child(root, b"Objects").elems
    types = Counter(node.id for node in nodes)
    require(types[b"Geometry"] == types[b"Model"] == types[b"Material"] == 1,
            f"{path.name} must contain one model, mesh, and material")
    properties = child(child(root, b"GlobalSettings"), b"Properties70").elems
    flags = {prop.props[0]: prop.props[-1] for prop in properties}
    expected = {b"UpAxis": 2, b"UpAxisSign": 1, b"FrontAxis": 1, b"FrontAxisSign": -1,
                b"CoordAxis": 0, b"CoordAxisSign": 1, b"UnitScaleFactor": 1.0}
    require(all(flags.get(k) == v for k, v in expected.items()), f"{path.name} has unexpected units or axes")
    model = next(node for node in nodes if node.id == b"Model")
    transforms = {prop.props[0]: list(prop.props[4:]) for prop in child(model, b"Properties70").elems}
    for name, value in ((b"Lcl Translation", [0, 0, 0]), (b"Lcl Rotation", [0, 0, 0]),
                        (b"Lcl Scaling", [1, 1, 1])):
        require(transforms.get(name, value) == value, f"{path.name} has a nonidentity transform on {name!r}")

    geometry = next(node for node in nodes if node.id == b"Geometry")
    coordinates = child(geometry, b"Vertices").props[0]
    points = list(zip(coordinates[::3], coordinates[1::3], coordinates[2::3], strict=True))
    require(len(points) == len(obj.data.vertices), f"{path.name} lost vertices")
    require(all(abs(a - b * 100.0) < 0.001
                for exported, vertex in zip(points, obj.data.vertices, strict=True)
                for a, b in zip(exported, vertex.co, strict=True)), f"{path.name} centimeters differ from the source")
    corners = child(geometry, b"PolygonVertexIndex").props[0]
    require(len(corners) % 3 == 0 and all((corner < 0) == (index % 3 == 2)
                                       for index, corner in enumerate(corners)), f"{path.name} contains n-gons")
    faces = list(zip(corners[::3], corners[1::3], (-x - 1 for x in corners[2::3]), strict=True))
    require(faces == [tuple(poly.vertices) for poly in obj.data.polygons], f"{path.name} altered face winding")
    count = len(faces)
    require(0 < count <= MAX_TRIANGLES, f"{path.name} exceeds {MAX_TRIANGLES} triangles")
    edges = Counter((start, stop) for a, b, c in faces for start, stop in ((a, b), (b, c), (c, a)))
    require(all(count == 1 and edges[(stop, start)] == 1 for (start, stop), count in edges.items()),
            f"{path.name} is not a closed consistently wound surface")

    vectors = [Vector(point) for point in points]
    minimum_area = min((vectors[b] - vectors[a]).cross(vectors[c] - vectors[a]).length * 0.5 for a, b, c in faces)
    volume = sum(vectors[a].dot(vectors[b].cross(vectors[c])) for a, b, c in faces) / 6.0
    require(minimum_area > 1.0 and volume > 0.0, f"{path.name} contains a degenerate or inward face set")
    layer = child(geometry, b"LayerElementNormal")
    normals = child(layer, b"Normals").props[0]
    reference = child(layer, b"ReferenceInformationType").props[0]
    require(child(layer, b"MappingInformationType").props[0] == b"ByPolygonVertex"
            and reference in (b"Direct", b"IndexToDirect"), f"{path.name} lost per-corner normals")
    indices = child(layer, b"NormalsIndex").props[0] if reference == b"IndexToDirect" else range(len(normals) // 3)
    require(len(indices) == count * 3 and all(0 <= i < len(normals) // 3 for i in indices),
            f"{path.name} normals do not cover every triangle corner")
    for index, (a, b, c) in enumerate(faces):
        geometric = (vectors[b] - vectors[a]).cross(vectors[c] - vectors[a]).normalized()
        for normal_index in indices[index * 3:index * 3 + 3]:
            start = normal_index * 3
            require(geometric.dot(Vector(normals[start:start + 3])) > 0.9999,
                    f"{path.name} altered flat outward normals")
    require(child(child(geometry, b"LayerElementUV"), b"Name").props[0] == b"UV0", f"{path.name} lost UV0")
    bounds = [(min(axis), max(axis)) for axis in zip(*points, strict=True)]
    require(all(abs(lo + hi) < 0.001 for lo, hi in bounds), f"{path.name} pivot is not centered")
    rounded = [[round(n, 5) for n in point] for point in points]
    canonical = json.dumps({"pointsCm": rounded, "faces": faces}, separators=(",", ":")).encode()
    return {"file": path.name, "bytes": path.stat().st_size, "sha256": sha256(path), "fbxVersion": version,
            "geometrySha256": hashlib.sha256(canonical).hexdigest(), "vertices": len(points),
            "triangles": count, "materialSlots": 1, "flatNormals": True, "watertight": True,
            "dimensionsCm": [round(hi - lo, 4) for lo, hi in bounds], "pivotCm": [0, 0, 0],
            "smallestTriangleAreaCm2": round(minimum_area, 4), "signedVolumeCm3": round(volume, 4)}


def light(name, location, energy, color, size):
    data = bpy.data.lights.new(name, "AREA")
    data.energy, data.color, data.shape, data.size = energy, color, "DISK", size
    light_object = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(light_object)
    light_object.location = location
    light_object.rotation_euler = (-light_object.location).to_track_quat("-Z", "Y").to_euler()


def preview_scene(scene, assets, preview_path):
    source = bpy.data.collections.new("Export meshes at origin")
    scene.collection.children.link(source)
    for obj in assets:
        for collection in tuple(obj.users_collection):
            collection.objects.unlink(obj)
        source.objects.link(obj)
    source.hide_render = True
    source.hide_viewport = True

    turntable = bpy.data.collections.new("Overhead silhouette study")
    scene.collection.children.link(turntable)
    fragments = (
        (0, (-1.10, 0.42), 1.14, (-6, 9, -17)), (1, (1.04, 0.42), 1.12, (63, -32, 26)),
        (0, (-1.63, -0.72), 0.57, (26, -18, 24)), (0, (-0.64, -0.92), 0.54, (-18, 37, 136)),
        (1, (0.58, -0.94), 0.57, (76, 25, -19)), (1, (1.62, -0.70), 0.54, (40, -59, -82)),
    )
    for source_index, (x, y), scale, degrees in fragments:
        obj = bpy.data.objects.new(f"Pose {len(turntable.objects) + 1}", assets[source_index].data)
        turntable.objects.link(obj)
        obj.rotation_euler = tuple(map(radians, degrees))
        obj.scale = (scale, scale, scale)
        low = min((obj.rotation_euler.to_matrix() @ vertex.co).z for vertex in obj.data.vertices)
        obj.location = (x, y, -low * scale + 0.012)

    bpy.ops.mesh.primitive_plane_add(size=200.0)
    bpy.context.object.name = "Neutral charcoal ground"
    bpy.context.object.data.materials.append(plain_material("Charcoal", (0.021, 0.025, 0.031), 0.0, 0.83))
    camera_data = bpy.data.cameras.new("Tilted overhead")
    camera = bpy.data.objects.new(camera_data.name, camera_data)
    bpy.context.collection.objects.link(camera)
    camera.location = (0.38, -3.72, 10.1)
    target = Vector((0.0, -0.13, 0.04))
    camera.rotation_euler = (target - camera.location).to_track_quat("-Z", "Y").to_euler()
    camera_data.type = "ORTHO"
    camera_data.ortho_scale = 4.5
    scene.camera = camera
    light("Soft neutral key", (-3.0, -2.0, 5.7), 760, (0.77, 0.87, 1.0), 3.2)
    light("Petrol edge light", (1.7, 4.1, 3.4), 660, (0.34, 0.81, 0.88), 2.8)
    light("Warm low fill", (4.4, -0.7, 2.1), 335, (1.0, 0.72, 0.48), 2.3)
    scene.world = bpy.data.worlds.new("Neutral studio fill")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes.get("Background").inputs["Strength"].default_value = 0.28
    scene.view_settings.view_transform = "AgX"
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 20
    scene.cycles.use_denoising = True
    scene.cycles.seed = 13
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 4
    scene.render.resolution_x = 1440
    scene.render.resolution_y = 900
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.filepath = str(preview_path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--no-preview", action="store_true", help="export and validate without rendering the PNG")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    output = args.output_dir.resolve()
    filenames = [f"{PLATE}.fbx", f"{SHARD}.fbx", "Gegnerbruch.blend", "Draufsicht.png", "verification.json"]
    require(not any((output / name).exists() for name in filenames), "Choose an output directory without previous outputs")
    output.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    finish = plain_material("M_WS2Defeat_FragmentSlot", (0.23, 0.32, 0.34), 0.58, 0.39)
    assets = []
    results = []
    for name, geometry in ((PLATE, plate_geometry), (SHARD, shard_geometry)):
        vertices, faces = geometry()
        obj = mesh_object(name, centered(vertices), faces, finish)
        fbx = output / f"{name}.fbx"
        export_fbx(obj, fbx)
        results.append(validate_fbx(obj, fbx))
        assets.append(obj)

    preview = output / "Draufsicht.png"
    preview_scene(scene, assets, preview)
    blend = output / "Gegnerbruch.blend"
    bpy.ops.wm.save_as_mainfile(filepath=str(blend), compress=True)
    if not args.no_preview:
        bpy.ops.render.render(write_still=True)
        require(preview.stat().st_size > 10000, "Preview PNG was empty")
    receipt = {"generator": Path(__file__).name, "generatorSha256": sha256(Path(__file__)),
               "blenderVersion": bpy.app.version_string, "authorship": "Original procedural geometry in this generator",
               "axes": "Blender metric Z-up. FBX Y-forward Z-up, vertex coordinates in centimeters.",
               "assets": results, "sourceBlend": {"file": blend.name, "sha256": sha256(blend)},
               "preview": {"file": preview.name, "sha256": sha256(preview), "camera": "tilted overhead"}
               if preview.is_file() else None}
    (output / "verification.json").write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    print("ENEMY_DEFEAT_FRAGMENTS_OK " + str(output), flush=True)


if __name__ == "__main__":
    main()
