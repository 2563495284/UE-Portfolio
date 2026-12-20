#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ZZZ-UI 素材实际提取脚本（REA 辅助核验 + AnimeStudio 1.1.0 DepFix 副本导出）
=========================================================================

输入:
  - 筛选清单: D:\\UE-Portfolio\\output\\DeepSeek-UI\\ui_manifest.json（(type,name) -> 三屏/共用组件分类）
  - 游戏资源块: E:\\miHoYo Launcher\\games\\ZenlessZoneZero Game\\ZenlessZoneZero_Data\\StreamingAssets\\Blocks
  - AnimeStudio: D:\\UE-Portfolio\\ZZZ-Extraction\\_work\\AnimeStudio-DepFix\\AnimeStudio.CLI.exe
  - CABMap: D:\\UE-Portfolio\\ZZZ-Extraction\\_work\\Maps\\zzz_assets.bin（只读加载，不重写）

输出（默认脚本所在目录）:
  extracted/<group>/<Type>/<filename>
  extraction_manifest.json / extraction_manifest.csv / extraction_summary.json
  extraction_logs/batch_*.log

说明:
  - 只读游戏块；会在输出目录下创建临时 staging 副本（复制所需 .blk 后用文件夹批量加载，避免重复加载 CABMap），
    提取结束后删除 staging；不修改游戏安装目录、Portfolio 工程、原始素材或 DeepSeek-UI 交付物。
  - 只提取可直接使用的 UI 视觉资源：Sprite / Texture2D / Font / TextAsset（Spine atlas/skel）。
  - 不提取 Material / Animator / AnimationClip（索引级动效/控制器/材质无法脱离 prefab 直接还原为 UE UI 资产）。
"""

from __future__ import annotations

import argparse
import collections
import csv
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time
import zlib
from pathlib import Path
from typing import Any

DEFAULT_SOURCE_MANIFEST = Path(r"D:\UE-Portfolio\output\DeepSeek-UI\ui_manifest.json")
DEFAULT_OUT_DIR = Path(__file__).resolve().parent
DEFAULT_GAME_BLOCKS = Path(r"E:\miHoYo Launcher\games\ZenlessZoneZero Game\ZenlessZoneZero_Data\StreamingAssets\Blocks")
DEFAULT_CLI = Path(r"D:\UE-Portfolio\ZZZ-Extraction\_work\AnimeStudio-DepFix\AnimeStudio.CLI.exe")
DEFAULT_WORKDIR = Path(r"D:\UE-Portfolio\ZZZ-Extraction\_work")

GROUP_ORDER = ["street_hud", "esc_main_menu", "activity_overview_detail", "shared_components"]
GROUP_ZH = {
    "street_hud": "街区 HUD",
    "esc_main_menu": "Esc 主菜单",
    "activity_overview_detail": "活动总览与详情",
    "shared_components": "共用组件",
}
CATEGORY_ZH = {
    "icon": "图标",
    "poster_banner": "海报/横幅",
    "panel_background": "底板/背景/面板",
    "button_tab": "按钮/页签",
    "card_list": "卡片/列表/奖励",
    "text_label": "文字/标签/标题",
    "illustration": "插画/内容图",
    "sprite_atlas": "图集贴图（sactx）",
    "ui_spine": "UI Spine（骨骼/图集/材质）",
    "motion": "UI 动效（AnimationClip）",
    "ui_controller": "UI 控制器（Animator）",
    "ui_material": "UI 材质/特效",
    "font": "字体",
    "other": "其他 UI 元素",
}
CONF_ZH = {"high": "高可信", "to_confirm": "待确认"}
VISUAL_TYPES = ("Sprite", "Texture2D", "Font", "TextAsset")
PNG_SIG = b"\x89PNG\r\n\x1a\n"
PNG_CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}
PNG_MODE = {(0, 8): "L", (2, 8): "RGB", (3, 8): "P", (4, 8): "LA", (6, 8): "RGBA"}


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def validate_png_bytes(data: bytes) -> dict[str, Any]:
    r: dict[str, Any] = {"ok": False, "width": None, "height": None, "mode": None, "bit_depth": None, "error": None}
    if not data.startswith(PNG_SIG):
        r["error"] = "bad_signature"
        return r
    pos = 8
    idat = bytearray()
    width = height = bit_depth = color_type = interlace = None
    seen_ihdr = seen_iend = seen_plte = False
    while pos + 8 <= len(data):
        length = struct.unpack(">I", data[pos : pos + 4])[0]
        ctype = data[pos + 4 : pos + 8]
        ps = pos + 8
        pe = ps + length
        ce = pe + 4
        if ce > len(data):
            r["error"] = "truncated_chunk"
            return r
        payload = data[ps:pe]
        stored_crc = struct.unpack(">I", data[pe:ce])[0]
        if (zlib.crc32(ctype + payload) & 0xFFFFFFFF) != stored_crc:
            r["error"] = "crc_mismatch"
            return r
        if ctype == b"IHDR":
            if length != 13:
                r["error"] = "bad_ihdr"
                return r
            (width, height, bit_depth, color_type, comp, filt, interlace) = struct.unpack(">IIBBBBB", payload)
            r.update(width=width, height=height, bit_depth=bit_depth, mode=PNG_MODE.get((color_type, bit_depth), f"ct{color_type}_bd{bit_depth}"))
            if width <= 0 or height <= 0 or comp != 0 or filt != 0 or interlace not in (0, 1):
                r["error"] = "bad_ihdr_flags"
                return r
            seen_ihdr = True
        elif ctype == b"PLTE":
            seen_plte = True
        elif ctype == b"IDAT":
            idat.extend(payload)
        elif ctype == b"IEND":
            seen_iend = True
            break
        pos = ce
    if not seen_ihdr:
        r["error"] = "missing_ihdr"
        return r
    if not seen_iend:
        r["error"] = "missing_iend"
        return r
    if color_type == 3 and not seen_plte:
        r["error"] = "missing_plte"
        return r
    try:
        raw = zlib.decompress(bytes(idat))
    except zlib.error as exc:
        r["error"] = f"zlib:{exc}"
        return r
    if interlace == 0:
        ch = PNG_CHANNELS.get(color_type)
        if ch is None:
            r["error"] = "bad_color_type"
            return r
        stride = (width * ch * bit_depth + 7) // 8
        if len(raw) != height * (stride + 1):
            r["error"] = "decoded_size_mismatch"
            return r
        for row in range(height):
            if raw[row * (stride + 1)] > 4:
                r["error"] = "bad_filter_byte"
                return r
    r["ok"] = True
    return r


def validate_font_bytes(data: bytes) -> dict[str, Any]:
    if data[:4] == b"OTTO":
        return {"ok": True, "format": "OTF", "error": None}
    if data[:4] in (b"\x00\x01\x00\x00", b"true", b"ttcf"):
        return {"ok": True, "format": "TTF/TTC", "error": None}
    if data[:4] == b"wOFF":
        return {"ok": True, "format": "WOFF", "error": None}
    return {"ok": False, "format": "unknown", "error": "unrecognized_font_magic"}


def build_spine_bundles(out_dir: Path, extracted_dir: Path, files: list[dict[str, Any]]) -> list[dict[str, Any]]:
    """为每个 .atlas 组装可直接导入的 Spine 目录（atlas + skel + 页面贴图副本）。"""
    # 清理旧的 Spine 组装目录（只清理 extracted/<group>/Spine）
    for grp in GROUP_ORDER:
        sp = extracted_dir / grp / "Spine"
        if sp.exists():
            shutil.rmtree(sp, ignore_errors=True)
    by_name_type = {(r["group"], r["type"], r["filename"]): r for r in files}
    png_by_group_name: dict[tuple[str, str], list[dict[str, Any]]] = collections.defaultdict(list)
    for r in files:
        if r["filename"].lower().endswith(".png"):
            png_by_group_name[(r["group"], r["filename"].lower())].append(r)
    bundles = []
    for atlas_rec in files:
        if atlas_rec["type"] != "TextAsset" or not atlas_rec["filename"].endswith(".atlas"):
            continue
        group = atlas_rec["group"]
        stem = atlas_rec["filename"][:-6]  # strip .atlas
        atlas_path = out_dir / atlas_rec["output_path"]
        try:
            first_line = atlas_path.read_text(encoding="utf-8", errors="replace").splitlines()[0].strip()
        except Exception:
            first_line = ""
        page_ref = first_line if first_line.lower().endswith(".png") else stem + ".png"
        skel_rec = by_name_type.get((group, "TextAsset", stem + ".skel"))
        if not skel_rec:
            # 例如 UISpine_Lindverne.atlas 对应 UISpine_Lindverne_body.skel
            skel_candidates = sorted(
                (r for r in files if r["group"] == group and r["type"] == "TextAsset" and r["filename"].startswith(stem + "_") and r["filename"].endswith(".skel")),
                key=lambda r: r["filename"],
            )
            skel_rec = skel_candidates[0] if skel_candidates else None
        page_candidates = png_by_group_name.get((group, page_ref.lower()), [])
        remapped_from = None
        if not page_candidates:
            page_candidates = png_by_group_name.get((group, (stem + ".png").lower()), [])
            if page_candidates:
                remapped_from = page_candidates[0]["filename"]
        page_rec = page_candidates[0] if page_candidates else None
        bundle_rel = f"extracted/{group}/Spine/{stem}"
        bundle_dir = out_dir / bundle_rel
        bundle_dir.mkdir(parents=True, exist_ok=True)
        # 复制 atlas 与 skel
        atlas_dst = bundle_dir / atlas_rec["filename"]
        shutil.copyfile(atlas_path, atlas_dst)
        skel_rel = None
        if skel_rec:
            shutil.copyfile(out_dir / skel_rec["output_path"], bundle_dir / skel_rec["filename"])
            skel_rel = f"{bundle_rel}/{skel_rec['filename']}"
        page_bundle_rel = None
        if page_rec:
            # 以 atlas 第一行引用的文件名放入 bundle（必要时重命名，如 ActivityNeighborGiftsspine -> spine.png）
            page_dst = bundle_dir / page_ref
            shutil.copyfile(out_dir / page_rec["output_path"], page_dst)
            page_bundle_rel = f"{bundle_rel}/{page_ref}"
        bundles.append(
            {
                "spine_name": stem,
                "group": group,
                "group_zh": GROUP_ZH.get(group, group),
                "confidence": atlas_rec.get("confidence"),
                "confidence_zh": atlas_rec.get("confidence_zh"),
                "bundle_dir": bundle_rel,
                "atlas": f"{bundle_rel}/{atlas_rec['filename']}",
                "skel": skel_rel,
                "page_ref": page_ref,
                "page_texture_source": page_rec["output_path"] if page_rec else None,
                "page_texture_in_bundle": page_bundle_rel,
                "page_remapped_from": remapped_from,
                "complete": bool(skel_rec and page_rec),
            }
        )
    bundles.sort(key=lambda b: (GROUP_ORDER.index(b["group"]) if b["group"] in GROUP_ORDER else 99, b["spine_name"]))
    return bundles


def write_gallery(out_dir: Path, files: list[dict[str, Any]], spine_bundles: list[dict[str, Any]]) -> None:
    """生成高可信 UI 素材的离线 HTML 预览（图片懒加载），便于人工浏览与验收。"""
    high_pngs = [r for r in files if r["confidence"] == "high" and r["output_path"].lower().endswith(".png")]
    high_fonts = [r for r in files if r["confidence"] == "high" and r["type"] == "Font"]
    high_spines = [b for b in spine_bundles if b["confidence"] == "high"]
    parts = [
        "<!DOCTYPE html><html lang=\"zh-CN\"><head><meta charset=\"utf-8\">",
        "<title>ZZZ UI 素材提取预览（高可信）</title>",
        "<style>body{font-family:Segoe UI,'Microsoft YaHei',sans-serif;background:#14161a;color:#e8e8e8;margin:24px}",
        "h1{font-size:22px}h2{font-size:18px;margin-top:32px;border-left:4px solid #6cf;padding-left:8px}",
        ".grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:10px}",
        ".card{background:#1e2228;border:1px solid #2c323b;border-radius:6px;padding:8px;text-align:center}",
        ".card img{max-width:100%;max-height:110px;object-fit:contain;background:repeating-conic-gradient(#2b2f36 0% 25%,#20242a 0% 50%) 50%/16px 16px}",
        ".name{font-size:11px;word-break:break-all;margin-top:6px;color:#bfc8d4}",
        ".meta{font-size:10px;color:#7f8a99}.links a{color:#8cf;margin-right:12px}",
        "details{margin:12px 0}summary{cursor:pointer;color:#9fd}</style></head><body>",
        "<h1>绝区零三屏 UI 素材提取预览（高可信）</h1>",
        f"<p>高可信 PNG：{len(high_pngs)} 张；高可信字体：{len(high_fonts)} 个；高可信 Spine 组装：{sum(1 for b in high_spines if b['complete'])} 套。全部文件与待确认资源见 <a style='color:#8cf' href='extraction_manifest.csv'>extraction_manifest.csv</a>。</p>",
        f"<p class='links'><a href='extraction_manifest.json'>extraction_manifest.json</a><a href='extraction_summary.json'>extraction_summary.json</a><a href='README.md'>README.md</a></p>",
    ]
    for g in GROUP_ORDER:
        grp_items = [r for r in high_pngs if r["group"] == g]
        if not grp_items:
            continue
        parts.append(f"<h2>{GROUP_ZH[g]}（{g}）· 高可信 PNG {len(grp_items)} 张</h2><div class=\"grid\">")
        for r in grp_items:
            v = r.get("validation", {})
            rel = r["output_path"]
            parts.append(
                f"<div class='card'><a href='{rel}' target='_blank'><img loading='lazy' src='{rel}' alt='{r['name']}'></a>"
                f"<div class='name'>{r['name']}</div><div class='meta'>{r['type']} · {v.get('width')}×{v.get('height')} · {r['bytes']} B</div></div>"
            )
        parts.append("</div>")
    if high_fonts:
        parts.append(f"<h2>共用组件 · 高可信字体 {len(high_fonts)} 个</h2><ul>")
        for r in high_fonts:
            parts.append(f"<li><a style='color:#8cf' href='{r['output_path']}'>{r['name']}</a>（{r['filename']}，{r['bytes']} B）</li>")
        parts.append("</ul>")
    if high_spines:
        parts.append(f"<h2>UI Spine 组装（{len(high_spines)} 套）</h2><ul>")
        for b in high_spines:
            status = "完整" if b["complete"] else "缺页面/骨骼"
            parts.append(f"<li>{b['spine_name']}（{b['group_zh']}，{status}）：<a style='color:#8cf' href='{b['bundle_dir']}/'>{b['bundle_dir']}</a></li>")
        parts.append("</ul>")
    parts.append("</body></html>")
    (out_dir / "gallery.html").write_text("\n".join(parts), encoding="utf-8")


def select_items(source_manifest: dict[str, Any], scope: str) -> list[dict[str, Any]]:
    items = source_manifest["items"]
    out = []
    for it in items:
        t = it["type"]
        conf = it["confidence"]
        g = it["group"]
        if t not in VISUAL_TYPES:
            continue
        if scope == "core_high":
            if conf == "high" and t in ("Sprite", "Texture2D", "Font"):
                out.append(it)
        elif scope == "non_activity_visual":
            # 三屏中非活动组的全部视觉候选 + 活动组高可信视觉候选
            if g != "activity_overview_detail" or conf == "high":
                out.append(it)
        elif scope == "all_visual":
            out.append(it)
        else:
            raise ValueError(scope)
    return out


def choose_block(it: dict[str, Any], blocks_dir: Path) -> str | None:
    for b in sorted(it.get("source_blocks", [])):
        if (blocks_dir / b).is_file():
            return b
    return None


def plan_batches(items: list[dict[str, Any]], blocks_dir: Path, max_pattern_chars: int = 14000) -> tuple[list[dict[str, Any]], list[dict[str, Any]]]:
    """为每个条目选定源块，并按名称正则长度分批（每批独立复制所需块，避免重复加载 map）。"""
    missing_block = []
    by_block: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    for it in items:
        b = choose_block(it, blocks_dir)
        if not b:
            missing_block.append(it)
            continue
        by_block[b].append(it)

    # 按块名排序，统计每个块的名称列表；若单批 pattern 超限则切分
    blocks = sorted(by_block)
    batches: list[dict[str, Any]] = []
    cur_blocks: list[str] = []
    cur_items: list[dict[str, Any]] = []
    cur_names: list[str] = []
    cur_len = 0

    def flush() -> None:
        nonlocal cur_blocks, cur_items, cur_names, cur_len
        if cur_items:
            batches.append({"blocks": cur_blocks[:], "items": cur_items[:], "names": cur_names[:]})
        cur_blocks, cur_items, cur_names, cur_len = [], [], [], 0

    for b in blocks:
        bitems = by_block[b]
        # 估算新增 pattern 长度（含转义与 | 和括号）
        add_names = []
        seen = {n for n in cur_names}
        add_len = 0
        for it in bitems:
            nm = it["name"]
            if nm not in seen:
                seen.add(nm)
                add_names.append(nm)
                add_len += len(re.escape(nm)) + 1
        if cur_items and cur_len + add_len > max_pattern_chars:
            flush()
            seen = set()
            add_names = []
            add_len = 0
            for it in bitems:
                nm = it["name"]
                if nm not in seen:
                    seen.add(nm)
                    add_names.append(nm)
                    add_len += len(re.escape(nm)) + 1
        cur_blocks.append(b)
        cur_items.extend(bitems)
        cur_names.extend(add_names)
        cur_len += add_len
    flush()
    return batches, missing_block


def build_pattern(names: list[str]) -> str:
    # 允许 AssetMap 名称首尾空白（例如实际资源名 "Activityvictoria "），匹配后在映射阶段 strip
    return r"^(?:\s*(?:" + "|".join(re.escape(n) for n in sorted(set(names))) + r")\s*)$"


def output_file_for(raw_dir: Path, type_: str, name: str) -> tuple[Path | None, str]:
    """返回 (raw文件路径, 最终标准文件名)。"""
    tdir = raw_dir / type_
    if type_ in ("Sprite", "Texture2D"):
        p = tdir / f"{name}.png"
        return (p, p.name) if p.is_file() else (None, f"{name}.png")
    if type_ == "Font":
        for ext in (".otf", ".ttf", ".ttc", ".woff"):
            p = tdir / f"{name}{ext}"
            if p.is_file():
                return p, p.name
        return None, f"{name}.otf"
    if type_ == "TextAsset":
        # AnimeStudio 的 TextAsset Convert 输出统一追加 .txt；原名已带 .atlas/.skel 时还原原名
        if name.endswith(".atlas") or name.endswith(".skel"):
            p = tdir / f"{name}.txt"
            if not p.is_file():
                p = tdir / name
            return (p, name) if p.is_file() else (None, name)
        p = tdir / f"{name}.txt"
        if not p.is_file():
            p = tdir / name
        return (p, p.name) if p.is_file() else (None, f"{name}.txt")
    return None, name


def main() -> int:
    ap = argparse.ArgumentParser(description="使用 AnimeStudio 实际导出三屏 UI 视觉资源")
    ap.add_argument("--source-manifest", default=str(DEFAULT_SOURCE_MANIFEST))
    ap.add_argument("--out-dir", default=str(DEFAULT_OUT_DIR))
    ap.add_argument("--game-blocks", default=str(DEFAULT_GAME_BLOCKS))
    ap.add_argument("--cli", default=str(DEFAULT_CLI))
    ap.add_argument("--workdir", default=str(DEFAULT_WORKDIR))
    ap.add_argument("--scope", choices=["core_high", "non_activity_visual", "all_visual"], default="all_visual")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--postprocess-only", action="store_true", help="不重新导出，仅基于已有 extraction_manifest.json 生成 Spine 组装与 gallery.html")
    ap.add_argument("--max-pattern-chars", type=int, default=14000)
    ap.add_argument("--keep-staging", action="store_true")
    args = ap.parse_args()

    source_manifest_path = Path(args.source_manifest).resolve()
    out_dir = Path(args.out_dir).resolve()
    blocks_dir = Path(args.game_blocks).resolve()
    cli = Path(args.cli).resolve()
    workdir = Path(args.workdir).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    source_manifest = json.loads(source_manifest_path.read_text(encoding="utf-8"))
    selected = select_items(source_manifest, args.scope)
    batches, missing_block = plan_batches(selected, blocks_dir, args.max_pattern_chars)

    plan = {
        "scope": args.scope,
        "selected_items": len(selected),
        "selected_by_type": dict(sorted(collections.Counter(i["type"] for i in selected).items())),
        "selected_by_group": dict(sorted(collections.Counter(i["group"] for i in selected).items(), key=lambda kv: GROUP_ORDER.index(kv[0]))),
        "selected_by_confidence": dict(sorted(collections.Counter(i["confidence"] for i in selected).items())),
        "unique_blocks": len({b for b in batches for b in b["blocks"]}),
        "batches": len(batches),
        "blocks_total_bytes": sum((blocks_dir / b).stat().st_size for b in sorted({b for bb in batches for b in bb["blocks"]})),
        "missing_source_block": len(missing_block),
        "cli": str(cli),
        "workdir": str(workdir),
    }
    print(json.dumps(plan, ensure_ascii=False, indent=2))
    if args.dry_run:
        for i, b in enumerate(batches, 1):
            print(f"batch {i}: blocks={len(b['blocks'])} items={len(b['items'])} names={len(b['names'])} pattern_chars={len(build_pattern(b['names']))}")
        return 0
    if args.postprocess_only:
        mp = out_dir / "extraction_manifest.json"
        if not mp.is_file():
            print(f"[ERROR] manifest not found: {mp}", file=sys.stderr)
            return 2
        manifest = json.loads(mp.read_text(encoding="utf-8"))
        files = manifest["files"]
        bundles = build_spine_bundles(out_dir, out_dir / "extracted", files)
        summary = manifest["summary"]
        summary["spine_bundles"] = len(bundles)
        summary["spine_bundles_complete"] = sum(1 for b in bundles if b["complete"])
        summary["spine_bundles_incomplete"] = [b["spine_name"] for b in bundles if not b["complete"]]
        manifest["spine_bundles"] = bundles
        mp.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        (out_dir / "spine_bundles.json").write_text(json.dumps(bundles, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        (out_dir / "extraction_summary.json").write_text(json.dumps(summary, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        write_gallery(out_dir, files, bundles)
        print(json.dumps({"postprocess_only": True, "spine_bundles": len(bundles), "complete": summary["spine_bundles_complete"], "incomplete": summary["spine_bundles_incomplete"]}, ensure_ascii=False, indent=2))
        return 0

    if not cli.is_file():
        print(f"[ERROR] AnimeStudio CLI not found: {cli}", file=sys.stderr)
        return 2
    if not (workdir / "Maps" / "zzz_assets.bin").is_file():
        print(f"[ERROR] CABMap not found in {workdir / 'Maps'}", file=sys.stderr)
        return 2

    run_id = time.strftime("%Y%m%d-%H%M%S")
    staging_root = out_dir / f"_staging_{run_id}"
    raw_dir = out_dir / f"_raw_{run_id}"
    logs_dir = out_dir / "extraction_logs"
    extracted_dir = out_dir / "extracted"
    logs_dir.mkdir(parents=True, exist_ok=True)
    raw_dir.mkdir(parents=True, exist_ok=True)
    if extracted_dir.exists():
        shutil.rmtree(extracted_dir)
    extracted_dir.mkdir(parents=True, exist_ok=True)

    # 清理旧的临时目录
    for p in out_dir.glob("_staging_*"):
        if p.is_dir():
            shutil.rmtree(p, ignore_errors=True)
    for p in out_dir.glob("_raw_*"):
        if p.is_dir() and p != raw_dir:
            shutil.rmtree(p, ignore_errors=True)

    log_records = []
    total_exported_logs = 0
    started = time.time()
    for idx, batch in enumerate(batches, start=1):
        staging = staging_root / f"batch_{idx:02d}"
        staging.mkdir(parents=True, exist_ok=True)
        for b in batch["blocks"]:
            shutil.copyfile(blocks_dir / b, staging / b)
        pattern = build_pattern(batch["names"])
        types = []
        present_types = {it["type"] for it in batch["items"]}
        if "Sprite" in present_types or "Texture2D" in present_types:
            types.extend(["Texture2D", "Sprite"])
        if "Font" in present_types:
            types.append("Font")
        if "TextAsset" in present_types:
            types.append("TextAsset")
        log_path = logs_dir / f"batch_{idx:02d}.log"
        cmd = [
            str(cli),
            str(staging),
            str(raw_dir),
            "--game",
            "ZZZ",
            "--map_op",
            "CABMap,Load",
            "--map_name",
            "zzz_assets",
            "--types",
            *types,
            "--names",
            pattern,
            "--export_type",
            "Convert",
            "--group_assets",
            "ByType",
            "--logger_flags",
            "Info",
        ]
        t0 = time.time()
        with log_path.open("w", encoding="utf-8", errors="replace") as logf:
            proc = subprocess.run(cmd, cwd=str(workdir), stdout=logf, stderr=subprocess.STDOUT)
        dt = time.time() - t0
        # 统计日志导出行
        log_text = log_path.read_text(encoding="utf-8", errors="replace")
        exp_lines = [ln for ln in log_text.splitlines() if "Exporting " in ln]
        err_lines = [ln for ln in log_text.splitlines() if "[Error]" in ln or "error" in ln.lower()]
        total_exported_logs += len(exp_lines)
        rec = {
            "batch": idx,
            "blocks": len(batch["blocks"]),
            "items": len(batch["items"]),
            "names": len(batch["names"]),
            "pattern_chars": len(pattern),
            "types": types,
            "returncode": proc.returncode,
            "seconds": round(dt, 2),
            "exporting_log_lines": len(exp_lines),
            "error_lines": err_lines[:10],
            "log": str(log_path.relative_to(out_dir)).replace("\\", "/"),
        }
        log_records.append(rec)
        print(f"[batch {idx}/{len(batches)}] blocks={rec['blocks']} names={rec['names']} rc={proc.returncode} exported_log={len(exp_lines)} sec={rec['seconds']}", flush=True)
        if not args.keep_staging:
            shutil.rmtree(staging, ignore_errors=True)

    # 建立 (type,name) -> selected item 映射（用于附加信息）
    selected_by_type_name = {(it["type"], it["name"]): it for it in selected}
    selected_by_name: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    for it in selected:
        selected_by_name[it["name"]].append(it)

    # 扫描 raw 输出文件
    outputs: list[dict[str, Any]] = []
    for tdir in sorted(raw_dir.iterdir()) if raw_dir.exists() else []:
        if not tdir.is_dir():
            continue
        raw_type = tdir.name
        for p in sorted(tdir.iterdir()):
            if not p.is_file():
                continue
            outputs.append({"raw_type": raw_type, "raw_path": p, "filename": p.name})

    # 映射输出 -> 清单条目
    matched_items: dict[tuple[str, str], dict[str, Any]] = {}
    extra_outputs: list[dict[str, Any]] = []
    unmapped_outputs: list[dict[str, Any]] = []
    for o in outputs:
        raw_type = o["raw_type"]
        fname = o["filename"]
        if raw_type in ("Sprite", "Texture2D"):
            logical_name = fname[:-4] if fname.endswith(".png") else os.path.splitext(fname)[0]
        elif raw_type == "TextAsset":
            logical_name = fname[:-4] if fname.endswith(".txt") else fname
        elif raw_type == "Font":
            logical_name = os.path.splitext(fname)[0]
        else:
            logical_name = os.path.splitext(fname)[0]
        logical_name = logical_name.strip()
        key = (raw_type, logical_name)
        if key in selected_by_type_name:
            matched_items[key] = {**o, "logical_name": logical_name}
        else:
            # 同名但不同类型（姐妹资产）或完全未在清单中
            sibs = selected_by_name.get(logical_name, [])
            if sibs:
                extra_outputs.append({**o, "logical_name": logical_name, "sibling_item": sibs[0]})
            else:
                unmapped_outputs.append({**o, "logical_name": logical_name})

    # 组织最终文件并校验
    records: list[dict[str, Any]] = []
    missing_items: list[dict[str, Any]] = []
    errors = []

    def finalize_record(o: dict[str, Any], base_item: dict[str, Any] | None, extra: bool) -> dict[str, Any]:
        raw_type = o["raw_type"]
        logical_name = o["logical_name"]
        # 决定标准文件名与最终输出路径
        if raw_type in ("Sprite", "Texture2D"):
            fname = logical_name + ".png"
            final_name = fname
            target_dir = extracted_dir / base_item["group"] / raw_type
        elif raw_type == "TextAsset":
            if logical_name.endswith(".atlas") or logical_name.endswith(".skel"):
                final_name = logical_name
            else:
                final_name = o["filename"] if o["filename"].endswith(".txt") else logical_name + ".txt"
            target_dir = extracted_dir / base_item["group"] / raw_type
        elif raw_type == "Font":
            final_name = o["filename"]
            target_dir = extracted_dir / base_item["group"] / raw_type
        else:
            final_name = o["filename"]
            target_dir = extracted_dir / base_item["group"] / raw_type
        target_dir.mkdir(parents=True, exist_ok=True)
        # Windows 文件系统大小写不敏感：若同名仅大小写不同（如 SideBarPress_IconModification），
        # 为后续条目加 __case 后缀，保证两个条目都保留独立文件。
        existing = [p for p in target_dir.iterdir() if p.name.lower() == final_name.lower()]
        if existing:
            stem, ext = os.path.splitext(final_name)
            if existing[0].name == final_name:
                final_name = f"{stem}__dup{ext}"
            else:
                final_name = f"{stem}__case{ext}"
            dest = target_dir / final_name
            if dest.exists():
                n = 2
                while True:
                    cand = target_dir / f"{stem}__case{n}{ext}"
                    if not cand.exists():
                        dest = cand
                        final_name = cand.name
                        break
                    n += 1
        else:
            dest = target_dir / final_name
        shutil.move(str(o["raw_path"]), str(dest))
        data = dest.read_bytes()
        validation: dict[str, Any]
        if final_name.lower().endswith(".png"):
            validation = validate_png_bytes(data)
        elif raw_type == "Font":
            validation = validate_font_bytes(data)
        elif raw_type == "TextAsset":
            validation = {"ok": True, "format": "textasset", "error": None}
        else:
            validation = {"ok": True, "format": raw_type, "error": None}
        rec = {
            "name": logical_name,
            "type": raw_type,
            "output_path": str(dest.relative_to(out_dir)).replace("\\", "/"),
            "filename": final_name,
            "bytes": len(data),
            "sha256": sha256_bytes(data),
            "readable": validation.get("ok", False),
            "validation": validation,
        }
        if base_item:
            rec.update(
                {
                    "group": base_item["group"],
                    "group_zh": GROUP_ZH[base_item["group"]],
                    "confidence": base_item["confidence"],
                    "confidence_zh": CONF_ZH[base_item["confidence"]],
                    "category": base_item["category"],
                    "category_zh": CATEGORY_ZH.get(base_item["category"], base_item["category"]),
                    "rule_id": base_item.get("rule_id"),
                    "reason": base_item.get("reason"),
                    "catalog_type": base_item["type"],
                    "in_source_manifest": (base_item["type"] == raw_type and not extra),
                    "selection_kind": "catalog_item" if (base_item["type"] == raw_type and not extra) else "sibling_type_extra",
                }
            )
        else:
            rec.update(
                {
                    "group": "unmapped",
                    "group_zh": "未映射",
                    "confidence": "unknown",
                    "confidence_zh": "未知",
                    "category": "other",
                    "category_zh": "其他 UI 元素",
                    "rule_id": None,
                    "reason": None,
                    "catalog_type": None,
                    "in_source_manifest": False,
                    "selection_kind": "unmapped",
                }
            )
        return rec

    # 已匹配条目
    for it in selected:
        key = (it["type"], it["name"])
        if key in matched_items:
            rec = finalize_record(matched_items[key], it, extra=False)
            rec["source_block"] = choose_block(it, blocks_dir)
            rec["catalog_source_blocks"] = it.get("source_blocks", [])
            records.append(rec)
        else:
            missing_items.append(
                {
                    "name": it["name"],
                    "type": it["type"],
                    "group": it["group"],
                    "confidence": it["confidence"],
                    "category": it["category"],
                    "rule_id": it.get("rule_id"),
                    "source_block": choose_block(it, blocks_dir),
                    "catalog_source_blocks": it.get("source_blocks", []),
                }
            )
    # 姐妹类型额外输出
    for o in extra_outputs:
        sib = o["sibling_item"]
        rec = finalize_record(o, sib, extra=True)
        rec["source_block"] = choose_block(sib, blocks_dir)
        rec["catalog_source_blocks"] = sib.get("source_blocks", [])
        rec["note"] = f"姐妹类型附加导出：清单中同名条目类型为 {sib['type']}，本次同时导出了 {o['raw_type']}。"
        records.append(rec)
    # 完全未映射输出（理论上不应有）
    for o in unmapped_outputs:
        rec = finalize_record(o, None, extra=False)
        rec["source_block"] = None
        rec["catalog_source_blocks"] = []
        records.append(rec)

    # 对首轮缺失条目做隔离重试（处理大小写文件冲突、首尾空白名称等；字体若不可转换会在此确认）
    still_missing: list[dict[str, Any]] = []
    retry_logs: list[dict[str, Any]] = []
    for midx, mit in enumerate(missing_items, start=1):
        retry_raw = out_dir / f"_retry_{run_id}_{midx:02d}"
        retry_raw.mkdir(parents=True, exist_ok=True)
        src_block = mit.get("source_block")
        if not src_block or not (blocks_dir / src_block).is_file():
            shutil.rmtree(retry_raw, ignore_errors=True)
            mit["missing_reason"] = "source_block_not_found"
            still_missing.append(mit)
            continue
        pattern = build_pattern([mit["name"]])
        log_path = logs_dir / f"retry_{midx:02d}.log"
        cmd = [
            str(cli),
            str(blocks_dir / src_block),
            str(retry_raw),
            "--game",
            "ZZZ",
            "--map_op",
            "CABMap,Load",
            "--map_name",
            "zzz_assets",
            "--types",
            mit["type"],
            "--names",
            pattern,
            "--export_type",
            "Convert",
            "--group_assets",
            "ByType",
            "--logger_flags",
            "Info",
        ]
        with log_path.open("w", encoding="utf-8", errors="replace") as logf:
            proc = subprocess.run(cmd, cwd=str(workdir), stdout=logf, stderr=subprocess.STDOUT)
        log_text = log_path.read_text(encoding="utf-8", errors="replace")
        found_file = None
        if retry_raw.exists():
            tdir = retry_raw / mit["type"]
            if tdir.is_dir():
                for p in sorted(tdir.iterdir()):
                    if not p.is_file():
                        continue
                    nm = p.name
                    if mit["type"] in ("Sprite", "Texture2D"):
                        ln = nm[:-4] if nm.endswith(".png") else os.path.splitext(nm)[0]
                    elif mit["type"] == "TextAsset":
                        ln = nm[:-4] if nm.endswith(".txt") else nm
                    else:
                        ln = os.path.splitext(nm)[0]
                    if ln.strip() == mit["name"]:
                        found_file = {"raw_type": mit["type"], "raw_path": p, "filename": nm, "logical_name": ln.strip()}
                        break
        if found_file:
            rec = finalize_record(found_file, mit, extra=False)
            rec["source_block"] = src_block
            rec["catalog_source_blocks"] = mit.get("catalog_source_blocks", [])
            rec["note"] = "首轮缺失，经隔离重试成功导出（处理名称首尾空白/Windows 大小写文件名冲突等）。"
            records.append(rec)
            retry_logs.append({"name": mit["name"], "type": mit["type"], "status": "recovered", "log": str(log_path.relative_to(out_dir)).replace("\\", "/")})
        else:
            # 次级回退：逐个源块使用 --map_op None 单块导出，避免 Windows 大小写同名冲突或依赖块中重复对象抢先导出
            recovered = False
            nomap_log = logs_dir / f"retry_{midx:02d}_nomap.log"
            for alt_block in mit.get("catalog_source_blocks", []):
                if not (blocks_dir / alt_block).is_file():
                    continue
                retry_raw2 = out_dir / f"_retry2_{run_id}_{midx:02d}"
                retry_raw2.mkdir(parents=True, exist_ok=True)
                cmd2 = [
                    str(cli),
                    str(blocks_dir / alt_block),
                    str(retry_raw2),
                    "--game",
                    "ZZZ",
                    "--map_op",
                    "None",
                    "--types",
                    mit["type"],
                    "--names",
                    pattern,
                    "--export_type",
                    "Convert",
                    "--group_assets",
                    "ByType",
                    "--logger_flags",
                    "Info",
                ]
                with nomap_log.open("w", encoding="utf-8", errors="replace") as logf:
                    subprocess.run(cmd2, cwd=str(workdir), stdout=logf, stderr=subprocess.STDOUT)
                found2 = None
                tdir2 = retry_raw2 / mit["type"]
                if tdir2.is_dir():
                    for p in sorted(tdir2.iterdir()):
                        if not p.is_file():
                            continue
                        nm = p.name
                        if mit["type"] in ("Sprite", "Texture2D"):
                            ln = nm[:-4] if nm.endswith(".png") else os.path.splitext(nm)[0]
                        elif mit["type"] == "TextAsset":
                            ln = nm[:-4] if nm.endswith(".txt") else nm
                        else:
                            ln = os.path.splitext(nm)[0]
                        if ln.strip() == mit["name"]:
                            found2 = {"raw_type": mit["type"], "raw_path": p, "filename": nm, "logical_name": ln.strip()}
                            break
                if found2:
                    rec = finalize_record(found2, mit, extra=False)
                    rec["source_block"] = alt_block
                    rec["catalog_source_blocks"] = mit.get("catalog_source_blocks", [])
                    rec["note"] = "首轮缺失；经 --map_op None 单块回退重试成功导出（规避 Windows 大小写文件名冲突）。"
                    records.append(rec)
                    retry_logs.append({"name": mit["name"], "type": mit["type"], "status": "recovered_nomap", "source_block": alt_block, "log": str(nomap_log.relative_to(out_dir)).replace("\\", "/")})
                    recovered = True
                    shutil.rmtree(retry_raw2, ignore_errors=True)
                    break
                shutil.rmtree(retry_raw2, ignore_errors=True)
            if not recovered:
                reason = "not_extractable_by_anime_studio"
                if "files already exist" in log_text and "not extractable" not in log_text:
                    reason = "output_already_exists_or_skipped"
                elif "Nothing exported" not in log_text and "Exporting " in log_text:
                    reason = "export_attempt_failed"
                mit["missing_reason"] = reason
                mit["log"] = str(log_path.relative_to(out_dir)).replace("\\", "/")
                retry_logs.append({"name": mit["name"], "type": mit["type"], "status": "missing", "reason": reason, "log": mit["log"]})
                still_missing.append(mit)
        shutil.rmtree(retry_raw, ignore_errors=True)
    missing_items = still_missing

    # 排序与 ID
    group_rank = {g: i for i, g in enumerate(GROUP_ORDER + ["unmapped"])}
    records.sort(key=lambda r: (group_rank.get(r["group"], 99), r["confidence"], r["type"], r["name"]))
    for idx, r in enumerate(records, start=1):
        r["id"] = f"ASSET-{idx:05d}"

    spine_bundles = build_spine_bundles(out_dir, extracted_dir, records)

    # 统计
    by_group = collections.Counter(r["group"] for r in records)
    by_group_type = collections.Counter((r["group"], r["type"]) for r in records)
    by_group_conf = collections.Counter((r["group"], r["confidence"]) for r in records)
    by_category = collections.Counter(r["category"] for r in records)
    readable_fail = [r for r in records if not r["readable"]]
    total_bytes = sum(r["bytes"] for r in records)
    extras = sum(1 for r in records if r["selection_kind"] == "sibling_type_extra")

    summary = {
        "scope": args.scope,
        "run_id": run_id,
        "elapsed_seconds": round(time.time() - started, 2),
        "selected_items": len(selected),
        "extracted_files": len(records),
        "extracted_catalog_items": sum(1 for r in records if r["selection_kind"] == "catalog_item"),
        "extracted_sibling_extras": extras,
        "missing_items": len(missing_items),
        "unmapped_outputs": len(unmapped_outputs),
        "readable_fail_count": len(readable_fail),
        "total_bytes": total_bytes,
        "unique_blocks_copied": len({b for bb in batches for b in bb["blocks"]}),
        "batches": len(batches),
        "by_group": {g: by_group.get(g, 0) for g in GROUP_ORDER},
        "by_group_and_type": {f"{g}|{t}": c for (g, t), c in sorted(by_group_type.items(), key=lambda kv: (group_rank.get(kv[0][0], 99), kv[0][1]))},
        "by_group_and_confidence": {f"{g}|{c}": n for (g, c), n in sorted(by_group_conf.items(), key=lambda kv: (group_rank.get(kv[0][0], 99), kv[0][1]))},
        "by_category": dict(sorted(by_category.items(), key=lambda kv: (-kv[1], kv[0]))),
        "missing_by_type": dict(sorted(collections.Counter(m["type"] for m in missing_items).items())),
        "missing_by_group": dict(sorted(collections.Counter(m["group"] for m in missing_items).items())),
        "spine_bundles": len(spine_bundles),
        "spine_bundles_complete": sum(1 for b in spine_bundles if b["complete"]),
        "spine_bundles_incomplete": [b["spine_name"] for b in spine_bundles if not b["complete"]],
    }

    manifest = {
        "schema": "ZZZ-UI-Extracted-Assets-1.0",
        "generated_by": "extract_ui_assets.py",
        "tooling": {
            "anime_studio_cli": str(cli),
            "anime_studio_cli_sha256": sha256_bytes(cli.read_bytes()) if cli.is_file() else None,
            "anime_studio_core_dll": str(workdir / "AnimeStudio-DepFix" / "AnimeStudio.dll"),
            "cab_map": str(workdir / "Maps" / "zzz_assets.bin"),
            "cab_map_bytes": (workdir / "Maps" / "zzz_assets.bin").stat().st_size if (workdir / "Maps" / "zzz_assets.bin").is_file() else None,
            "rea_evidence_dir": "rea_evidence/",
            "cli_options": "--game ZZZ --map_op CABMap,Load --map_name zzz_assets --export_type Convert --group_assets ByType",
            "note_zh": "使用工作区私有修补副本（AnimeStudio.CLI.dll SHA-256 20dad188...）在 --map_op CABMap,Load 时加载现成 CABMap 并启用依赖解析；REA 证据见 rea_evidence/。",
        },
        "source_manifest": {
            "path": str(source_manifest_path),
            "schema": source_manifest.get("schema"),
            "sha256": sha256_bytes(source_manifest_path.read_bytes()),
        },
        "game_blocks_dir": str(blocks_dir),
        "out_dir": str(out_dir),
        "summary": summary,
        "selection_scope_definition": {
            "core_high": "三屏+共用组件高可信视觉条目（Sprite/Texture2D/Font）。",
            "non_activity_visual": "非活动组（街区 HUD/Esc 主菜单/共用组件）全部视觉候选 + 活动组高可信视觉候选（Sprite/Texture2D/Font/TextAsset）。",
            "all_visual": "全部三屏+共用组件视觉候选（Sprite/Texture2D/Font/TextAsset，含待确认活动主题/玩法 UI 与 UI Spine）。",
        },
        "batch_logs": log_records,
        "retry_logs": retry_logs,
        "spine_bundles": spine_bundles,
        "files": records,
        "missing": missing_items,
    }

    (out_dir / "extraction_manifest.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    (out_dir / "extraction_summary.json").write_text(json.dumps(summary, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    (out_dir / "spine_bundles.json").write_text(json.dumps(spine_bundles, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    csv_fields = [
        "id",
        "group",
        "group_zh",
        "confidence",
        "confidence_zh",
        "category",
        "category_zh",
        "name",
        "type",
        "selection_kind",
        "output_path",
        "bytes",
        "readable",
        "width",
        "height",
        "mode",
        "sha256",
        "source_block",
        "rule_id",
    ]
    with (out_dir / "extraction_manifest.csv").open("w", encoding="utf-8-sig", newline="") as f:
        w = csv.DictWriter(f, fieldnames=csv_fields, lineterminator="\n")
        w.writeheader()
        for r in records:
            v = r.get("validation", {})
            w.writerow(
                {
                    "id": r["id"],
                    "group": r["group"],
                    "group_zh": r["group_zh"],
                    "confidence": r["confidence"],
                    "confidence_zh": r["confidence_zh"],
                    "category": r["category"],
                    "category_zh": r["category_zh"],
                    "name": r["name"],
                    "type": r["type"],
                    "selection_kind": r["selection_kind"],
                    "output_path": r["output_path"],
                    "bytes": r["bytes"],
                    "readable": "true" if r["readable"] else "false",
                    "width": v.get("width", ""),
                    "height": v.get("height", ""),
                    "mode": v.get("mode", ""),
                    "sha256": r["sha256"],
                    "source_block": r.get("source_block") or "",
                    "rule_id": r.get("rule_id") or "",
                }
            )

    # 清理临时目录
    shutil.rmtree(raw_dir, ignore_errors=True)
    if not args.keep_staging:
        shutil.rmtree(staging_root, ignore_errors=True)
    else:
        for p in staging_root.glob("batch_*"):
            pass

    write_gallery(out_dir, records, spine_bundles)

    print(json.dumps(summary, ensure_ascii=False, indent=2))
    if readable_fail:
        print(f"[WARN] {len(readable_fail)} extracted files failed readability check", file=sys.stderr)
    if missing_items:
        print(f"[WARN] {len(missing_items)} selected items were not found in exported output", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
