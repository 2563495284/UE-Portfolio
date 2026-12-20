"""Inspect a binary FBX object graph using Blender's bundled FBX parser."""

import sys
import json
from io_scene_fbx import parse_fbx

path = sys.argv[sys.argv.index("--") + 1]
root, version = parse_fbx.parse(path)
objects = []
connections = []
for elem in root.elems:
    if elem.id == b"Objects":
        for obj in elem.elems:
            name = obj.props[1].split(b"\x00\x01")[0].decode("utf-8", "replace") if len(obj.props) > 1 and isinstance(obj.props[1], bytes) else ""
            kind = obj.props[2].decode("ascii", "replace") if len(obj.props) > 2 and isinstance(obj.props[2], bytes) else ""
            objects.append((obj.props[0], obj.id.decode("ascii", "replace"), name, len(obj.elems), kind))
    elif elem.id == b"Connections":
        for conn in elem.elems:
            connections.append(tuple(str(x) for x in conn.props))
by_type = {}
for uid, typ, name, nchild, kind in objects:
    by_type.setdefault(typ, []).append(name)
print("FBX_RAW_REPORT=" + json.dumps({
    "version": str(version),
    "object_counts": {k: len(v) for k, v in by_type.items()},
    "models": by_type.get("Model", []),
    "geometry": by_type.get("Geometry", []),
    "deformers": by_type.get("Deformer", []),
    "connections": len(connections),
    "objects": [{"uid": str(uid), "type": typ, "name": name, "kind": kind} for uid, typ, name, _, kind in objects],
    "all_connections": connections,
}, ensure_ascii=False))
