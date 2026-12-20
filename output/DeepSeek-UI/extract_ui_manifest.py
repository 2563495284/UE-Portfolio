#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
DeepSeek-UI: 绝区零三屏 UI 素材筛选与索引清单生成脚本
======================================================

范围（只读）:
  D:\\UE-Portfolio\\ZZZ-Extraction
    - Exports/                  现有导出物（实际只包含 8 位角色的贴图/FBX/OBJ）
    - previews/                 角色贴图预览拼图
    - Catalog/catalog_relevant.jsonl.gz   现成 Catalog 索引（663,924 条非 MonoBehaviour 记录）
    - manifest.json             素材包自带清单（用于交叉校验）
    - Catalog/asset_inventory_summary.json 全量索引统计

输出（只写 --out-dir）:
  - ui_manifest.json            机器可读清单（三屏 + 共用组件；高可信 / 待确认）
  - ui_manifest.csv             精简表格（UTF-8 with BOM，便于表格软件打开）
  - validation_report.json      现有导出物与预览的尺寸 / 可读性 / 误匹配检查报告

重要原则:
  1. Catalog 索引条目只是“索引记录”，不是已导出文件；manifest 中所有条目的
     exported 字段恒为 false，exported_path 恒为 null。
  2. 不读取/不处理游戏安装目录、.blk 块、受保护内容或加密容器；不运行解包器；
     不下载外部素材；不修改 Portfolio 工程、原始素材或其他文档；不提交 Git。
  3. 仅使用 Python 标准库；可用任意 Python 3.10+（本机可用 Blender 5.2 自带 Python）。

典型运行:
  "D:\\Blender Foundation\\Blender 5.2\\5.2\\python\\bin\\python.exe" ^
      "D:\\UE-Portfolio\\output\\DeepSeek-UI\\extract_ui_manifest.py"
"""

from __future__ import annotations

import argparse
import collections
import csv
import gzip
import hashlib
import json
import math
import os
import re
import struct
import sys
import zlib
from pathlib import Path
from typing import Any

SCHEMA = "DeepSeek-UI-Manifest-1.0"
SCRIPT_VERSION = "1.0.0"
DEFAULT_PACKAGE_ROOT = Path(r"D:\UE-Portfolio\ZZZ-Extraction")
DEFAULT_OUT_DIR = Path(r"D:\UE-Portfolio\output\DeepSeek-UI")

GROUP_ORDER = [
    "street_hud",
    "esc_main_menu",
    "activity_overview_detail",
    "shared_components",
]

GROUP_ZH = {
    "street_hud": "街区 HUD",
    "esc_main_menu": "Esc 主菜单",
    "activity_overview_detail": "活动总览与详情",
    "shared_components": "共用组件",
}

GROUP_DEFINITION_ZH = {
    "street_hud": "角色处于街区（MainCity / 六分街等可探索主城）时叠加在场景上的常驻 HUD：侧栏/快捷入口、任务与奖励提示、时间与交互提示、聊天/角色切换/拍照等界面层。",
    "esc_main_menu": "按 Esc（或菜单按钮）打开的主菜单覆盖层：分页切换、角色切换、通用菜单选项与侧栏导航。注意索引中没有直接以 MainMenu/EscMenu 命名的条目。",
    "activity_overview_detail": "活动入口总览（Banner/排期/活动列表/活动卡片）与活动详情页（通用活动页模板、奖励、页签）相关 UI。具体活动主题/玩法的独立界面归入待确认。",
    "shared_components": "跨界面复用的通用 UI 组件：通用按钮控制器、通用动效、通用弹窗/底板、通用图集、UI 字体与 UI Spine 立绘资源。",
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

CATEGORY_ORDER = list(CATEGORY_ZH.keys())

CONFIDENCE_ZH = {"high": "高可信", "to_confirm": "待确认"}

UI_TYPES = ("Sprite", "Texture2D", "TextAsset", "Animator", "AnimationClip", "Material", "Font")

# 预筛选：只有名称命中这些子串（或 Font / sactx 类型）的记录才进入细分类。
# 目的：663,924 行索引可在数秒内扫完，同时保证候选不被关键词漏掉。
PRECHECK_TOKENS = (
    "maincity",
    "sidebar",
    "urbanmap",
    "rolehud",
    "interact",
    "menu",
    "activity",
    "event",
    "poster",
    "banner",
    "general",
    "genetal",
    "uispine",
    "uispin",
    "hud",
    "esc",
    "pause",
    "main_page",
    "mainpage",
)
PRECHECK_RE = re.compile("|".join(re.escape(t) for t in PRECHECK_TOKENS), re.I)

# ---------------------------------------------------------------------------
# 排除规则（误匹配 / 非 UI / 超出三屏范围）
# ---------------------------------------------------------------------------
RE_POSTER_PROP = re.compile(
    r"Prop_Poster|Decal_Poster|Roscaelifer_Seq_Poster|MainStreet_Poster|InLevel_Poster|PosterScreen|"
    r"(^|_)posterminal(Big|Small)?$|^poster0[234]$",
    re.I,
)
RE_WORLD_3D = re.compile(
    r"(_|^)(Object|Prop|Porp|Building|Decal|Booth|Environment|Furniture)(_|$)|"
    r"_Object_|_Prop_|_Building_|MainCityStreet|GalGame|Galgame|Map3D|HeightMap|"
    r"MainCity_Building|MainCity_Prop|ActivityOB\d+|Cinema_Object|QuestChapter|QuestS2|"
    r"Device_Prop|MainPage_Prop|MainPage_Building|Roscaelifer_Prop|OuterRing_Prop|FortuneSquare_Object|"
    r"Common_Object_MainCity|SkyScraper_Decal|ConstructionSite_|Loading_MainCityStreet|"
    r"MainCity_?(Ground|Wall|Floor|Ceiling|Interior|Vehicle|Bridge|Stairs?|Roof|Door|Fence|Curtain|Carpet|Tile|"
    r"Concrete|Brick|MachineScreen|PhoneScreen|PadScreen|ComputerScreen|Studio|Subway|Aircraft|Roar|Newsstand|"
    r"ArcadeShop|BedRoom|CoffeeShop|MonitorWall|Elevated|Drainage|Road|RedTile|WhiteTile|Dream_Ground)|"
    r"_(Ground|Wall|Floor|Ceiling|Interior|Vehicle|Bridge|Stairs?|Roof|Door|Fence|Curtain|Carpet|Concrete|Brick|"
    r"MonitorWall)_",
    re.I,
)
RE_WORLD_ANIM = re.compile(
    r"_Object_|^ActivityObject|^MainCity_Prop|^MainCity_Building|_Prop_|_Building_|"
    r"_Transform( \(\d+\))?$|_Idle$|^Cs_|^Spot |^Point Light|^Sopt",
    re.I,
)
RE_PBR_SUFFIX = re.compile(r"_(D|M|N|A)$", re.I)
RE_PBR_CONTEXT = re.compile(r"MainCity|Activity|Event|Poster|Booth|Device_|Prop_|Object_|Building|Decal", re.I)
RE_TV_EVENT = re.compile(
    r"^EventIcon|^EventState|^EventEState|^EventVideo|^IconEvent|^EventData|^TV_Event|^Event_|IconEventOption_Packer"
)
RE_CALLINGCARD = re.compile(r"Callingcard|^ImgCard", re.I)
RE_OTHER_MENU = re.compile(
    r"^(Menu|MenuBG\d*|Menu_Bg\d*|MenuStick_.*|MenuTV_.*|McDonaldMenuBg|.*McDonaldMenu.*|"
    r"TriDiceOracleMenu.*|ArcadeMenu.*|ErcadeMenu.*)$"
)
RE_TUTORIAL = re.compile(r"^Tutorial_|TutorialActivity")
RE_PHOTO_LUT = re.compile(r"^MainCityPhoto_LUT")
RE_BATTLEPASS_SIDEBAR = re.compile(r"^(BPSidebar|BPSideBar|SideBarBattlePass|SidebarBattlePass)", re.I)
RE_COMBAT_HUD = re.compile(
    r"^(InLevel|Inlevel)(?!Pause|pause)|^InLevel(?=.*Hud)|^Inlevel.*Hud|^MonsterHud|^InLevelMonster|^IconMonsterHud|"
    r"^SkillBtn|^IconSkillBtn|^PinballInHud|^BallGameHud|^HSR_Hud|^SummerTideHud|^IconBuff_CombatPause|"
    r"^SkillBtnCombatPause|^Device_Vehicle_Car_11_HUD|^SHUdARK$",
    re.I,
)
RE_CHARACTER_ANIM = re.compile(
    r"^Avatar_|^NPC_|^Monster_|^Eff_|_Ani_|^Follower_|^Cs_|^TL_|^SC_|^SeparateMesh|^Man\d|^Woman|^Male|^Female",
    re.I,
)
RE_UI_SPINE = re.compile(r"^UI[Ss]pine")
RE_UI_TEXTASSET_SPINE = re.compile(r"^UI[Ss]pine|(Activity.*\.(atlas|skel)$)|(.*Spine.*\.(atlas|skel)$)", re.I)
RE_UI_MATERIAL = re.compile(
    r"^(UI_|UISpine|UIspine|General|Genetal|Activity|MainCity|SideBar|Sidebar|Menu|Icon|Btn|Hud|"
    r"Panel|Font|Text|Bg|Window|Popup|Dialog|Effect|Glow|Light|Mask|Reward)",
    re.I,
)

# 3D 场景/角色/非目标系统（在预筛选候选中出现的误匹配）
RE_OUT_OF_SCOPE = re.compile(
    r"^(UI_face_|UI_Snake|UIPainting_BrushTex|UIMatchGameTrail$|Device_|NPC_|Monster_|Avatar_|MAT_|Cs_|CS_)"
)
RE_SCENE_ANIMATOR = re.compile(r"^(Eff_|TL_|Sopt|Spot |Point Light|MainCity_Prop|MainCity_Building|ActivityObject|Activity.*Object)")
RE_3D_OTHER = re.compile(r"^(GalGame|Galgame)|_(Obj|Mesh)$|ObjFallback", re.I)

# ---------------------------------------------------------------------------
# 三屏 / 共用组件规则
# ---------------------------------------------------------------------------
# 街区 HUD 高可信（名称同时含 MainCity 与 HUD 语义）
STREET_HIGH_RULES: list[tuple[str, re.Pattern[str], str]] = [
    ("STREET-HUD-INTERACT", re.compile(r"^MainCityInteract"), "MainCityInteract_* 明确为街区交互提示（底板/遮罩/文字/图标）。"),
    ("STREET-HUD-SIDEBAR", re.compile(r"^MainCitySidebar"), "MainCitySidebar* 为街区侧栏/挂件/活动挂件 HUD 组件。"),
    (
        "STREET-HUD-MISSIONTIPS",
        re.compile(r"^MainCity(MissionTips|PageMissionTips|RewardTips)"),
        "MainCityMissionTips*/RewardTips* 为街区任务与奖励提示 HUD 动效或材质。",
    ),
    ("STREET-HUD-TIME", re.compile(r"^MainCity(TimePanel|MenuTime|MenuInteracting)"), "MainCity 时间/交互日期提示 HUD。"),
    (
        "STREET-HUD-MENU",
        re.compile(r"^MainCityMenu(?!s)"),
        "MainCityMenu*（单数）为街区 HUD 菜单/按钮/活动入口动效；复数 MainCityMenus* 另归 Esc 主菜单。",
    ),
    (
        "STREET-HUD-CONTROL",
        re.compile(r"^MainCity(Control|MiniMenu|CameraControlSettingBtn|PhotoSettingPanel)"),
        "MainCity 控制底板、迷你菜单、相机设置与拍照面板 HUD。",
    ),
    (
        "STREET-HUD-MAINCITY-OTHER",
        re.compile(
            r"^MainCity(ChatPanel|ReturnBtn|MessageBtn|SwitchRole|ChangeRoleListRow|SkipBtn|Btn|Activity|RevivalEFIcon|"
            r"Icon|BPIcon|Icon\d|Message)"
        ),
        "MainCity* 前缀且语义为 HUD 控件/提示/按钮（已排除 3D 场景与建筑贴图）。",
    ),
    ("STREET-HUD-CONTROL-BG", re.compile(r"^MainCityControlBG$"), "MainCityControlBG 为街区 HUD 控制底板。"),
    ("STREET-HUD-CHANGE-ICON", re.compile(r"^IconMainCityChange$"), "IconMainCityChange 为街区切换/互动图标。"),
    (
        "STREET-HUD-SWITCHROLE-ATLAS",
        re.compile(r"^sactx-.*-MainCitySwitchRole_Packer"),
        "MainCitySwitchRole_Packer 为街区切换角色对话框图集贴图。",
    ),
]

# Esc 主菜单高可信（仅有 MainCityMenus* 系列命名较明确）
MENU_HIGH_RULE = re.compile(r"(^|-)MainCityMenus")

# 活动总览与详情 高可信
ACTIVITY_HIGH_RULES: list[tuple[str, re.Pattern[str], str]] = [
    ("ACT-HIGH-BANNER", re.compile(r"^Activity[A-Za-z0-9_.]*Banner"), "Activity*Banner* 为活动横幅/海报美术，属于活动总览/详情展示层。"),
    ("ACT-HIGH-GENERALIMG", re.compile(r"^ActivityGeneralImg"), "ActivityGeneralImg* 为活动通用内容图/插画，服务于活动总览/详情展示。"),
    ("ACT-HIGH-GENERALBTN", re.compile(r"^ActivityGeneralBtn"), "ActivityGeneralBtn* 为活动通用按钮底板。"),
    ("ACT-HIGH-TABBg", re.compile(r"^ActivityTabBg"), "ActivityTabBg* 为活动总览/详情页签底板。"),
    ("ACT-HIGH-ICON", re.compile(r"^ActivityIcon|^IconActivity"), "ActivityIcon*/IconActivity* 为活动入口或页签图标。"),
    (
        "ACT-HIGH-SCHEDULE",
        re.compile(r"^ActivitySchedule|^sactx-.*-ActivitySchedule_Packer"),
        "ActivitySchedule* 为活动排期/总览页面与图集。",
    ),
    (
        "ACT-HIGH-SERIES",
        re.compile(r"^ActivitySeries|^sactx-.*-ActivitySeries_Packer"),
        "ActivitySeries* 为活动系列卡片/列表底板与图集。",
    ),
    (
        "ACT-HIGH-NORMALPAGE",
        re.compile(r"^ActivityNormal(Content|Page|RewardList)"),
        "ActivityNormal* 为通用活动详情页模板的显隐/奖励列表动效。",
    ),
    (
        "ACT-HIGH-REWARD",
        re.compile(
            r"^(ActivityRewardDialog|ActivityRewardBg|ActivityRewardNoprogress|ActivityRewardTabButton|"
            r"ActivityNewReward|ActivityCalendarBtn|ActivityBtn$)"
        ),
        "活动奖励弹窗/底板/奖励页签按钮/日历按钮，属于活动总览与详情界面。",
    ),
    ("ACT-HIGH-ATLAS", re.compile(r"^sactx-.*-Activity_Packer"), "通用 Activity_Packer 图集贴图（活动界面公用）。"),
    ("ACT-HIGH-BG", re.compile(r"^ActivityBg01$"), "ActivityBg01 为活动通用背景底板。"),
]

# 街区 HUD 待确认
STREET_TC_RULES: list[tuple[str, re.Pattern[str], str]] = [
    ("STREET-TC-URBANMAP", re.compile(r"^UrbanMap|UrbanMapHUD"), "UrbanMap* 为城市地图界面 HUD；可由街区打开，但不等同于街区 HUD 主体，需确认纳入范围。"),
    ("STREET-TC-INTERACT", re.compile(r"^IconInteract|^sactx-.*-IconInteracting_Packer"), "交互提示图标族；MainCityInteract_* 明确属于街区，IconInteract* 是否仅用于街区待确认。"),
    ("STREET-TC-ROLEHUD", re.compile(r"^sactx-.*-RoleHUD"), "RoleHUD 角色状态 HUD 图集；可能属于街区常驻 HUD 或局内战斗 HUD，待确认。"),
    ("STREET-TC-MAINCITY-MISC", re.compile(r"^MainCity(?!Menus)[A-Za-z0-9_]"), "MainCity 前缀但非 HUD 主体（小游戏/拍照图集、场景标签、活动道具图标等），归属待确认。"),
    ("STREET-TC-BOTTLE", re.compile(r"^3\.1_MainCity_BottleIcon"), "3.1 活动道具瓶图标，可能显示在街区 HUD 活动入口或活动页面，待确认。"),
]

# Esc 主菜单 待确认
MENU_TC_RULES: list[tuple[str, re.Pattern[str], str]] = [
    ("MENU-TC-SIDEBAR", re.compile(r"^Side[Bb]ar"), "SideBar* 导航侧栏（背包/装备/小队/商城/档案等图标与底板）高度疑似主菜单侧栏，但同块混有拍照/小游戏组件，待确认。"),
    ("MENU-TC-ICONMENU", re.compile(r"^IconMenu"), "IconMenu* 菜单图标；名称泛化，可能是主菜单按钮或通用菜单图标，待确认。"),
    ("MENU-TC-MENUPANEL", re.compile(r"^MenuPanel(Icon|Btn)|^MenuIcon$"), "MenuPanel*/MenuIcon 菜单面板按钮与图标；名称泛化，所属菜单待确认。"),
    ("MENU-TC-INLEVELPAUSE", re.compile(r"^In[Ll]evelPause|^In[Ll]evelMenuPanelBtn"), "InLevelPause* 为局内暂停/设置对话框动效，可能复用于 Esc 暂停页，但是否等于街区 Esc 主菜单待确认。"),
    ("MENU-TC-MENUATLAS", re.compile(r"^sactx-.*-IconMenusOption_Packer"), "IconMenusOption_Packer 菜单选项图标图集，归属主菜单/通用菜单待确认。"),
    ("MENU-TC-PAUSEBTN", re.compile(r"^PauseBtn$|^Btn_Pause$|^IconPauseBtn|^sactx-.*-Pause"), "暂停按钮/图标；可能属于局内暂停或 Esc 暂停界面，待确认。"),
]

# 活动总览与详情 待确认（活动相关但无法证明属于总览/详情，或属于具体活动主题/玩法页）
ACTIVITY_TC_RE = re.compile(
    r"Activity|SummerEvent|ScaryNightEvent|BangbooMicroWebEvent|GroceryActivity|FoodQteActivity|"
    r"PulchraActivity|WinterPageActivity|LogoAniImgEvent|Main_Activity|NewsFirstPageImg_Activity|"
    r"^IconTabEvent$|^EventInfoTagBg$|^EventBg\d*$|^Event$|^Event0\d|^Event01_Pic$|OverlordFeastActivity",
    re.I,
)

# 共用组件（高可信 / 待确认）
RE_GENERAL_KIT = re.compile(r"^(General|Genetal)")
RE_GENERIC_BTN = re.compile(
    r"^(General|InLevel|Inlevel|Genetal|MainCity)?"
    r"(Back|Close|CloseX|OK|Cancel|Confirm|Info|Tab|Main|Menu|MenuPanel|Pause|Skip|Next|Previous|Prev|Go|Exit|EXIT|"
    r"Return|Use|Buy|Add|Reduce|Minus|Max|Switch|Select|Setting|More|Save|Share|Refresh|Start|Finish|Reward|Gain|"
    r"Detail|Check|Apply|Reset|Edit|Open|Send|Lock|Unlock|Upgrade|Sort|Filter|Ahead|Play|GotoTaskPanel|"
    r"GotoCollectPanel|GotoMainPanel|GoToMainPanel)Btn\d*$"
)
SHARED_ATLAS_HIGH = re.compile(
    r"^sactx-.*-(General_Packer|GeneralBtnIcon_Packer|GeneralItemTips_Packer|BtnBg)-"
)
SHARED_ATLAS_TC = re.compile(
    r"^sactx-.*-(BuffIcon|IconGeneralBuff_Packer|FullScreen_Packer|NewHint|Timer|LevelBtn)-"
)
RE_UI_GENERIC = re.compile(r"^(UIMask|UISprite|UI_Add|UI_Desaturate|UI_ColorBtnLight|UI_Outline)")
RE_MAINPAGE_UI = re.compile(r"^MainPage|^Mainpage|^Main_Activity")  # MainPage 属于角色主页面/3D 场景，非本三屏


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


# ---------------------------------------------------------------------------
# PNG 可读性检查（纯标准库：签名 + 块 CRC + zlib 解压 + 扫描线字节数）
# ---------------------------------------------------------------------------
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
PNG_CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}
PNG_MODE = {(0, 8): "L", (2, 8): "RGB", (3, 8): "P", (4, 8): "LA", (6, 8): "RGBA", (0, 16): "L16", (2, 16): "RGB16", (4, 16): "LA16", (6, 16): "RGBA16"}


def validate_png(path: Path) -> dict[str, Any]:
    result: dict[str, Any] = {
        "file": str(path),
        "bytes": path.stat().st_size,
        "ok": False,
        "width": None,
        "height": None,
        "bit_depth": None,
        "color_type": None,
        "mode": None,
        "interlace": None,
        "chunks": [],
        "decoded_bytes": None,
        "error": None,
    }
    try:
        data = path.read_bytes()
    except OSError as exc:
        result["error"] = f"read_error: {exc}"
        return result
    if not data.startswith(PNG_SIGNATURE):
        result["error"] = "bad_png_signature"
        return result
    pos = 8
    idat = bytearray()
    seen_ihdr = False
    seen_iend = False
    seen_plte = False
    chunk_types: list[str] = []
    while pos + 8 <= len(data):
        length = struct.unpack(">I", data[pos : pos + 4])[0]
        ctype = data[pos + 4 : pos + 8]
        payload_start = pos + 8
        payload_end = payload_start + length
        crc_end = payload_end + 4
        if crc_end > len(data):
            result["error"] = f"truncated_chunk:{ctype.decode('latin-1', 'replace')}"
            return result
        payload = data[payload_start:payload_end]
        stored_crc = struct.unpack(">I", data[payload_end:crc_end])[0]
        actual_crc = zlib.crc32(ctype + payload) & 0xFFFFFFFF
        if stored_crc != actual_crc:
            result["error"] = f"crc_mismatch:{ctype.decode('latin-1', 'replace')}"
            return result
        cname = ctype.decode("latin-1", "replace")
        if cname not in ("IDAT", "IHDR"):
            chunk_types.append(cname)
        if ctype == b"IHDR":
            if length != 13:
                result["error"] = "bad_ihdr_length"
                return result
            (width, height, bit_depth, color_type, compression, filter_method, interlace) = struct.unpack(">IIBBBBB", payload)
            result.update(
                width=width,
                height=height,
                bit_depth=bit_depth,
                color_type=color_type,
                interlace=interlace,
                mode=PNG_MODE.get((color_type, bit_depth), f"ct{color_type}_bd{bit_depth}"),
            )
            if width <= 0 or height <= 0:
                result["error"] = "bad_dimensions"
                return result
            if compression != 0 or filter_method != 0 or interlace not in (0, 1):
                result["error"] = "bad_ihdr_flags"
                return result
            seen_ihdr = True
        elif ctype == b"PLTE":
            seen_plte = True
        elif ctype == b"IDAT":
            idat.extend(payload)
        elif ctype == b"IEND":
            seen_iend = True
            pos = crc_end
            break
        pos = crc_end
    result["chunks"] = chunk_types
    if not seen_ihdr:
        result["error"] = "missing_ihdr"
        return result
    if not seen_iend:
        result["error"] = "missing_iend"
        return result
    if result["color_type"] == 3 and not seen_plte:
        result["error"] = "missing_plte"
        return result
    try:
        raw = zlib.decompress(bytes(idat))
    except zlib.error as exc:
        result["error"] = f"zlib_error: {exc}"
        return result
    result["decoded_bytes"] = len(raw)
    if result["interlace"] == 0:
        channels = PNG_CHANNELS.get(result["color_type"])
        if channels is None:
            result["error"] = "unsupported_color_type"
            return result
        stride = (result["width"] * channels * result["bit_depth"] + 7) // 8
        expected = result["height"] * (stride + 1)
        if len(raw) != expected:
            result["error"] = f"decoded_size_mismatch:{len(raw)}!={expected}"
            return result
        for row in range(result["height"]):
            if raw[row * (stride + 1)] > 4:
                result["error"] = f"bad_filter_byte_row{row}"
                return result
    result["ok"] = True
    return result


def scan_exports_and_previews(package_root: Path, out_dir: Path) -> dict[str, Any]:
    exports_dir = package_root / "Exports"
    previews_dir = package_root / "previews"
    manifest_path = package_root / "manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8")) if manifest_path.exists() else {}

    # 扫描整个素材包的图片类文件，证明 UI 图片不在其它角落
    image_exts = {".png", ".jpg", ".jpeg", ".webp", ".bmp", ".tga", ".dds", ".ktx", ".ktx2", ".gif", ".psd", ".tif", ".tiff"}
    ui_name_re = re.compile(r"(ui|hud|hud_|menu|esc|pause|activity|event|poster|banner|icon|panel|sidebar|底板|海报|图标)", re.I)
    all_files = []
    image_files = []
    ext_counts = collections.Counter()
    top_counts = collections.Counter()
    top_bytes = collections.Counter()
    for dirpath, dirnames, filenames in os.walk(package_root):
        # 不进入 .git 等无关目录；这里仅只读遍历
        for fn in filenames:
            p = Path(dirpath) / fn
            try:
                st = p.stat()
            except OSError:
                continue
            rel = p.relative_to(package_root).as_posix()
            top = rel.split("/", 1)[0]
            all_files.append((rel, st.st_size))
            ext_counts[p.suffix.lower() or "<none>"] += 1
            top_counts[top] += 1
            top_bytes[top] += st.st_size
            if p.suffix.lower() in image_exts:
                image_files.append(rel)

    # 现有 Exports 文件检查
    export_files = []
    export_ext_counts = collections.Counter()
    export_ext_bytes = collections.Counter()
    if exports_dir.exists():
        for dirpath, _dirnames, filenames in os.walk(exports_dir):
            for fn in filenames:
                p = Path(dirpath) / fn
                rel = p.relative_to(package_root).as_posix()
                export_files.append((rel, p))
                export_ext_counts[p.suffix.lower()] += 1
                export_ext_bytes[p.suffix.lower()] += p.stat().st_size

    manifest_lookup: dict[str, dict[str, Any]] = {}
    for ch in manifest.get("characters", []):
        key = ch.get("key", "")
        for png in ch.get("pngs", []):
            rel = f"Exports/Characters/{key}/{png['file']}".replace("\\", "/")
            manifest_lookup[rel] = {"kind": "png", "bytes": png.get("bytes"), "width": png.get("width"), "height": png.get("height"), "mode": png.get("mode")}
        fbx = ch.get("fbx", {})
        if fbx.get("file"):
            rel = f"Exports/Characters/{key}/{fbx['file']}".replace("\\", "/")
            manifest_lookup[rel] = {"kind": "fbx", "bytes": fbx.get("bytes")}
        for obj in ch.get("obj_fallback", []):
            rel = f"Exports/Characters/{key}/{obj['file']}".replace("\\", "/")
            manifest_lookup[rel] = {
                "kind": "obj",
                "bytes": obj.get("bytes"),
                "vertices": obj.get("vertices"),
                "faces": obj.get("faces"),
            }

    png_results: list[dict[str, Any]] = []
    fbx_results: list[dict[str, Any]] = []
    obj_results: list[dict[str, Any]] = []
    other_results: list[dict[str, Any]] = []
    ui_name_hits: list[dict[str, Any]] = []
    manifest_mismatches: list[dict[str, Any]] = []

    for rel, p in sorted(export_files):
        suf = p.suffix.lower()
        size = p.stat().st_size
        base_record: dict[str, Any] = {"rel": rel, "bytes": size, "ext": suf}
        if ui_name_re.search(p.name):
            ui_name_hits.append(base_record)
        expected = manifest_lookup.get(rel)
        if expected and expected.get("bytes") is not None and expected["bytes"] != size:
            manifest_mismatches.append({"rel": rel, "field": "bytes", "manifest": expected["bytes"], "actual": size, "kind": expected.get("kind")})
        if suf == ".png":
            r = validate_png(p)
            r["rel"] = rel
            r.pop("file", None)
            r["role"] = "character_material_texture"
            r["in_manifest"] = expected is not None
            if expected:
                for field in ("width", "height", "mode"):
                    if expected.get(field) is not None and expected[field] != r.get(field):
                        manifest_mismatches.append({"rel": rel, "field": field, "manifest": expected[field], "actual": r.get(field), "kind": "png"})
            png_results.append(r)
        elif suf == ".fbx":
            with p.open("rb") as f:
                head = f.read(23)
            ok = head.startswith(b"Kaydara FBX Binary") or head.startswith(b"; FBX")
            r = {"rel": rel, "bytes": size, "ok": ok, "header": head[:23].decode("latin-1", "replace"), "role": "character_model_fbx", "in_manifest": expected is not None}
            fbx_results.append(r)
        elif suf == ".obj":
            ok = False
            err = None
            v_count = 0
            f_count = 0
            try:
                text = p.read_text(encoding="utf-8", errors="replace")
                for line in text.splitlines():
                    if line.startswith("v "):
                        v_count += 1
                    elif line.startswith("f "):
                        f_count += 1
                ok = v_count > 0 and f_count > 0
            except OSError as exc:
                err = str(exc)
            r = {
                "rel": rel,
                "bytes": size,
                "ok": ok,
                "error": err,
                "vertices": v_count,
                "faces": f_count,
                "role": "character_mesh_obj_fallback",
                "in_manifest": expected is not None,
            }
            if expected:
                for field in ("vertices", "faces"):
                    if expected.get(field) is not None and expected[field] != r.get(field):
                        manifest_mismatches.append({"rel": rel, "field": field, "manifest": expected[field], "actual": r.get(field), "kind": "obj"})
            obj_results.append(r)
        else:
            other_results.append({**base_record, "role": "other", "in_manifest": expected is not None})

    preview_results: list[dict[str, Any]] = []
    if previews_dir.exists():
        for dirpath, _dirnames, filenames in os.walk(previews_dir):
            for fn in sorted(filenames):
                p = Path(dirpath) / fn
                rel = p.relative_to(package_root).as_posix()
                suf = p.suffix.lower()
                if suf == ".png":
                    r = validate_png(p)
                    r["rel"] = rel
                    r.pop("file", None)
                    r["role"] = "character_preview_sheet"
                    r["is_ui"] = False
                    r["visual_note"] = "浏览确认：8 位角色主贴图拼图（标题“绝区零 3.4.0 · 角色资源包”），属角色材质预览，不是任何游戏 UI 界面素材。"
                    preview_results.append(r)
                else:
                    preview_results.append({"rel": rel, "bytes": p.stat().st_size, "ext": suf, "role": "other_preview"})

    def png_stats(results: list[dict[str, Any]]) -> dict[str, Any]:
        ok_list = [r for r in results if r.get("ok")]
        fails = [r for r in results if not r.get("ok")]
        dims = collections.Counter(f"{r['width']}x{r['height']}" for r in ok_list)
        modes = collections.Counter(str(r.get("mode")) for r in ok_list)
        sizes = sorted(r["bytes"] for r in results)
        median = sizes[len(sizes) // 2] if sizes else None
        return {
            "count": len(results),
            "ok_count": len(ok_list),
            "fail_count": len(fails),
            "failures": [{"rel": r.get("rel"), "error": r.get("error")} for r in fails],
            "total_bytes": sum(r["bytes"] for r in results),
            "min_bytes": sizes[0] if sizes else None,
            "max_bytes": sizes[-1] if sizes else None,
            "median_bytes": median,
            "dimension_histogram": dict(sorted(dims.items(), key=lambda kv: (-kv[1], kv[0]))),
            "mode_histogram": dict(sorted(modes.items())),
        }

    png_summary = png_stats(png_results)
    non_export_images = sorted(rel for rel in image_files if not rel.startswith("Exports/") and not rel.startswith("previews/"))
    previews_images = sorted(rel for rel in image_files if rel.startswith("previews/"))
    exports_images = sorted(rel for rel in image_files if rel.startswith("Exports/"))
    declared_totals = manifest.get("totals", {})

    report = {
        "report_schema": "DeepSeek-UI-Validation-1.0",
        "package_root": str(package_root),
        "scope_note": "只读扫描 D:\\UE-Portfolio\\ZZZ-Extraction；未访问游戏安装目录、.blk 块或加密容器。",
        "package_inventory": {
            "total_files": len(all_files),
            "total_bytes": sum(s for _, s in all_files),
            "files_by_top_level": dict(sorted(top_counts.items())),
            "bytes_by_top_level": dict(sorted(top_bytes.items())),
            "files_by_extension": dict(sorted(ext_counts.items(), key=lambda kv: (-kv[1], kv[0]))),
            "image_files_total": len(image_files),
            "image_files_under_exports": len(exports_images),
            "image_files_under_previews": len(previews_images),
            "image_files_outside_exports_and_previews": non_export_images,
        },
        "exports_review": {
            "files_scanned": len(export_files),
            "files_by_extension": dict(sorted(export_ext_counts.items())),
            "bytes_by_extension": dict(sorted(export_ext_bytes.items())),
            "total_bytes": sum(export_ext_bytes.values()),
            "ui_candidate_filename_hits": ui_name_hits,
            "ui_candidates_found": len(ui_name_hits),
            "classification": "全部为 8 位角色的材质贴图、FBX 模型与 OBJ 备用网格；未发现任何三屏 UI 图标/底板/海报等可读 UI 素材。",
            "declared_totals_from_package_manifest": declared_totals,
            "manifest_consistency": {
                "checked_png": len(png_results),
                "checked_fbx": len(fbx_results),
                "checked_obj": len(obj_results),
                "unlisted_files": sorted(r["rel"] for r in png_results + fbx_results + obj_results if not r.get("in_manifest")),
                "mismatches": manifest_mismatches,
                "declared_vs_actual": {
                    "png": {"declared": declared_totals.get("png"), "actual": len(png_results)},
                    "fbx": {"declared": declared_totals.get("fbx"), "actual": len(fbx_results)},
                    "obj_fallback": {"declared": declared_totals.get("obj_fallback"), "actual": len(obj_results)},
                    "bytes_in_character_packs": {"declared": declared_totals.get("bytes_in_character_packs"), "actual": sum(r["bytes"] for r in png_results + fbx_results + obj_results)},
                },
            },
            "png_readability": png_summary,
            "fbx_readability": {
                "count": len(fbx_results),
                "ok_count": sum(1 for r in fbx_results if r["ok"]),
                "fail_count": sum(1 for r in fbx_results if not r["ok"]),
                "failures": [{"rel": r["rel"], "error": r.get("error")} for r in fbx_results if not r["ok"]],
            },
            "obj_readability": {
                "count": len(obj_results),
                "ok_count": sum(1 for r in obj_results if r["ok"]),
                "fail_count": sum(1 for r in obj_results if not r["ok"]),
                "failures": [{"rel": r["rel"], "error": r.get("error")} for r in obj_results if not r["ok"]],
            },
            "other_files": other_results,
            "png_details": png_results,
            "fbx_details": fbx_results,
            "obj_details": obj_results,
        },
        "previews_review": {
            "files": preview_results,
            "ui_candidates_found": 0,
            "note": "previews/Character_Albedo_Sheet.png 为角色贴图预览拼图，已目视确认非 UI，不纳入 UI 素材交付。",
        },
        "delivered_ui_assets": {
            "count": 0,
            "files": [],
            "note": "素材包内不存在已导出的 UI 文件，本次不伪造、不复制角色材质冒充 UI；assets/ 目录仅放占位说明。",
        },
    }
    return report


def classify_row(name: str, type_: str) -> tuple[str | None, dict[str, Any] | None]:
    """返回 (exclusion_rule_id, candidate_dict)；
    若候选命中则 exclusion_rule_id=None 且 candidate_dict 非空；
    若被排除则 candidate_dict=None 且 exclusion_rule_id 非空；
    若不属于任何规则则返回 (None, None)。
    """
    # 只允许 UI 类型进入候选
    if type_ == "Mesh":
        return "EX-3D-MESH", None
    if type_ not in UI_TYPES:
        return "EX-NON-UI-TYPE", None

    # 1) 误匹配 / 非 UI / 范围外
    if RE_POSTER_PROP.search(name):
        return "EX-POSTER-PROP", None
    if type_ in ("Sprite", "Texture2D", "Material") and (
        RE_WORLD_3D.search(name) or (RE_PBR_SUFFIX.search(name) and RE_PBR_CONTEXT.search(name)) or RE_3D_OTHER.search(name)
    ):
        return "EX-3D-WORLD", None
    if type_ in ("Animator", "AnimationClip") and RE_WORLD_ANIM.search(name):
        return "EX-3D-SCENE-ANIM", None
    if type_ == "Animator" and RE_SCENE_ANIMATOR.search(name):
        return "EX-3D-SCENE-ANIM", None
    if RE_TV_EVENT.search(name):
        return "EX-TV-EVENT", None
    if RE_CALLINGCARD.search(name):
        return "EX-CALLINGCARD", None
    if RE_OTHER_MENU.match(name):
        return "EX-OTHER-MENU", None
    if RE_TUTORIAL.search(name):
        return "EX-TUTORIAL", None
    if RE_PHOTO_LUT.search(name):
        return "EX-PHOTO-LUT", None
    if RE_BATTLEPASS_SIDEBAR.search(name):
        return "EX-BATTLEPASS", None
    if RE_OUT_OF_SCOPE.search(name):
        return "EX-OUT-OF-SCOPE", None
    if type_ == "TextAsset":
        if not RE_UI_TEXTASSET_SPINE.search(name):
            return "EX-GAMEPLAY-DATA", None
        # 只保留 UI Spine 与 Activity/UI 相关 Spine；3D 场景 Spine 排除
        if not (RE_UI_SPINE.search(name) or "Activity" in name):
            return "EX-GAMEPLAY-DATA", None
    if type_ == "AnimationClip" and RE_CHARACTER_ANIM.search(name):
        return "EX-CHARACTER-ANIM", None
    if RE_COMBAT_HUD.search(name):
        return "EX-COMBAT-HUD", None
    if type_ == "Material" and not RE_UI_MATERIAL.search(name):
        return "EX-3D-MATERIAL", None

    # 2) 街区 HUD 高可信
    if type_ in ("Sprite", "Texture2D", "AnimationClip", "Animator", "Material"):
        for rule_id, rx, reason in STREET_HIGH_RULES:
            if rx.search(name):
                # MainCity 单数 Menu 已由规则区分；这里捕获 MainCityMenus 之外的全部 HUD 族
                return None, {"group": "street_hud", "confidence": "high", "rule_id": rule_id, "reason": reason}

    # 3) Esc 主菜单 高可信
    if MENU_HIGH_RULE.search(name) and type_ in ("Sprite", "Texture2D", "AnimationClip", "Animator", "Material"):
        return None, {
            "group": "esc_main_menu",
            "confidence": "high",
            "rule_id": "MENU-HIGH-MAINCITYMENUS",
            "reason": "MainCityMenus* 为多页主菜单层（PageFadeIn/ChangeRole/RoleUIHide/ChangeList 等动效与 MainCityMenus_Packer 图集），是索引中最接近 Esc 主菜单的高可信命名族。",
        }

    # 4) 活动总览与详情 高可信
    if type_ in ("Sprite", "Texture2D", "Animator", "AnimationClip", "Material"):
        for rule_id, rx, reason in ACTIVITY_HIGH_RULES:
            if rx.search(name):
                return None, {"group": "activity_overview_detail", "confidence": "high", "rule_id": rule_id, "reason": reason}

    # 4.5) 共用组件 高可信：General* 通用套件（优先于活动待确认，避免 GeneralActivity* 被误归活动）
    if RE_GENERAL_KIT.search(name) and type_ in ("Sprite", "Texture2D", "AnimationClip", "Animator", "Material"):
        return None, {
            "group": "shared_components",
            "confidence": "high",
            "rule_id": "SHARED-GENERAL-KIT",
            "reason": "General*/Genetal* 通用 UI 套件（弹窗、提示、箭头、按钮、页面底板等），跨界面复用。",
        }

    # 5) 街区 HUD 待确认
    if type_ in ("Sprite", "Texture2D", "AnimationClip", "Animator", "Material"):
        for rule_id, rx, reason in STREET_TC_RULES:
            if rx.search(name):
                return None, {"group": "street_hud", "confidence": "to_confirm", "rule_id": rule_id, "reason": reason}

    # 6) Esc 主菜单 待确认
    if type_ in ("Sprite", "Texture2D", "AnimationClip", "Animator", "Material"):
        for rule_id, rx, reason in MENU_TC_RULES:
            if rx.search(name):
                return None, {"group": "esc_main_menu", "confidence": "to_confirm", "rule_id": rule_id, "reason": reason}

    # 7) 活动总览与详情 待确认（活动主题/玩法页/活动相关但归属未证）
    if type_ in ("Sprite", "Texture2D", "AnimationClip", "Animator", "Material", "TextAsset"):
        if ACTIVITY_TC_RE.search(name):
            return None, {
                "group": "activity_overview_detail",
                "confidence": "to_confirm",
                "rule_id": "ACT-TC-ACTIVITY-RELATED",
                "reason": "名称含 Activity/Event 等关键词但属于具体活动主题、玩法页或相关事件界面，是否用于活动总览/详情需 prefab 与引用关系核验。",
            }

    # 8) 共用组件 高可信
    if type_ == "Animator" and RE_GENERIC_BTN.match(name):
        return None, {
            "group": "shared_components",
            "confidence": "high",
            "rule_id": "SHARED-GENERIC-BTN-ANIMATOR",
            "reason": "通用按钮/页签控制器（Animator，名称以 Btn 结尾），UI 属性明确但具体屏幕归属未验证。",
        }
    if type_ == "Font":
        return None, {
            "group": "shared_components",
            "confidence": "high",
            "rule_id": "SHARED-FONT",
            "reason": "Catalog 中类型为 Font 的 UI/文本字体资源，属于跨界面共用组件；具体哪一屏引用待确认。",
        }
    if type_ == "Texture2D" and SHARED_ATLAS_HIGH.match(name):
        return None, {
            "group": "shared_components",
            "confidence": "high",
            "rule_id": "SHARED-GENERIC-ATLAS",
            "reason": "General*/BtnBg 通用 UI 图集贴图，跨界面复用。",
        }

    # 9) 共用组件 待确认
    if RE_UI_SPINE.search(name) and type_ in ("Sprite", "Texture2D", "TextAsset", "Material", "AnimationClip", "Animator"):
        return None, {
            "group": "shared_components",
            "confidence": "to_confirm",
            "rule_id": "SHARED-TC-UISPINE",
            "reason": "UISpine* 为 UI 立绘/演示 Spine（角色立绘、atlas/skel、贴图与材质）；可能用于角色页/主菜单/活动页，三屏归属待确认。",
        }
    if type_ == "Texture2D" and SHARED_ATLAS_TC.match(name):
        return None, {
            "group": "shared_components",
            "confidence": "to_confirm",
            "rule_id": "SHARED-TC-GENERIC-ATLAS",
            "reason": "通用 UI 图集贴图（Buff/提示/全屏/计时/等级等），是否在三屏中使用待确认。",
        }
    if RE_UI_GENERIC.search(name) and type_ in ("Sprite", "Texture2D", "Animator", "AnimationClip", "Material"):
        return None, {
            "group": "shared_components",
            "confidence": "to_confirm",
            "rule_id": "SHARED-TC-UI-KIT",
            "reason": "UI_*/UIMask/UISprite 等基础 UI 组件，具体归属待确认。",
        }

    return None, None


def classify_category(name: str, type_: str) -> str:
    if type_ == "Font":
        return "font"
    if type_ == "Animator":
        return "ui_controller"
    if type_ == "AnimationClip":
        return "motion"
    if type_ == "TextAsset":
        return "ui_spine"
    if type_ == "Material":
        return "ui_material"
    if name.startswith("sactx-"):
        return "sprite_atlas"
    if RE_UI_SPINE.search(name):
        return "ui_spine"

    # 名称语义分类（顺序重要）
    if re.search(r"Banner|Poster", name, re.I):
        return "poster_banner"
    if re.search(r"Icon", name, re.I):
        return "icon"
    if re.search(r"(Btn|Button)", name, re.I):
        return "button_tab"
    if re.search(r"(Bg|BG|Panel|Frame|Mask|Dialog|Popup|PopUp|Window|Slot|Box|Bar|Line|Deco|Glow|Light|Cover|Shadow|Backdrop|Gradient)", name):
        return "panel_background"
    if re.search(r"(Tab|Select)", name, re.I):
        return "button_tab"
    if re.search(r"(Text|Title|Label|Desc|Caption)", name, re.I):
        return "text_label"
    if re.search(r"(Card|List|Row|Reward|Award|Series|Milestone|Progress|Task|Schedule)", name, re.I):
        return "card_list"
    if re.search(r"(Img|Pic|Role|Illustration|Transition|Photo|Portrait|KV)", name, re.I):
        return "illustration"
    if re.search(r"Interact", name, re.I):
        return "icon"
    return "other"


def scan_catalog(catalog_path: Path) -> tuple[list[dict[str, Any]], dict[str, Any], dict[str, Any]]:
    items_by_key: dict[tuple[str, str], dict[str, Any]] = {}
    exclusion_by_rule: dict[str, dict[str, Any]] = {}
    catalog_stats = {
        "entries_scanned": 0,
        "unique_name_type_pairs": 0,
        "unique_names": 0,
        "source_blocks": 0,
        "entries_by_type": {},
        "unique_name_type_by_type": {},
        "entries_by_source_block_top20": [],
    }
    type_entries = collections.Counter()
    type_unique: dict[str, set[str]] = collections.defaultdict(set)
    blocks: set[str] = set()
    block_entries: collections.Counter[str] = collections.Counter()
    skipped_precheck = 0
    prefiltered_rows = 0

    def add_exclusion(rule_id: str, name: str, type_: str) -> None:
        rec = exclusion_by_rule.setdefault(rule_id, {"entries": 0, "names": set(), "types": collections.Counter(), "samples": set()})
        rec["entries"] += 1
        rec["names"].add((type_, name))
        rec["types"][type_] += 1
        if len(rec["samples"]) < 12:
            rec["samples"].add(f"{type_}:{name}")

    with gzip.open(catalog_path, "rt", encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            r = json.loads(line)
            name = r.get("name", "")
            type_ = r.get("type", "")
            source = r.get("source", "")
            catalog_stats["entries_scanned"] += 1
            type_entries[type_] += 1
            type_unique[type_].add(name)
            blocks.add(source)
            block_entries[source] += 1

            hit = False
            if type_ == "Font":
                hit = True
            elif type_ == "Texture2D" and name.startswith("sactx-"):
                hit = True
            elif type_ == "Animator" and RE_GENERIC_BTN.match(name):
                hit = True
            elif RE_UI_GENERIC.match(name) or RE_UI_SPINE.search(name):
                hit = True
            elif RE_PRECHECK_HIT(name):
                hit = True
            if not hit:
                skipped_precheck += 1
                continue
            prefiltered_rows += 1

            ex_rule, cand = classify_row(name, type_)
            if cand is None:
                if ex_rule:
                    add_exclusion(ex_rule, name, type_)
                continue
            key = (type_, name)
            item = items_by_key.get(key)
            if item is None:
                item = {
                    "name": name,
                    "type": type_,
                    "group": cand["group"],
                    "confidence": cand["confidence"],
                    "category": classify_category(name, type_),
                    "rule_id": cand["rule_id"],
                    "reason": cand["reason"],
                    "catalog_entries": 0,
                    "source_blocks": set(),
                    "locations": set(),
                    "exported": False,
                    "exported_path": None,
                    "notes": "",
                }
                items_by_key[key] = item
            item["catalog_entries"] += 1
            item["source_blocks"].add(source)
            item["locations"].add((source, r.get("container", ""), r.get("path_id", "")))

    catalog_stats["unique_name_type_pairs"] = sum(len(type_unique[t]) for t in type_unique)
    catalog_stats["unique_names"] = len({n for s in type_unique.values() for n in s})
    catalog_stats["source_blocks"] = len(blocks)
    catalog_stats["entries_by_type"] = dict(sorted(type_entries.items(), key=lambda kv: (-kv[1], kv[0])))
    catalog_stats["unique_name_type_by_type"] = {t: len(s) for t, s in sorted(type_unique.items(), key=lambda kv: (-len(kv[1]), kv[0]))}
    catalog_stats["entries_by_source_block_top20"] = block_entries.most_common(20)
    catalog_stats["prefiltered_rows"] = prefiltered_rows
    catalog_stats["skipped_by_prefilter"] = skipped_precheck

    # 构建确定性排序的条目列表
    group_rank = {g: i for i, g in enumerate(GROUP_ORDER)}
    conf_rank = {"high": 0, "to_confirm": 1}
    cat_rank = {c: i for i, c in enumerate(CATEGORY_ORDER)}
    items_sorted = sorted(
        items_by_key.values(),
        key=lambda it: (
            group_rank[it["group"]],
            conf_rank[it["confidence"]],
            cat_rank[it["category"]],
            it["type"],
            it["name"],
        ),
    )
    final_items: list[dict[str, Any]] = []
    for idx, it in enumerate(items_sorted, start=1):
        locations = sorted(it["locations"], key=lambda x: (x[0], x[1], x[2]))
        record = {
            "id": f"UI-{idx:05d}",
            "group": it["group"],
            "group_zh": GROUP_ZH[it["group"]],
            "confidence": it["confidence"],
            "confidence_zh": CONFIDENCE_ZH[it["confidence"]],
            "category": it["category"],
            "category_zh": CATEGORY_ZH[it["category"]],
            "name": it["name"],
            "type": it["type"],
            "rule_id": it["rule_id"],
            "reason": it["reason"],
            "catalog_entries": it["catalog_entries"],
            "unique_location_count": len(locations),
            "source_blocks": sorted(it["source_blocks"]),
            "instances": [
                {"source": s, "container": c, "path_id": p}
                for (s, c, p) in locations
            ],
            "exported": False,
            "exported_path": None,
            "exported_file_exists": False,
            "notes": it["notes"],
        }
        final_items.append(record)

    excluded_summary: dict[str, Any] = {}
    for rule_id in sorted(exclusion_by_rule, key=lambda k: (-exclusion_by_rule[k]["entries"], k)):
        rec = exclusion_by_rule[rule_id]
        excluded_summary[rule_id] = {
            "raw_entries": rec["entries"],
            "unique_name_type": len(rec["names"]),
            "types": dict(sorted(rec["types"].items(), key=lambda kv: (-kv[1], kv[0]))),
            "samples": sorted(rec["samples"])[:12],
        }
    return final_items, catalog_stats, excluded_summary


def RE_PRECHECK_HIT(name: str) -> bool:
    return bool(PRECHECK_RE.search(name))


def summarize_items(items: list[dict[str, Any]]) -> dict[str, Any]:
    def bump(counter: collections.Counter[str], keys: tuple[str, ...]) -> None:
        counter["|".join(keys)] += 1

    by_group = collections.Counter()
    by_group_conf = collections.Counter()
    by_group_type = collections.Counter()
    by_group_cat = collections.Counter()
    by_rule = collections.Counter()
    raw_entries_by_group = collections.Counter()
    raw_entries_by_conf = collections.Counter()
    for it in items:
        g, c, t, cat = it["group"], it["confidence"], it["type"], it["category"]
        by_group[g] += 1
        bump(by_group_conf, (g, c))
        bump(by_group_type, (g, t))
        bump(by_group_cat, (g, cat))
        by_rule[f"{g}|{it['rule_id']}"] += 1
        raw_entries_by_group[g] += it["catalog_entries"]
        raw_entries_by_conf[c] += it["catalog_entries"]

    def nest(counter: collections.Counter[str]) -> dict[str, Any]:
        out: dict[str, Any] = {}
        for k in sorted(counter):
            parts = k.split("|", 1)
            out.setdefault(parts[0], {})[parts[1]] = counter[k]
        return out

    return {
        "unique_items": len(items),
        "catalog_entries_covered": sum(it["catalog_entries"] for it in items),
        "all_items_exported": any(it["exported"] for it in items),
        "by_group": dict(sorted(by_group.items(), key=lambda kv: GROUP_ORDER.index(kv[0]))),
        "by_confidence": dict(sorted(collections.Counter(it["confidence"] for it in items).items())),
        "by_group_and_confidence": dict(sorted(nest(by_group_conf).items(), key=lambda kv: GROUP_ORDER.index(kv[0]))),
        "by_group_and_type": dict(sorted(nest(by_group_type).items(), key=lambda kv: GROUP_ORDER.index(kv[0]))),
        "by_group_and_category": dict(sorted(nest(by_group_cat).items(), key=lambda kv: GROUP_ORDER.index(kv[0]))),
        "by_group_and_rule": dict(sorted(nest(by_rule).items(), key=lambda kv: GROUP_ORDER.index(kv[0]))),
        "raw_catalog_entries_by_group": dict(sorted(raw_entries_by_group.items(), key=lambda kv: GROUP_ORDER.index(kv[0]))),
        "raw_catalog_entries_by_confidence": dict(sorted(raw_entries_by_conf.items())),
    }


def main() -> int:
    ap = argparse.ArgumentParser(description="DeepSeek-UI: 绝区零三屏 UI 素材筛选与清单生成（只读）")
    ap.add_argument("--package-root", default=str(DEFAULT_PACKAGE_ROOT), help="ZZZ-Extraction 素材包根目录")
    ap.add_argument("--out-dir", default=str(DEFAULT_OUT_DIR), help="输出目录（只写这里）")
    ap.add_argument("--catalog", default=None, help="Catalog gzip JSONL 路径；默认 <package-root>/Catalog/catalog_relevant.jsonl.gz")
    args = ap.parse_args()

    package_root = Path(args.package_root).resolve()
    out_dir = Path(args.out_dir).resolve()
    catalog_path = Path(args.catalog).resolve() if args.catalog else package_root / "Catalog" / "catalog_relevant.jsonl.gz"
    if not catalog_path.exists():
        print(f"[ERROR] catalog not found: {catalog_path}", file=sys.stderr)
        return 2
    if out_dir.exists() and out_dir.resolve() == package_root:
        print("[ERROR] refusing to write into package root", file=sys.stderr)
        return 2
    out_dir.mkdir(parents=True, exist_ok=True)

    # 输入元信息（确定性，不含当前时间）
    input_meta: dict[str, Any] = {
        "package_root": str(package_root),
        "catalog": str(catalog_path),
        "catalog_bytes": catalog_path.stat().st_size,
        "catalog_sha256": sha256_file(catalog_path),
        "source_files_sha256": {},
    }
    for rel in (
        "manifest.json",
        "manifest.csv",
        "README.md",
        "Catalog/asset_inventory_summary.json",
        "previews/Character_Albedo_Sheet.png",
    ):
        p = package_root / rel
        if p.exists():
            input_meta["source_files_sha256"][rel] = {"bytes": p.stat().st_size, "sha256": sha256_file(p)}

    print("[1/3] scanning existing exports and previews (read-only)...", file=sys.stderr)
    validation = scan_exports_and_previews(package_root, out_dir)

    print("[2/3] scanning Catalog index (read-only, stdlib gzip/jsonl)...", file=sys.stderr)
    items, catalog_stats, excluded_summary = scan_catalog(catalog_path)

    print("[3/3] building manifest and writing outputs...", file=sys.stderr)
    summary = summarize_items(items)

    manifest = {
        "schema": SCHEMA,
        "script_version": SCRIPT_VERSION,
        "generator": "extract_ui_manifest.py",
        "task": "绝区零 UE 作品集 UI 素材提取：街区 HUD、Esc 主菜单、活动总览与详情 + 共用组件",
        "status": {
            "assets_exported": False,
            "assets_delivered_count": 0,
            "catalog_only": True,
            "ui_asset_extraction_completed": False,
            "summary_zh": "ZZZ-Extraction 素材包内仅有 8 位角色的导出物（166 PNG / 8 FBX / 18 OBJ / 1 张角色预览拼图），没有任何已导出的 UI 素材文件；本清单全部来自 Catalog 索引，不代表已导出文件，实际 UI 素材提取未完成。",
        },
        "inputs": input_meta,
        "scope": {
            "package_root": str(package_root),
            "catalog_file": "Catalog/catalog_relevant.jsonl.gz",
            "catalog_entries_scanned": catalog_stats["entries_scanned"],
            "catalog_unique_name_type_pairs": catalog_stats["unique_name_type_pairs"],
            "catalog_unique_names": catalog_stats["unique_names"],
            "catalog_source_blocks": catalog_stats["source_blocks"],
            "catalog_entries_by_type": catalog_stats["entries_by_type"],
            "catalog_unique_name_type_by_type": catalog_stats["unique_name_type_by_type"],
            "catalog_prefilter": {"tokens": list(PRECHECK_TOKENS), "prefiltered_rows": catalog_stats["prefiltered_rows"], "skipped_rows": catalog_stats["skipped_by_prefilter"]},
            "full_index_summary_file": "Catalog/asset_inventory_summary.json",
            "not_used": [
                "_catalog/zzz_assets.xml（3.18 GB 原始 AssetMap XML，未重新扫描；只使用现成 catalog_relevant.jsonl.gz）",
                "_work/AnimeStudio-DepFix 与 FixRunner（未运行，不执行解包/导出）",
                "游戏安装目录与 .blk 块（未访问、未处理）",
                "外部网络素材（未下载）",
                "Portfolio 工程与其它文档（未修改）",
            ],
        },
        "group_definitions": [
            {"group": g, "group_zh": GROUP_ZH[g], "definition_zh": GROUP_DEFINITION_ZH[g]} for g in GROUP_ORDER
        ],
        "confidence_definition": {
            "high": "名称同时具备三屏专属标识与 UI 语义，且类型为 UI 资产类型；仍仅代表索引条目，不代表已导出或已验证 prefab 引用。",
            "to_confirm": "名称/类型与 UI 相关但屏幕归属、页面位置或是否属于三屏存在歧义，必须导出后结合 prefab/引用关系核验。",
        },
        "dedup_rules": {
            "item_key": "(type, name)",
            "description_zh": "同一 (type, name) 的多条 Catalog 记录合并为一个清单条目：catalog_entries 记录原始索引行数；instances 按 (source 块, container, path_id) 去重保存可定位坐标；source_blocks 为去重后的块名列表。不同类型（如 Sprite 与 Texture2D 同名）视为不同条目；sactx 图集不同 hash/尺寸视为不同贴图条目。",
            "sample": {
                "catalog_raw_rows": catalog_stats["entries_scanned"],
                "catalog_unique_name_type": catalog_stats["unique_name_type_pairs"],
                "candidate_unique_items": len(items),
                "candidate_raw_rows_covered": sum(it["catalog_entries"] for it in items),
            },
        },
        "summary": summary,
        "excluded_summary": {
            "note": "被排除的误匹配/非 UI/范围外候选族（仅用于风险评估，不计入清单，更不计作已导出文件）。",
            "rules": excluded_summary,
        },
        "items": items,
        "deliverables_status": {
            "readme": "README.md",
            "machine_readable_manifest": ["ui_manifest.json", "ui_manifest.csv"],
            "validation_report": "validation_report.json",
            "reproducible_script": "extract_ui_manifest.py",
            "actual_usable_assets": "assets/（0 个 UI 素材文件，仅占位说明 NO_UI_ASSETS_EXPORTED.md）",
            "assets_exported": False,
        },
        "gaps": [
            "缺实际 UI 导出文件：素材包 Exports/ 仅含角色贴图/FBX/OBJ，Catalog 索引不包含像素数据，无法产出可读图标、底板、海报。",
            "缺 UI prefab / GameObject / MonoBehaviour 关系：catalog_relevant.jsonl.gz 仅保留 9 类非 MonoBehaviour 条目，无法确认控件层级、屏幕归属、SpriteAtlas 切片与贴图映射。",
            "缺尺寸与格式信息：Catalog 索引仅含 name/type/container/path_id/source，不含像素宽高、压缩格式、图集区域、材质参数，无法做 UI 资源可读性或分辨率检查。",
            "高可信条目仍不等于已证实屏幕绑定：例如 MainCity* 与 Activity* 的页面位置（总览 vs 详情 vs 子活动）需 prefab 引用验证。",
            "Esc 主菜单在索引中没有直接以 MainMenu/EscMenu 命名的资产；仅有 MainCityMenus* 高可信候选与 SideBar*/IconMenu*/MenuPanel*/InLevelPause* 等待确认候选。",
            "活动总览与详情的通用页面模板条目数量有限，大量 Activity* 属于具体活动玩法页（待确认），不能直接等同总览/详情。",
            "索引未包含角色材质之外的可用 UI 字体字形文件或 Spine 运行时文件；Font/Spine 仅有索引记录，未导出。",
        ],
        "false_match_risks": [
            "EventIcon*/EventState*/EventEState*/EventVideo*/IconEvent* 共计数千条，名字像“活动图标”，实际主要是空洞 TV 玩法的事件格/状态图标，不是活动总览海报，已用 EX-TV-EVENT 排除。",
            "通用 Menu/MenuBG/Menu_Bg 等同块包含 IconCoffe/FrameCafeBar/CofeLogo 或 OverlordFeastPrep，属咖啡店/联动/活动准备菜单，不是 Esc 主菜单，已用 EX-OTHER-MENU 排除。",
            "ImgCardEvent*/ImgCardActivityCollaboration* 同块有 ImgCardBirthday/ImgCardRole/ImgCardPS5Blank，疑为名片/展示卡而非活动总览卡片，已用 EX-CALLINGCARD 排除。",
            "Main_Activity_Bg/Frame/Lcok/Title 同块为 ZenkovGuide/ZenkovRandomEventInfoTabBtn，属特定玩法页面，归入活动待确认。",
            "Activity*_Object_MainCity_* / MainCity_Building_* / MainCity_Prop_* / *_Prop_Poster_* / Decal_Poster 等为 3D 场景/建筑/贴花/道具贴图，不是 2D UI；已用 EX-3D-WORLD / EX-POSTER-PROP / EX-3D-MESH 排除。",
            "ActivityBattleAbility_*、EventData_*、Assets_*_Stage_* 等 TextAsset 为玩法数据/场景名，不是 UI Spine 或界面资源；已用 EX-GAMEPLAY-DATA 排除。",
            "Activity*/MainCity* 中的角色动作（Avatar_*/NPC_*/Monster_* 等 AnimationClip）与角色材质（MAT_*、_Body/_Face/_Weapon 等）不是 UI；已用 EX-CHARACTER-ANIM / EX-3D-MATERIAL 排除，现有 Exports/Characters 166 张 PNG 全部为角色材质贴图。",
            "InLevel*/MonsterHud*/SkillBtnHud*/PinballInHud*/BallGameHud*/HSR_Hud* 为局内战斗或小游戏 HUD，不是街区 HUD；已用 EX-COMBAT-HUD 排除。",
            "正则子串陷阱：hud 会误中 hudie(蝴蝶)/thud(拟声)/SHUdARK 等；本脚本使用锚定与语义规则，并在排除统计中保留样本。",
            "UrbanMap* 是城市地图页 HUD，SideBar* 同块混有拍照/小游戏组件，二者均仅列为待确认，避免误判为街区 HUD/主菜单主体。",
            "previews/Character_Albedo_Sheet.png 是角色贴图预览拼图，虽含中文标题与版式，但不是游戏 UI 素材，未纳入交付。",
        ],
        "assets_delivered": [],
    }

    manifest_path = out_dir / "ui_manifest.json"
    manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    csv_path = out_dir / "ui_manifest.csv"
    fields = [
        "id",
        "group",
        "group_zh",
        "confidence",
        "confidence_zh",
        "category",
        "category_zh",
        "name",
        "type",
        "rule_id",
        "reason",
        "catalog_entries",
        "unique_location_count",
        "source_blocks",
        "containers",
        "path_ids",
        "exported",
        "exported_path",
    ]
    with csv_path.open("w", encoding="utf-8-sig", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        for it in items:
            containers = sorted({inst["container"] for inst in it["instances"]})
            path_ids = sorted({inst["path_id"] for inst in it["instances"]})
            writer.writerow(
                {
                    "id": it["id"],
                    "group": it["group"],
                    "group_zh": it["group_zh"],
                    "confidence": it["confidence"],
                    "confidence_zh": it["confidence_zh"],
                    "category": it["category"],
                    "category_zh": it["category_zh"],
                    "name": it["name"],
                    "type": it["type"],
                    "rule_id": it["rule_id"],
                    "reason": it["reason"],
                    "catalog_entries": it["catalog_entries"],
                    "unique_location_count": it["unique_location_count"],
                    "source_blocks": ";".join(it["source_blocks"]),
                    "containers": ";".join(containers),
                    "path_ids": ";".join(path_ids),
                    "exported": "false",
                    "exported_path": "",
                }
            )

    validation["catalog_scan_summary"] = {
        "catalog_sha256": input_meta["catalog_sha256"],
        "catalog_entries_scanned": catalog_stats["entries_scanned"],
        "catalog_unique_name_type_pairs": catalog_stats["unique_name_type_pairs"],
        "candidate_unique_items": summary["unique_items"],
        "candidate_raw_entries_covered": summary["catalog_entries_covered"],
        "by_group": summary["by_group"],
        "by_confidence": summary["by_confidence"],
        "by_group_and_confidence": summary["by_group_and_confidence"],
        "excluded_rules": {k: {"raw_entries": v["raw_entries"], "unique_name_type": v["unique_name_type"]} for k, v in excluded_summary.items()},
    }
    validation_path = out_dir / "validation_report.json"
    validation_path.write_text(json.dumps(validation, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    # 给人与机器都能看的简短运行摘要
    print(json.dumps(
        {
            "out_dir": str(out_dir),
            "catalog_entries_scanned": catalog_stats["entries_scanned"],
            "candidate_unique_items": summary["unique_items"],
            "candidate_raw_entries_covered": summary["catalog_entries_covered"],
            "by_group": summary["by_group"],
            "by_group_and_confidence": summary["by_group_and_confidence"],
            "exports_ui_candidates_found": validation["exports_review"]["ui_candidates_found"],
            "exports_png_ok": f'{validation["exports_review"]["png_readability"]["ok_count"]}/{validation["exports_review"]["png_readability"]["count"]}',
            "outputs": [str(manifest_path), str(csv_path), str(validation_path)],
        },
        ensure_ascii=False,
        indent=2,
    ))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
