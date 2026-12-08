"""Build the Waechter (sentinel) hull as SM_SentinelShell.fbx.

The shipped sentinel reused a rounded eye body, so from the arena camera it
read as one more salmon sphere in the horde. This script authors a flat,
four-plate pinwheel hull around a bright lens: from above the silhouette is a
notched ring with an off-centre plate rhythm, and the amber lens gives a second,
colour-only cue that survives the smallest on-screen size without competing
with the white player ring or the HDR-red defeat markers.

Three material slots are written so the runtime can tint them separately:

    0  hull   armour plates and the plate bevels
    1  trim   lens housing, vents, plate underside
    2  lens   the bright centre disc

Run headless:
    blender --background --python Tools/build_sentinel_shell.py

Output: Art/Export/Enemies/SM_SentinelShell.fbx
"""

import math
import os
import sys

import bpy
import bmesh

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "Art", "Export", "Enemies", "SM_SentinelShell.fbx")

HULL, TRIM, LENS = 0, 1, 2

# Overall footprint. The game normalises the mesh by its XY bounds, so only the
# proportions matter; 1 m across keeps the FBX readable in a DCC preview.
PLATE_INNER = 0.148
PLATE_OUTER = 0.432
PLATE_HALF_INNER = 0.104
PLATE_HALF_OUTER = 0.158
PLATE_SPIN = math.radians(14.0)
PLATE_TOP = 0.130
BASE_Z = 0.015

verts = []
faces = []
face_mats = []


def add_solid(poly, z0, z1, mat, bevel=0.020, top_scale=0.945):
    """Extrude a convex XY polygon into a solid with a chamfered top edge."""
    if z1 <= z0:
        raise ValueError("solid needs a positive height")
    cx = sum(p[0] for p in poly) / len(poly)
    cy = sum(p[1] for p in poly) / len(poly)

    def ring(z, scale):
        base = len(verts)
        for x, y in poly:
            verts.append((cx + (x - cx) * scale, cy + (y - cy) * scale, z))
        return base

    lower = ring(z0, 1.0)
    shoulder = ring(z1 - bevel, 1.0)
    upper = ring(z1, top_scale)
    count = len(poly)

    faces.append(tuple(lower + i for i in reversed(range(count))))
    face_mats.append(mat)
    faces.append(tuple(upper + i for i in range(count)))
    face_mats.append(mat)
    for i in range(count):
        j = (i + 1) % count
        faces.append((lower + i, lower + j, shoulder + j, shoulder + i))
        face_mats.append(mat)
        faces.append((shoulder + i, shoulder + j, upper + j, upper + i))
        face_mats.append(mat)


def add_disc(radius, z0, z1, sides, mat, bevel=0.010, top_scale=0.90):
    poly = [
        (radius * math.cos(2.0 * math.pi * i / sides), radius * math.sin(2.0 * math.pi * i / sides))
        for i in range(sides)
    ]
    add_solid(poly, z0, z1, mat, bevel=bevel, top_scale=top_scale)


def plate_polygon(angle):
    """Flat trapezoid plate, spun off its radial axis so the four read as a pinwheel."""
    local = [
        (-PLATE_HALF_INNER, PLATE_INNER),
        (PLATE_HALF_INNER, PLATE_INNER),
        (PLATE_HALF_OUTER, PLATE_OUTER),
        (-PLATE_HALF_OUTER, PLATE_OUTER),
    ]
    ca, sa = math.cos(angle), math.sin(angle)
    rotated = []
    for x, y in local:
        # Spin the plate about its own centroid before placing it radially.
        ox, oy = x, y - (PLATE_INNER + PLATE_OUTER) * 0.5
        sx = ox * math.cos(PLATE_SPIN) - oy * math.sin(PLATE_SPIN)
        sy = ox * math.sin(PLATE_SPIN) + oy * math.cos(PLATE_SPIN)
        placed_x = sx
        placed_y = sy + (PLATE_INNER + PLATE_OUTER) * 0.5
        rotated.append((placed_x * ca - placed_y * sa, placed_x * sa + placed_y * ca))
    return rotated


def build():
    for index in range(4):
        angle = index * math.pi * 0.5
        add_solid(plate_polygon(angle), BASE_Z, PLATE_TOP, HULL, bevel=0.024, top_scale=0.93)

    # Vents sit in the four gaps so the notches read as designed structure.
    for index in range(4):
        angle = index * math.pi * 0.5 + math.pi * 0.25
        ca, sa = math.cos(angle), math.sin(angle)
        vent = [(-0.055, 0.330), (0.055, 0.330), (0.070, 0.395), (-0.070, 0.395)]
        add_solid(
            [(x * ca - y * sa, x * sa + y * ca) for x, y in vent],
            BASE_Z, 0.072, TRIM, bevel=0.012, top_scale=0.92,
        )

    add_disc(0.188, BASE_Z, 0.116, 8, TRIM, bevel=0.018, top_scale=0.94)
    add_disc(0.146, 0.108, 0.162, 12, LENS, bevel=0.014, top_scale=0.86)


def to_object():
    mesh = bpy.data.meshes.new("SM_SentinelShell")
    mesh.from_pydata(verts, [], faces)
    mesh.validate(verbose=False)
    mesh.update()

    for name in ("WS2_SentinelHull", "WS2_SentinelTrim", "WS2_SentinelLens"):
        material = bpy.data.materials.new(name)
        material.use_nodes = True
        mesh.materials.append(material)
    for polygon, mat in zip(mesh.polygons, face_mats):
        polygon.material_index = mat

    obj = bpy.data.objects.new("SM_SentinelShell", mesh)
    bpy.context.collection.objects.link(obj)

    editable = bmesh.new()
    editable.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(editable, faces=editable.faces)
    bmesh.ops.remove_doubles(editable, verts=editable.verts, dist=1e-5)
    editable.to_mesh(mesh)
    editable.free()

    for polygon in mesh.polygons:
        polygon.use_smooth = False
    return obj


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    build()
    obj = to_object()
    mesh = obj.data
    tris = sum(len(p.vertices) - 2 for p in mesh.polygons)
    print(f"SENTINEL SHELL verts={len(mesh.vertices)} faces={len(mesh.polygons)} tris={tris}")

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=OUT,
        use_selection=True,
        object_types={"MESH"},
        apply_scale_options="FBX_SCALE_NONE",
        # Blender writes metres; Unreal reads the FBX as centimetres, so this
        # export lands the 1 m hull at 100 cm without an extra import scale.
        global_scale=1.0,
        mesh_smooth_type="FACE",
        use_mesh_modifiers=True,
        bake_anim=False,
        path_mode="AUTO",
        embed_textures=False,
    )
    if not os.path.isfile(OUT):
        sys.exit("FBX was not written")
    print(f"SENTINEL SHELL wrote {OUT} ({os.path.getsize(OUT)} bytes) tris={tris}")


if __name__ == "__main__":
    main()
