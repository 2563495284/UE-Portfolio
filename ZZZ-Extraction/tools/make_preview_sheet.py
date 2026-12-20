#!/usr/bin/env python3
"""Create a contact sheet of the primary body diffuse maps from the eight packs."""

from __future__ import annotations

import json
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(r"D:\UE-Portfolio\ZZZ-Extraction")
MANIFEST = json.loads((ROOT / "manifest.json").read_text(encoding="utf-8"))
PREVIEWS = ROOT / "previews"
PREVIEWS.mkdir(exist_ok=True)

PRIMARY = {
    "Miyabi": "Unagi_Body_Map1_D.png",
    "Yuzuha": "Yuzuha_Body_Map1_D.png",
    "YiXuan": "YiXuan_Body_Map2_D.png",
    "Ellen": "Ellen_Body_Map1_D.png",
    "Anby": "Anbi_Body_D.png",
    "ZhuYuan": "ZhuYuan_Body_Map1_D.png",
    "JaneDoe": "JaneDoe_Body_Map1_D.png",
    "Burnice": "Burnice_Body_Map1_D.png",
}

W, H = 1660, 1030
canvas = Image.new("RGB", (W, H), "#11151d")
d = ImageDraw.Draw(canvas)
font_path = r"C:\Windows\Fonts\msyh.ttc"
bold_path = r"C:\Windows\Fonts\msyhbd.ttc"
title = ImageFont.truetype(bold_path, 34)
sub = ImageFont.truetype(font_path, 18)
label = ImageFont.truetype(bold_path, 22)
small = ImageFont.truetype(font_path, 16)

d.text((34, 22), "绝区零 3.4.0  ·  角色资源包", font=title, fill="#f5f0ff")
d.text((36, 73), "8 个可导入的角色包   /   68 个角色网格   /   166 张 PNG 贴图   /   FBX + OBJ + 完整资源索引",
       font=sub, fill="#aab5c8")

tile = 376
x0, y0 = 34, 122
gapx, gapy = 12, 24
for i, rec in enumerate(MANIFEST["characters"]):
    col, row = i % 4, i // 4
    x = x0 + col * (tile + gapx)
    y = y0 + row * (tile + gapy + 66)
    d.rounded_rectangle((x - 1, y - 1, x + tile + 1, y + tile + 1), radius=8, fill="#283143")
    p = ROOT / "Exports" / "Characters" / rec["key"] / "Animator" / PRIMARY[rec["key"]]
    with Image.open(p) as im:
        im = im.convert("RGB").resize((tile, tile), Image.Resampling.LANCZOS)
        canvas.paste(im, (x, y))
    d.text((x + 3, y + tile + 8), f"{rec['key']}  ·  {rec['name_zh']}", font=label, fill="#f2f4f8")
    d.text((x + 3, y + tile + 38), f"{rec['conversion']['meshes']} meshes   {rec['png_count']} PNG textures   {rec['fbx']['bytes']/1048576:.1f} MB FBX",
           font=small, fill="#91a1bb")

out = PREVIEWS / "Character_Albedo_Sheet.png"
canvas.save(out, optimize=True)
print(out, out.stat().st_size)
