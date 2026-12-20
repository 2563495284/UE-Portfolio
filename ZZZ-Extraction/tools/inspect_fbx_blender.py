"""Headless Blender check: import one FBX and print content counts as JSON."""

import bpy
import json
import sys

path = sys.argv[sys.argv.index("--") + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
result = bpy.ops.import_scene.fbx(filepath=path)
objects = list(bpy.context.scene.objects)
meshes = [o for o in objects if o.type == "MESH"]
armatures = [o for o in objects if o.type == "ARMATURE"]
report = {
    "path": path,
    "import_result": sorted(result),
    "objects": len(objects),
    "objects_by_type": {},
    "mesh_vertices": sum(len(o.data.vertices) for o in meshes),
    "mesh_polygons": sum(len(o.data.polygons) for o in meshes),
    "mesh_names": [o.name for o in meshes],
    "material_slots": sum(len(o.data.materials) for o in meshes),
    "material_names": sorted({m.name for o in meshes for m in o.data.materials if m}),
    "armatures": len(armatures),
    "bones": sum(len(o.data.bones) for o in armatures),
    "actions": len(bpy.data.actions),
    "action_names": [a.name for a in bpy.data.actions],
    "images": len(bpy.data.images),
    "image_names": [i.name for i in bpy.data.images],
}
for o in objects:
    report["objects_by_type"][o.type] = report["objects_by_type"].get(o.type, 0) + 1
print("FBX_REPORT=" + json.dumps(report, ensure_ascii=False))
