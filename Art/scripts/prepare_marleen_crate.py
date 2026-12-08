"""Fit the Meshy crate to its hand grip and export the mobile projectile mesh."""

import argparse
from pathlib import Path
import sys

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).parent))
from prepare_meshy_cast import export_pbr, triangles
import ws2_common as W


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mesh", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    W.reset_scene()
    bpy.ops.import_scene.gltf(filepath=str(args.mesh))
    meshes = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    if len(meshes) != 1:
        raise ValueError(f"Expected a single crate mesh, found {len(meshes)}")
    crate, = meshes
    bounds = [crate.matrix_world @ Vector(corner) for corner in crate.bound_box]
    minimum = Vector(tuple(min(corner[i] for corner in bounds) for i in range(3)))
    maximum = Vector(tuple(max(corner[i] for corner in bounds) for i in range(3)))
    size = maximum - minimum
    grip = (minimum + maximum) / 2
    grip.z = maximum.z - .018 * max(size.x, size.y)
    scale = .34 / max(size.x, size.y)
    for vertex in crate.data.vertices:
        vertex.co = (crate.matrix_world @ vertex.co - grip) * scale
    crate.matrix_world = Matrix.Identity(4)
    crate.data.update()
    bpy.context.view_layer.objects.active = crate
    if triangles(crate) > 3700:
        decimation = crate.modifiers.new("RuntimeTriangles", "DECIMATE")
        decimation.ratio = 3700 / triangles(crate)
        decimation.use_collapse_triangulate = True
        bpy.ops.object.modifier_apply(modifier=decimation.name)
    folder = Path(W.EXPORT) / "Weapons" / "Marleen"
    folder.mkdir(parents=True, exist_ok=True)
    maps = export_pbr((crate,), folder, texture_size=1024)
    bpy.ops.object.select_all(action="DESELECT")
    crate.select_set(True)
    bpy.ops.export_scene.fbx(filepath=str(folder / "SM_WS2Starter_getraenkekisten.fbx"),
                             use_selection=True, object_types={"MESH"},
                             apply_scale_options="FBX_SCALE_ALL", mesh_smooth_type="FACE")
    print(f"WS2 CRATE SOURCE triangles={triangles(crate)} size_cm={size * (scale * 100)} maps={maps}", flush=True)


if __name__ == "__main__":
    main()
