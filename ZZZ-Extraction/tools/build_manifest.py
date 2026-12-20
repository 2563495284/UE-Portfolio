#!/usr/bin/env python3
"""Validate the exported character packs and write manifest files."""

from __future__ import annotations

import csv
import gzip
import hashlib
import json
import re
from collections import Counter, defaultdict
from pathlib import Path

from PIL import Image

ROOT = Path(r"D:\UE-Portfolio\ZZZ-Extraction")
OUT = ROOT / "Exports" / "Characters"
LOGS = ROOT / "logs"

CHARACTERS = [
    ("Miyabi", "星见雅", "Hoshimi Miyabi", "Avatar_Female_Size02_Unagi_Model", "2367377508", "export_Miyabi.log"),
    ("Yuzuha", "浮波柚叶", "Ukinami Yuzuha", "Avatar_Female_Size02_Yuzuha_Model", "386659901", "export_Yuzuha.log"),
    ("YiXuan", "仪玄", "Yi Xuan", "Avatar_Female_Size03_YiXuan_Model", "1906130191", "export_YiXuan.log"),
    ("Ellen", "艾莲·乔", "Ellen Joe", "Avatar_Female_Size02_Ellen_Model", "556270072", "export_Ellen.log"),
    ("Anby", "安比·德玛拉", "Anby Demara", "Avatar_Female_Size02_Anbi_Model", "54620123", "export_Anby.log"),
    ("ZhuYuan", "朱鸢", "Zhu Yuan", "Avatar_Female_Size03_ZhuYuan_Model", "1129124386", "export_ZhuYuan.log"),
    ("JaneDoe", "简·杜", "Jane Doe", "Avatar_Female_Size03_JaneDoe_Model", "324126999", "export_JaneDoe.log"),
    ("Burnice", "柏妮思·怀特", "Burnice White", "Avatar_Female_Size02_Burnice_Model", "3735969548", "export_Burnice.log"),
]


def read_text(path: Path) -> str:
    b = path.read_bytes()
    if b[:2] in (b"\xff\xfe", b"\xfe\xff"):
        return b.decode("utf-16", errors="replace")
    return b.decode("utf-8-sig", errors="replace")


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(4 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_converted(log: Path) -> dict:
    m = re.search(r"CONVERTED meshes=(\d+) materials=(\d+) textures=(\d+) animations=(\d+) morphs=(\d+) root=(\w+)", read_text(log))
    if not m:
        raise ValueError("CONVERTED line missing in " + str(log))
    values = m.groups()
    return {
        "meshes": int(values[0]), "materials": int(values[1]), "textures": int(values[2]),
        "animations": int(values[3]), "morphs": int(values[4]), "root": values[5] == "True",
    }


def parse_raw(log: Path) -> dict:
    line = next(x for x in read_text(log).splitlines() if x.startswith("FBX_RAW_REPORT="))
    j = json.loads(line[len("FBX_RAW_REPORT="):])
    kinds = Counter((o["type"], o.get("kind", "")) for o in j["objects"])
    return {
        "fbx_version": j["version"],
        "objects_by_type": dict(sorted(Counter(o["type"] for o in j["objects"]).items())),
        "model_kinds": dict(sorted(Counter(o.get("kind", "") for o in j["objects"] if o["type"] == "Model").items())),
        "geometry_kinds": dict(sorted(Counter(o.get("kind", "") for o in j["objects"] if o["type"] == "Geometry").items())),
        "deformer_kinds": dict(sorted(Counter(o.get("kind", "") for o in j["objects"] if o["type"] == "Deformer").items())),
        "connections": j["connections"],
    }


def parse_blender(log: Path) -> dict:
    for line in read_text(log).splitlines():
        if line.startswith("FBX_REPORT="):
            j = json.loads(line[len("FBX_REPORT="):])
            return {
                "status": "imported",
                "objects": j["objects"],
                "objects_by_type": j["objects_by_type"],
                "mesh_objects": len(j["mesh_names"]),
                "mesh_vertices": j["mesh_vertices"],
                "mesh_polygons": j["mesh_polygons"],
                "bones": j["bones"],
                "actions": j["actions"],
                "image_datablocks": j["images"],
                "material_slots": j["material_slots"],
            }
    errors = [line for line in read_text(log).splitlines() if "KeyError:" in line]
    return {"status": "blender_5.2_import_error", "error": errors[-1].strip() if errors else "unknown"}


def main() -> None:
    feedback = []
    for key, zh, en, animator, block, logname in CHARACTERS:
        directory = OUT / key
        fbx_files = list(directory.rglob("*.fbx"))
        if len(fbx_files) != 1:
            raise ValueError(f"{key}: expected exactly one FBX")
        fbx = fbx_files[0]
        pngs = []
        for p in sorted(directory.rglob("*.png")):
            with Image.open(p) as im:
                im.verify()
            with Image.open(p) as im:
                im.load()
                pngs.append({"file": p.relative_to(directory).as_posix(), "bytes": p.stat().st_size,
                             "width": im.width, "height": im.height, "mode": im.mode})
        objs = []
        for p in sorted(directory.rglob("*.obj")):
            text = read_text(p)
            objs.append({"file": p.relative_to(directory).as_posix(), "bytes": p.stat().st_size,
                         "vertices": sum(1 for line in text.splitlines() if line.startswith("v ")),
                         "faces": sum(1 for line in text.splitlines() if line.startswith("f "))})
        converted = parse_converted(LOGS / logname)
        raw = parse_raw(LOGS / f"fbx_raw_{key}.log")
        blender = parse_blender(LOGS / f"blender_import_{key}.log")
        if raw["geometry_kinds"].get("Mesh") != converted["meshes"]:
            raise ValueError(f"{key}: mesh count mismatch: {raw['geometry_kinds']} vs {converted}")
        if raw["objects_by_type"].get("Material") != converted["materials"]:
            raise ValueError(f"{key}: material count mismatch")
        if raw["objects_by_type"].get("Texture") != converted["textures"]:
            raise ValueError(f"{key}: texture count mismatch")
        if blender["status"] == "imported":
            if blender["mesh_objects"] != converted["meshes"] or blender["bones"] <= 0 or blender["mesh_vertices"] <= 0:
                raise ValueError(f"{key}: Blender import looks incomplete: {blender}")
        rec = {
            "key": key,
            "name_zh": zh,
            "name_en": en,
            "internal": {"animator": animator, "source_block": block + ".blk"},
            "conversion": converted,
            "fbx": {
                "file": fbx.relative_to(directory).as_posix(),
                "bytes": fbx.stat().st_size,
                "sha256": sha256(fbx),
                "raw": raw,
                "blender_5_2": blender,
            },
            "png_count": len(pngs),
            "pngs": pngs,
            "obj_fallback": objs,
        }
        feedback.append(rec)

    survey = json.loads((ROOT / "evidence" / "catalog_survey.json").read_text(encoding="utf-8"))
    catalog = {
        "source": "AnimeStudio 1.1.0 (commit 76234e9f6f5a839504f41f9612719529fe2309a5), game profile ZZZ",
        "game_version": "CNPRODWin3.4.0",
        "data_revision": 20542020,
        "blocks_scanned": 12214,
        "blocks_total_bytes": 72906485173,
        "asset_map_xml_bytes": (ROOT / "_catalog" / "zzz_assets.xml").stat().st_size,
        "cab_map_entries": 837001,
        "asset_entries_total": survey["total_scanned"],
        "entries_by_type": survey["counts"],
        "unique_names_by_type": survey["unique_names"],
        "blocks_with_indexed_non_monobehaviour_assets": survey["blocks_with_relevant_assets"],
    }
    manifest = {
        "schema": 1,
        "scope": "curated rigged character starter packs extracted from the local ZZZ 3.4.0 installation; not a whole-game dump",
        "characters": feedback,
        "totals": {
            "characters": len(feedback),
            "fbx": sum(1 for _ in feedback),
            "png": sum(x["png_count"] for x in feedback),
            "obj_fallback": sum(len(x["obj_fallback"]) for x in feedback),
            "fbx_blender_5_2_verified": sum(1 for x in feedback if x["fbx"]["blender_5_2"]["status"] == "imported"),
            "bytes_in_character_packs": sum(p.stat().st_size for p in OUT.rglob("*") if p.is_file()),
            "meshes_in_exported_fbx": sum(x["conversion"]["meshes"] for x in feedback),
            "bones_in_verified_fbx": sum(x["fbx"]["blender_5_2"].get("bones", 0) for x in feedback),
        },
        "catalog": catalog,
    }
    (ROOT / "manifest.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding="utf-8")
    with (ROOT / "manifest.csv").open("w", encoding="utf-8-sig", newline="") as f:
        w = csv.writer(f)
        w.writerow(["Key", "Chinese", "English", "Animator", "SourceBlock", "FBXBytes", "FBXSha256", "Meshes", "Materials",
                    "EmbeddedTextures", "MorphGroups", "Bones", "BlenderVerified", "TexturesPNG", "FallbackOBJ"])
        for x in feedback:
            w.writerow([x["key"], x["name_zh"], x["name_en"], x["internal"]["animator"], x["internal"]["source_block"],
                        x["fbx"]["bytes"], x["fbx"]["sha256"], x["conversion"]["meshes"], x["conversion"]["materials"],
                        x["conversion"]["textures"], x["conversion"]["morphs"], x["fbx"]["blender_5_2"].get("bones", ""),
                        x["fbx"]["blender_5_2"]["status"], x["png_count"], len(x["obj_fallback"])])
    print(json.dumps(manifest["totals"], ensure_ascii=False, indent=2))
    for x in feedback:
        b = x["fbx"]["blender_5_2"]
        print(f"{x['key']:8} {x['name_zh']:7} mesh={x['conversion']['meshes']:2} mat={x['conversion']['materials']:2} tex={x['png_count']:2} "
              f"CG={x['fbx']['raw']['geometry_kinds'].get('Mesh',0):2} blender={b['status']} "
              + (f"verts={b.get('mesh_vertices')} bones={b.get('bones')}" if b['status'] == 'imported' else ""))


if __name__ == "__main__":
    main()
