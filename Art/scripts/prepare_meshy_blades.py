"""Fit the authored knife and chainsaw to the hand origin for Unreal."""

import argparse
from pathlib import Path
import sys

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).parent))
from prepare_meshy_cast import export_pbr, triangles
import ws2_common as W

WEAPONS = {
    # Length in metres, hand position in normalized bounds, and mobile triangle budget.
    "knife": (0.28, (0.28, 0.50, 0.50), 1600),
    "kettensaege": (0.66, (0.12, 0.50, 0.66), 3800),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("weapon", choices=WEAPONS)
    parser.add_argument("mesh", type=Path)
    parser.add_argument("--front", nargs=3, type=float, required=True, help="Source direction from handle to cutting end")
    parser.add_argument("--up", nargs=3, type=float, default=(0, 0, 1))
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    length, grip_position, triangle_limit = WEAPONS[args.weapon]
    W.reset_scene()
    bpy.ops.import_scene.gltf(filepath=str(args.mesh))
    meshes = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    if len(meshes) != 1:
        raise ValueError(f"Expected a single mesh for {args.weapon}, found {len(meshes)}")
    mesh, = meshes
    front = Vector(args.front).normalized()
    left = Vector(args.up).cross(front).normalized()
    if front.length_squared < 0.99 or left.length_squared < 0.99:
        raise ValueError("Front and up directions must be nonzero and independent")
    frame = Matrix((front, left, front.cross(left)))
    oriented = [frame @ (mesh.matrix_world @ vertex.co) for vertex in mesh.data.vertices]
    minimum = Vector(tuple(min(point[i] for point in oriented) for i in range(3)))
    maximum = Vector(tuple(max(point[i] for point in oriented) for i in range(3)))
    size = maximum - minimum
    if size.x < max(size.y, size.z):
        raise ValueError(f"Front axis does not follow the long axis: {size}")
    pivot = minimum + Vector(tuple(fraction * extent for fraction, extent in zip(grip_position, size)))
    scale = length / size.x
    for vertex, point in zip(mesh.data.vertices, oriented):
        vertex.co = (point - pivot) * scale
    mesh.matrix_world = Matrix.Identity(4)
    mesh.data.update()
    bpy.context.view_layer.objects.active = mesh
    count = triangles(mesh)
    if count > triangle_limit:
        modifier = mesh.modifiers.new("RuntimeTriangles", "DECIMATE")
        modifier.ratio = triangle_limit / count
        modifier.use_collapse_triangulate = True
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    count = triangles(mesh)
    if count <= 0 or count > triangle_limit:
        raise ValueError(f"Mesh exceeds the triangle budget: {count}")
    folder = Path(W.EXPORT) / "Weapons" / "Meshy" / args.weapon
    folder.mkdir(parents=True, exist_ok=True)
    textures = export_pbr((mesh,), folder, require_pbr=False, texture_size=1024)
    bpy.ops.object.select_all(action="DESELECT")
    mesh.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(folder / f"SM_WS2Starter_{args.weapon}.fbx"),
                             use_selection=True, object_types={"MESH"},
                             apply_scale_options="FBX_SCALE_ALL", mesh_smooth_type="FACE")
    print(f"WS2 WEAPON SOURCE id={args.weapon} triangles={count} size_cm={size * (scale * 100)} "
          f"grip={grip_position} maps={textures}", flush=True)


if __name__ == "__main__":
    main()
