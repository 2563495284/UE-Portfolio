# 绝区零 UE 作品集 UI 素材提取报告（DeepSeek）

> **状态：仅完成 Catalog 索引清单，实际 UI 素材提取未完成。**
>
> 对 `D:\UE-Portfolio\ZZZ-Extraction` 素材包做了完整的只读查找：现有导出物只有 8 位角色的材质贴图、FBX 与 OBJ 备用网格，**没有任何已导出的 UI 图标、底板、海报或其他界面图片**。因此本次交付 **0 个可用 UI 素材文件**；`ui_manifest.json` / `ui_manifest.csv` 中的 4,782 条记录**全部是 Catalog 索引条目，不是已导出文件**（所有条目的 `exported=false`、`exported_path=null`）。

范围：街区 HUD、Esc 主菜单、活动总览与详情，另按共用组件归集跨界面复用的通用 UI 资源。

---

## 1. 交付物

| 文件 | 大小（字节） | SHA-256 | 说明 |
|---|---:|---|---|
| `README.md` | 本文件 | — | 中文说明、统计、风险与缺口 |
| `ui_manifest.json` | 6,366,507 | `f2a408797180d251cdb2c2a1c45e5dd4335f6b0ee610ba6f9e04ed03fbfe4925` | 机器可读清单（三屏 + 共用组件；含每个条目的定位与聚合信息） |
| `ui_manifest.csv` | 2,018,884 | `0766ad3f382087471a3607126fd3412f866dcc62f73ba55d5e5627171061e59b` | 精简表格（UTF-8 with BOM，便于 Excel 直接打开） |
| `validation_report.json` | 97,200 | `d159f24f869cbea9ac8c7feabb9d1b8e6383e80e37f942a939be6321c33d4b47` | 现有导出物扫描、PNG/FBX/OBJ 可读性、清单一致性与误匹配报告 |
| `extract_ui_manifest.py` | 64,232 | `79f903cbd010361c9f44a502e752ab31eb4583a463b8525c74e48079d5f3c59c` | 仅用 Python 标准库的可复现筛选脚本 |
| `assets/NO_UI_ASSETS_EXPORTED.md` | 见文件 | — | 占位说明：本目录 **没有** UI 素材文件 |

> 哈希说明：`ui_manifest.json`、`ui_manifest.csv`、`validation_report.json` 连续运行两次输出逐字节一致；`extract_ui_manifest.py` 不写入 `README.md`。

---

## 2. 来源范围与只读边界

### 2.1 实际读取的素材包内容

- 根目录：`D:\UE-Portfolio\ZZZ-Extraction`（只读）。
- 全包文件清点：**381 个文件，3,916,073,571 字节**。
  - `_catalog/zzz_assets.xml`：3,338,143,931 字节（未重新解析，只使用现成 JSONL 索引）。
  - `_work/`：132 个文件（AnimeStudio 修正副本、FixRunner、CABMap 等；**未运行**）。
  - `Exports/`：192 个文件，**177,283,986 字节**（166 PNG + 8 FBX + 18 OBJ）。
  - `previews/`：1 个文件（`Character_Albedo_Sheet.png`，1,441,277 字节）。
  - `Catalog/`：`catalog_relevant.jsonl.gz`（21,171,089 字节）、`agent_model_candidates.csv`、`asset_inventory_summary.json`。
  - `evidence/`、`logs/`、`tools/`、`manifest.json`、`manifest.csv`、`README.md`：只读，未改动。
- 图片类文件一共 **167 个**：166 个位于 `Exports/Characters/`，1 个位于 `previews/`；**其它任何目录均无图片文件**。

### 2.2 Catalog 索引来源与规模

主数据源：`Catalog/catalog_relevant.jsonl.gz`，SHA-256 `475e7ff89f59456346bf421c77be571d2ae628cf4f98c45b5eec07d0b73e6e04`。

| 指标 | 数值 |
|---|---:|
| 扫描的索引行数 | 663,924 |
| 去重 (type, name) 对 | 434,025 |
| 唯一 name 数 | 402,189 |
| 涉及源资源块 | 11,352 |
| 预筛选命中行数 | 41,166（跳过 622,758 行） |
| 候选清单唯一条目 | 4,782 |
| 候选覆盖的原始索引行 | 14,854 |

索引按类型（原始行 / 唯一 type+name）：

| 类型 | 原始行 | 唯一 type+name |
|---|---:|---:|
| Mesh | 200,149 | 139,342 |
| Material | 105,530 | 75,411 |
| Texture2D | 100,041 | 77,686 |
| Animator | 77,620 | 11,365 |
| AnimationClip | 70,267 | 42,433 |
| TextAsset | 59,181 | 52,092 |
| Sprite | 49,318 | 35,152 |
| Shader | 1,766 | 514 |
| Font | 52 | 30 |

**重要声明**：`Catalog/catalog_relevant.jsonl.gz` 每行只有 `name / type / container / path_id / source` 五个字段，没有像素数据、图像尺寸或文件内容。它是“可检索资源索引”，不是导出产物。本包自带的 `Catalog/asset_inventory_summary.json` 记录的全量索引为 11,106,889 条（含 10,442,965 条未展开的 MonoBehaviour），覆盖 12,214 个块；这些数字仅作背景口径，未计作任何已导出文件。

### 2.3 明确未做的事（边界合规）

- 未访问游戏安装目录、`.blk` 块、受保护内容或加密容器；未执行解包、导出或任何绕过保护的操作。
- 未运行 `_work/AnimeStudio-DepFix/AnimeStudio.CLI.exe`、`FixRunner.exe` 或任何提取工具。
- 未解析 3.18 GB 的 `_catalog/zzz_assets.xml`（只使用现成 `catalog_relevant.jsonl.gz`）。
- 未下载任何外部素材；未修改 `Portfolio/`、`ZZZ-Extraction/`、`output/pdf/` 或根目录文档；未提交 Git。
- 只写入 `D:\UE-Portfolio\output\DeepSeek-UI\`。

---

## 3. 实际查找结果：现有导出物中没有 UI 素材

### 3.1 Exports 核对

| 项目 | 实际值 | 包内 `manifest.json` 声明 | 结果 |
|---|---:|---:|---|
| 文件总数 | 192 | 166 + 8 + 18 | 一致 |
| PNG 角色贴图 | 166 | 166 | 一致 |
| FBX 角色模型 | 8 | 8 | 一致 |
| OBJ 备用网格 | 18 | 18 | 一致 |
| 总字节 | 177,283,986 | 177,283,986 | 一致 |
| 清单未列出的文件 | 0 | — | 通过 |
| 字段不一致 | 0 | — | 通过 |
| 文件名含 UI 关键词（ui/hud/menu/esc/pause/activity/event/poster/banner/icon/panel/sidebar） | **0** | — | 无候选 |

- 192 个导出文件全部位于 `Exports/Characters/<角色>/`，对应 Anby、Burnice、Ellen、JaneDoe、Miyabi、YiXuan、Yuzuha、ZhuYuan 八位角色的 `Animator/` 贴图/FBX 与 `ObjFallback/Mesh/` OBJ。
- 文件名均符合角色材质/模型命名：`*_Body_*_A/D/M/N`、`*_Face_D`、`*_Weapon_*`、`Eff_MatCap_*`、`Eff_Noise_*`、`Eye_E.png`、`Female_Face_Lightmap.png`、`Avatar_*_Model.fbx` 等；属于**角色材质与模型**，不是 UI，未纳入交付。
- `previews/Character_Albedo_Sheet.png` 已目视确认：画面是 8 位角色主贴图拼图（标题“绝区零 3.4.0 · 角色资源包”），属角色材质预览排版，不是《绝区零》任何界面 UI 素材，未纳入交付。

### 3.2 文件尺寸与可读性检查

**现有导出 PNG（166 张，全部为角色贴图）**：用纯标准库校验 PNG 签名、逐块 CRC、zlib 完整解压、非隔行扫描行过滤字节与预期解码长度（`validation_report.json → exports_review.png_readability`）。

| 指标 | 数值 |
|---|---:|
| 可读（通过） | **166 / 166** |
| 失败 | 0 |
| PNG 总字节 | 145,574,853 |
| 单文件最小 / 中位 / 最大字节 | 122 / 646,511 / 3,664,901 |
| 尺寸分布 | 2048×2048 ×77；256×256 ×45；1024×1024 ×31；16×16 ×8；512×512 ×3；128×128 ×1；32×32 ×1 |
| 颜色模式 | RGBA 8-bit ×166 |
| 与包内 `manifest.json` 的宽高/模式/字节比对 | 0 处不一致 |

说明：16×16（8 张，如 `Eye_E.png` 122 字节）与 32×32（1 张）是角色材质的小尺寸辅助贴图，**不是 UI 图标**。

**现有 FBX / OBJ**：

| 类型 | 数量 | 检查方式 | 结果 |
|---|---:|---|---|
| FBX | 8 | 文件头 `Kaydara FBX Binary` / `; FBX` | 8 / 8 通过 |
| OBJ | 18 | 统计 `v ` / `f ` 行并与 `manifest.json` 顶点/面数比对 | 18 / 18 通过，0 处不一致 |

**预览图**：`previews/Character_Albedo_Sheet.png`，1,441,277 字节，1660×1030，RGB 8-bit，完整解码通过。

**本次清单中的 Catalog 候选**：**无法做尺寸/可读性检查**——Catalog 只有名称、类型、容器、PathID、来源块，不含像素尺寸、图集切片、图像数据或文件路径；且没有任何一个候选有对应导出文件。`assets/` 下 UI 素材可读性检查结果为 **0 个文件 / 不适用**。

---

## 4. 三屏与共用组件分类口径

| 分组 | 代码 | 口径 |
|---|---|---|
| 街区 HUD | `street_hud` | 街区（MainCity / 六分街等可探索主城）场景上叠加的常驻 HUD：侧栏/快捷入口、任务与奖励提示、时间/交互提示、角色切换、聊天、拍照/相机设置界面等。 |
| Esc 主菜单 | `esc_main_menu` | 按 Esc 或菜单按钮打开的主菜单覆盖层：分页与角色切换动效、通用菜单选项、侧栏导航。索引中**没有**直接以 `MainMenu` / `EscMenu` 命名的条目。 |
| 活动总览与详情 | `activity_overview_detail` | 活动入口总览（Banner/海报、排期、活动列表/卡片/页签）与活动详情页（通用活动页模板、奖励弹窗/底板、页签按钮）相关的通用 UI。具体活动主题/玩法独立界面归入“待确认”。 |
| 共用组件 | `shared_components` | 跨界面复用的通用 UI 组件：`General*` 通用 UI 套件、通用按钮控制器、通用图集、UI 字体、UI Spine 立绘资源。 |

**可信度定义**：

- **高可信（high）**：名称同时具备三屏专属标识与 UI 语义，且类型属于 UI 资产类型（Sprite / Texture2D / TextAsset / Animator / AnimationClip / Material / Font）。仍只表示“索引命名高度可信”，**不代表已导出，也不代表 prefab 引用已验证**。
- **待确认（to_confirm）**：名称/类型与 UI 或活动相关，但屏幕归属、页面位置（总览 vs 详情 vs 子活动 vs 局内）或是否属于三屏存在歧义，必须导出后结合 prefab/引用关系核验。

资产类别（`category`）：`icon` 图标、`poster_banner` 海报/横幅、`panel_background` 底板/背景/面板、`button_tab` 按钮/页签、`card_list` 卡片/列表/奖励、`text_label` 文字/标签/标题、`illustration` 插画/内容图、`sprite_atlas` 图集贴图（sactx）、`ui_spine` UI Spine、`motion` UI 动效（AnimationClip）、`ui_controller` UI 控制器（Animator）、`ui_material` UI 材质/特效、`font` 字体、`other` 其他 UI 元素。

---

## 5. 各分类数量

### 5.1 总览

| 分组 | 唯一候选条目 | 高可信 | 待确认 | 覆盖原始索引行 |
|---|---:|---:|---:|---:|
| 街区 HUD (`street_hud`) | 579 | 141 | 438 | 827 |
| Esc 主菜单 (`esc_main_menu`) | 123 | 15 | 108 | 618 |
| 活动总览与详情 (`activity_overview_detail`) | 3,470 | 385 | 3,085 | 4,174 |
| 共用组件 (`shared_components`) | 610 | 352 | 258 | 9,235 |
| **合计** | **4,782** | **893** | **3,889** | **14,854** |

> 原始索引行（14,854）远大于唯一条目（4,782），主要因为通用 `Animator`（如 `BackBtn`、`CloseBtn`、`OKBtn`、`TabBtn`）在数千个块中重复出现；按 `(type, name)` 去重后每个名称只计 1 条。

### 5.2 分组 × 类型（唯一条目）

| 分组 | Sprite | Texture2D | AnimationClip | Animator | Material | TextAsset | Font | 合计 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 街区 HUD | 183 | 124 | 238 | 0 | 34 | 0 | 0 | 579 |
| Esc 主菜单 | 66 | 23 | 27 | 3 | 4 | 0 | 0 | 123 |
| 活动总览与详情 | 1,202 | 1,232 | 875 | 27 | 103 | 31 | 0 | 3,470 |
| 共用组件 | 9 | 87 | 150 | 113 | 113 | 108 | 30 | 610 |

### 5.3 分组 × 类别（唯一条目）

| 类别 | 街区 HUD | Esc 主菜单 | 活动总览与详情 | 共用组件 |
|---|---:|---:|---:|---:|
| 图标 icon | 49 | 41 | 168 | 0 |
| 海报/横幅 poster_banner | 4 | 0 | 54 | 0 |
| 底板/背景/面板 panel_background | 34 | 36 | 601 | 15 |
| 按钮/页签 button_tab | 0 | 5 | 60 | 0 |
| 卡片/列表/奖励 card_list | 1 | 0 | 204 | 0 |
| 文字/标签/标题 text_label | 2 | 0 | 21 | 0 |
| 插画/内容图 illustration | 0 | 0 | 398 | 0 |
| 图集贴图 sprite_atlas | 5 | 7 | 92 | 22 |
| UI Spine | 0 | 0 | 31 | 163 |
| UI 动效 motion | 238 | 27 | 875 | 150 |
| UI 控制器 ui_controller | 0 | 3 | 27 | 113 |
| UI 材质/特效 ui_material | 34 | 4 | 103 | 113 |
| 字体 font | 0 | 0 | 0 | 30 |
| 其他 UI 元素 other | 212 | 0 | 836 | 4 |

### 5.4 规则级数量（便于 Codex 抽样）

**街区 HUD（579）**

| 规则 | 可信度 | 条目 | 说明 |
|---|---|---:|---|
| `STREET-HUD-INTERACT` | 高 | 10 | `MainCityInteract_*` 底板/遮罩/文字/交互动效 |
| `STREET-HUD-SIDEBAR` | 高 | 29 | `MainCitySidebar*` 侧栏/挂件/活动挂件动效与材质 |
| `STREET-HUD-MISSIONTIPS` | 高 | 30 | `MainCityMissionTips*` / `PageMissionTips*` / `RewardTips*` |
| `STREET-HUD-TIME` | 高 | 17 | `MainCityTimePanel*` / `MainCityMenuTime*` / `MenuInteracting*` |
| `STREET-HUD-MENU` | 高 | 7 | `MainCityMenuActivity*` / `MainCityMenuBtnFadeIn` / `MainCityMenuInAction*` |
| `STREET-HUD-CONTROL` | 高 | 13 | `MainCityControlBG`、`MiniMenu*`、拍照设置与相机控制面板 |
| `STREET-HUD-MAINCITY-OTHER` | 高 | 33 | 角色切换、聊天面板、返回/消息按钮、图标材质、RevivalEFIcon 等 |
| `STREET-HUD-CHANGE-ICON` | 高 | 1 | `IconMainCityChange` |
| `STREET-HUD-SWITCHROLE-ATLAS` | 高 | 1 | `MainCitySwitchRole_Packer` 图集 |
| `STREET-TC-URBANMAP` | 待确认 | 249 | `UrbanMap*` 城市地图页 HUD，可能由街区打开但属地图界面 |
| `STREET-TC-MAINCITY-MISC` | 待确认 | 143 | `MainCity*` 其余 UI 相关（拍照/相机/小游戏页/场景入口图标等） |
| `STREET-TC-INTERACT` | 待确认 | 38 | `IconInteract*` 与 `IconInteracting_Packer` 图集 |
| `STREET-TC-BOTTLE` | 待确认 | 6 | `3.1_MainCity_BottleIcon*` 活动道具图标 |
| `STREET-TC-ROLEHUD` | 待确认 | 2 | `sactx-...-RoleHUD-*` 角色状态 HUD 图集 |

**Esc 主菜单（123）**

| 规则 | 可信度 | 条目 | 说明 |
|---|---|---:|---|
| `MENU-HIGH-MAINCITYMENUS` | 高 | 15 | 9 条 `MainCityMenus*` 动效 + 6 张 `MainCityMenus_Packer` 图集贴图 |
| `MENU-TC-SIDEBAR` | 待确认 | 79 | `SideBar*` 侧栏导航（Bag/Equip/Team/Shop/Archives 等图标、底板、动效） |
| `MENU-TC-INLEVELPAUSE` | 待确认 | 12 | `InLevelPause*` 局内暂停/设置对话框动效 |
| `MENU-TC-PAUSEBTN` | 待确认 | 7 | `PauseBtn` / `Btn_Pause` / `IconPauseBtn*` |
| `MENU-TC-ICONMENU` | 待确认 | 5 | `IconMenu*` 菜单图标 |
| `MENU-TC-MENUPANEL` | 待确认 | 4 | `MenuIcon` / `MenuPanelIcon` / `MenuPanelBtn` |
| `MENU-TC-MENUATLAS` | 待确认 | 1 | `sactx-...-IconMenusOption_Packer` 菜单选项图标图集 |

**活动总览与详情（3,470）**

| 规则 | 可信度 | 条目 | 说明 |
|---|---|---:|---|
| `ACT-HIGH-GENERALIMG` | 高 | 222 | `ActivityGeneralImg*`（111 对 Sprite/Texture2D）活动通用内容图/插画 |
| `ACT-HIGH-BANNER` | 高 | 54 | `ActivityBanner*`、`ActivityHaruMasaBanner*`、`ActivityArpeggioBanner` 等海报/横幅（27 对） |
| `ACT-HIGH-ICON` | 高 | 31 | `ActivityIcon*`、`IconActivity*` 活动图标 |
| `ACT-HIGH-REWARD` | 高 | 27 | 活动奖励弹窗/底板、奖励页签控制器、日历按钮、`ActivityNewReward` 材质 |
| `ACT-HIGH-SERIES` | 高 | 20 | `ActivitySeries*` 卡片/底板/图集 |
| `ACT-HIGH-GENERALBTN` | 高 | 10 | `ActivityGeneralBtn*` 按钮底板/箭头 |
| `ACT-HIGH-NORMALPAGE` | 高 | 7 | `ActivityNormalPage/Content/RewardList*` 通用活动详情页模板动效 |
| `ACT-HIGH-SCHEDULE` | 高 | 5 | `ActivitySchedule*` 排期动效与图集 |
| `ACT-HIGH-ATLAS` | 高 | 4 | 通用 `Activity_Packer` 图集贴图 |
| `ACT-HIGH-TABBg` | 高 | 3 | `ActivityTabBg01-03` 页签底板 |
| `ACT-HIGH-BG` | 高 | 2 | `ActivityBg01` 背景底板 |
| `ACT-TC-ACTIVITY-RELATED` | 待确认 | 3,085 | 其余 `Activity*` / 活动主题与子玩法 UI、Spine、事件相关条目 |

**共用组件（610）**

| 规则 | 可信度 | 条目 | 说明 |
|---|---|---:|---|
| `SHARED-GENERAL-KIT` | 高 | 249 | `General*` / `Genetal*` 通用套件（150 动效、48 控制器、36 材质、13 底板、2 其他） |
| `SHARED-GENERIC-BTN-ANIMATOR` | 高 | 65 | 通用按钮/页签 Animator（`BackBtn`、`CloseBtn`、`OKBtn`、`TabBtn*`、`GeneralBtn*` 等） |
| `SHARED-FONT` | 高 | 30 | Catalog 中全部 30 个唯一 Font 名称（如 `SourceHanSansCN-Heavy`、`ZZZBangBooCode-A`、`MedalUI`） |
| `SHARED-GENERIC-ATLAS` | 高 | 8 | `General_Packer`、`GeneralBtnIcon_Packer`、`GeneralItemTips_Packer`、`BtnBg` 图集 |
| `SHARED-TC-UISPINE` | 待确认 | 231 | `UISpine*` 立绘 Spine（108 TextAsset atlas/skel + 55 Texture2D + 68 Material） |
| `SHARED-TC-GENERIC-ATLAS` | 待确认 | 14 | `BuffIcon`、`IconGeneralBuff_Packer`、`FullScreen_Packer`、`NewHint`、`Timer`、`LevelBtn` 图集 |
| `SHARED-TC-UI-KIT` | 待确认 | 13 | `UIMask` / `UISprite` / `UI_Add` / `UI_Desaturate` / `UI_ColorBtnLight` / `UI_OutlineEx*` |

### 5.5 高可信示例与待确认示例

- **街区 HUD 高可信示例**：`Sprite:MainCityInteract_Bg`、`Sprite:MainCityInteract_Mask`、`Sprite:MainCityInteract_Text`、`Sprite:MainCityControlBG`、`Sprite:IconMainCityChange`、`Texture2D:sactx-512x128-DXT5-MainCitySwitchRole_Packer-c435bc98`、`AnimationClip:MainCitySidebarStoreDialogFadeIn`、`AnimationClip:MainCityMissionTipsRowFadeIn`。
- **Esc 主菜单高可信全部 15 条**：6 张 `sactx-*-MainCityMenus_Packer-*` 贴图 + 9 条 `MainCityMenus*` 动效（`MainCityMenusBtnLoop`、`ChangeListFadeIn/Out`、`ChangeRoleBMFadeIn/Out`、`PageFadeIn/Out`、`RoleUIHideFadeIn/Out`）。
- **活动总览与详情高可信示例**：`Sprite:ActivityBanner3.1_01`、`Sprite:ActivityGeneralImg169`、`Sprite:ActivityIcon_Task`、`Sprite:ActivityTabBg01`、`Texture2D:sactx-1024x1024-DXT5-ActivitySchedule_Packer-60980bce`、`Sprite:ActivitySeriesCard2`、`AnimationClip:ActivityNormalPageFadeIn`、`Sprite:ActivityRewardDialogBg`。
- **待确认重点**：`SideBarPress_IconBag` / `SideBar_IconTeam` / `SideBarBg*`（疑似主菜单侧栏，但同块混有拍照/小游戏组件）；`UrbanMapHUDBg` / `UrbanMapDetail0_*`（地图界面 HUD，249 条）；`IconInteracting*`（交互提示，38 条）；`InLevelPause*`（局内暂停，12 条）；`ActivityNormal*` 之外的大量具体活动玩法 UI（如 `ActivityHotPot*`、`ActivityFish*`、`ActivityDetective*`、`ActivityCameraPhotoImg*` 等，3,085 条）；`UISpine*`（231 条立绘 Spine）。

清单中每条都带 `rule_id`、`reason`、`source_blocks`、`instances`（source/container/path_id）及 `exported=false`，可按规则筛选抽查。

---

## 6. 去重规则

- **唯一键**：`(type, name)`。同一类型同名合并为一个清单条目；**不同类型同名（如 `Sprite:X` 与 `Texture2D:X`）保留为两条**；不同尺寸/哈希的 `sactx` 图集贴图保留为不同条目。
- **原始行数**：`catalog_entries` 记录该 `(type, name)` 在 Catalog 中出现的原始行数。
- **定位实例**：`instances` 按 `(source 资源块, container, path_id)` 去重，保留所有可定位坐标；`source_blocks` 为去重后的块文件名列表；`unique_location_count` 为去重定位数。
- **汇总口径**：报告与 `summary` 中的“唯一候选条目”均按 `(type, name)` 去重；同时单列“覆盖原始索引行数”（14,854）避免读者误以为 14,854 是独立资源数。
- **导出状态**：不因 Catalog 条目存在而设置导出状态；所有条目 `exported=false`、`exported_path=null`、`exported_file_exists=false`。

Catalog 层面：663,924 原始行去重为 434,025 个 `(type, name)` 对；例如 `Animator:BackBtn` 等通用按钮在大量资源块中重复出现，是候选原始行数（14,854）远超唯一条目数（4,782）的主因。

---

## 7. 误匹配风险与排除记录

脚本在分类前执行 15 条互斥排除规则（先命中先排除），并把统计与样本写入 `ui_manifest.json → excluded_summary`。**被排除条目不计入清单，更不计作导出文件。**

| 排除规则 | 原始行 | 唯一 type+name | 主要类型 | 风险说明与示例 |
|---|---:|---:|---|---|
| `EX-3D-MESH` | 7,645 | 6,438 | Mesh | 3D 网格不是 2D UI；如 `MainCity_Prop_404Screen_01`、`Activity*_Object_*`、`UrbanMapHUDPathGuideMesh`。 |
| `EX-3D-WORLD` | 5,237 | 4,489 | Texture2D 3,449 / Material 1,755 / Sprite 33 | 3D 场景/建筑/地面/载具/室内/屏幕/贴花；如 `MainCity_Building_*`、`MainCity_Ground_*`、`MainCity_Prop_*`、`Activity*_Object_MainCity_*`、`MainCity_MachineScreen_*`。 |
| `EX-OUT-OF-SCOPE` | 5,230 | 3,417 | AnimationClip 3,639 / Animator 1,547 / TextAsset 44 | NPC/角色/怪物/设备/场景动画与数据；如 `NPC_*_Ani_MainCity_*`、`Avatar_*`、`Device_*`。 |
| `EX-TV-EVENT` | 1,920 | 1,822 | Texture2D 1,808 / Sprite 85 / Material 22 / TextAsset 5 | 最危险的“event/图标”误匹配：`EventIcon*`（1,375 行 / 1,300 唯一）、`EventState*`（224 / 205）、`EventVideo*`（230 / 228）、`EventEState*`（27）、`IconEvent*`（60 / 58）、`TV_Event*` 等，实为空洞 TV 玩法棋盘图标/状态/视频与数据，不是活动总览海报。 |
| `EX-3D-SCENE-ANIM` | 1,829 | 258 | Animator 1,765 / AnimationClip 64 | 3D 场景对象控制器与动画；如 `Activity*_Object_MainCity_*`、`MainCity_Prop_*_Transform`、`Eff_*`、`TL_*`。 |
| `EX-GAMEPLAY-DATA` | 1,158 | 1,050 | TextAsset 1,158 | 非 UI 数据：`ActivityBattleAbility_*`、`EventData_*`、`Assets_Scenes_*`、`*_Info`、`.human`/`.cloth` 等；只保留 UI Spine `.atlas/.skel`。 |
| `EX-COMBAT-HUD` | 412 | 344 | Sprite 165 / AnimationClip 137 / Texture2D 82 | 局内战斗或小游戏 HUD，不是街区 HUD：`InLevelMonsterHud*`、`InLevelUpToolbar*`、`MonsterHud*`、`SkillBtnHud*`、`PinballInHud*`、`BallGameHud*`、`HSR_Hud*`、`SummerTideHud*`。 |
| `EX-CHARACTER-ANIM` | 379 | 358 | AnimationClip 379 | 角色/怪物/邦布动作（`*_Ani_*`、`Avatar_*`、`Monster_*`、`Eff_*`）。 |
| `EX-TUTORIAL` | 164 | 164 | Sprite 82 / Texture2D 82 | 教学引导图（`TutorialActivityCinema_*`、`Tutorial_ActivityCombatPause_*` 等），不属于三屏 UI。 |
| `EX-3D-MATERIAL` | 141 | 126 | Material 141 | 非 UI 的三维材质；如角色/场景材质。 |
| `EX-CALLINGCARD` | 128 | 124 | Sprite 64 / Texture2D 64 | `ImgCardEvent*`、`ImgCardActivityCollaboration*`、`Callingcard*`。同块含 `ImgCardBirthday01`、`ImgCardRole*`、`ImgCardPS5Blank`，是名片/展示卡，不是活动总览卡片。 |
| `EX-OTHER-MENU` | 118 | 80 | AnimationClip 44 / Sprite 33 / Texture2D 23 / Material 18 | 咖啡店/餐馆/街机/联动/活动准备菜单：`Menu`、`MenuBG*`、`Menu_Bg*`、`MenuStick_*`、`MenuTV_*`、`TriDiceOracleMenu*`、`ArcadeMenu*` 等。 |
| `EX-POSTER-PROP` | 88 | 81 | Texture2D 66 / Sprite 12 / Material 10 | 3D 场景海报/贴花/道具：`Common_Prop_Poster_*`、`Decal_Poster_*`、`MainCity_Prop_404Poster_*`、`poster02/03/04`（VHS/Zenkov 陈列）、`posterminal*`（道具图标，非海报）。 |
| `EX-BATTLEPASS` | 21 | 20 | TextAsset 7 / Texture2D 6 / Material 4 / Sprite 4 | 战令侧栏 Spine/UI（`BPSidebar*`、`SideBarBattlePass*`），不属于三屏。 |
| `EX-PHOTO-LUT` | 12 | 12 | Texture2D 12 | 街区拍照滤镜 LUT（`MainCityPhoto_LUT_*`），是渲染调色贴图，不是可读 UI 控件。 |

**重点误匹配证据与残余风险**：

1. **`EventIcon*` / `EventState*` 不是活动总览**：共约 1,900 行被 `EX-TV-EVENT` 排除；它们服务于空洞 TV 棋盘事件。若只按 `Event` 关键词提取，会把数千张 TV 图标误当活动海报。
2. **`Menu` / `MenuBG` 不是 Esc 主菜单**：通过同块邻近资源核实——`Menu`（Sprite，块 `1777647222.blk`）同块有 `Knife`、`Fork`、`Tablecloth2`、`Flower`；`MenuBG`/`MenuBG01-03`（块 `2687808274.blk`）同块有 `IconCoffe_*`、`CofeLogo01`、`FrameCafeBar`、`BossChallenge*`；`Menu_Bg*`（块 `3084514553.blk`）同块有 `OverlordFeastPrep*`、`BoardPaper02`。均为餐厅/咖啡店/活动准备菜单，已排除。
3. **`Main_Activity_*` 不是主活动总览**：同名族同块（`598235217.blk`）为 `ZenkovGuide*`、`ZenkovRandomEventInfoTabBtn*`，属特定活动玩法页，因此仅列为活动“待确认”。
4. **`SideBar*` 的两面性**：Icon 命名（`SideBar_IconBag/Equip/Team/Shop/Archives/...`）与主菜单侧栏高度吻合，但同块也出现 `MainCityPhoto_Packer`、`RoulettPanel*`、`Pose01` 等拍照/小游戏组件；同时 `MainCitySidebar*` 明确是街区 HUD 侧栏。为避免误判，`SideBar*` 整体列为 Esc 主菜单待确认（79 条），`MainCitySidebar*` 列为街区 HUD 高可信（29 条）。
5. **`MainCityMenus*` 仅是“最接近”的 Esc 主菜单候选**：索引无 `MainMenu`/`EscMenu` 命名；`MainCityMenus_Packer` 图集与 `PageFadeIn`/`ChangeRole`/`RoleUIHide` 动效命名支持其为多页主菜单，但仍需 prefab 引用验证。
6. **Activity 待确认量很大（3,085 条）**：`Activity*` 中大量条目属于具体活动玩法页/主题美术（火锅、钓鱼、侦探、摄影、音游等）或活动专属 Spine；高可信仅覆盖通用总览/详情外壳（Banner、GeneralImg、Tab、Series、Schedule、NormalPage、Reward 等）。不能把全部 `Activity*` 都当成活动总览与详情。
7. **`ActivityGeneralImg*`（111 对）与 `ActivityBanner*`**：命名明确指向活动通用图与横幅，但具体出现在总览轮播、详情头图还是子活动内页，索引无法区分；作为高可信跨“总览/详情”共享候选保留，页面位置待导出核验。
8. **正则子串陷阱**：`hud` 会命中 `hudie（蝴蝶）`、`hudiejie`、`*_thud（拟声）`、`SHUdARK`；`poster` 会命中 `posterminal*`（道具）、3D 海报贴花；`Activity` 会命中角色动作 `Ani_Activity_*`。本脚本不直接按裸子串判定，而使用锚定/语义规则与类型约束，并在排除统计中留样。
9. **角色材质不是 UI**：现有 166 张 PNG 全部为角色贴图，`Eye_E.png` 等极小尺寸文件易被误当 UI 图标，实际是角色材质辅助贴图；未纳入交付。

---

## 8. 明确缺口

1. **没有 UI 导出文件**：素材包不含任何已导出的 UI 图标、底板、海报、字体文件或 Spine 运行时文件；本次 **0 个可用 UI 素材**，`assets/` 仅占位说明。
2. **Catalog 无像素数据与尺寸**：索引只有 5 个文本字段，无法得到宽高、格式、图集区域或缩略图，无法对 4,782 个候选做文件尺寸/可读性检查。
3. **无 prefab / GameObject / MonoBehaviour 关系**：`catalog_relevant.jsonl.gz` 已剔除 1,044 万条 MonoBehaviour；不能确认控件层级、屏幕归属、引用关系与 SpriteAtlas 打包区域。
4. **无 SpriteAtlas 切片映射**：`sactx-*` 只是打包贴图名，不知道包含哪些 Sprite 区域；单独导出无法还原为可用图标/底板。
5. **无直接 `MainMenu` / `EscMenu` 命名**：Esc 主菜单仅 15 条高可信 `MainCityMenus*` 候选，其余 108 条需核验；若实际项目使用不同的内部命名（如 `MainCityMenus` 之外的 UI 模块），本次可能漏检。
6. **活动总览与详情边界未验证**：3,085 条活动待确认条目中混杂总览、详情、子活动玩法与活动 Spine，需 prefab 才能确定。
7. **未覆盖 MonoBehaviour/GameObject 命名**：若 UI 控件仅以 GameObject/MonoBehaviour 名称存在而 2D Sprite/Texture 使用无语义名字（如 `UISprite`、`Circle90`、`Bg01`），本清单无法关联到三屏。
8. **未执行导出能力**：按任务边界，本次不处理游戏安装包、`.blk`、受保护内容或加密容器，故不能通过 AnimeStudio/FixRunner 实际导出 UI 素材。

---

## 9. 复现方法与验收入口

### 9.1 运行脚本

本机可用 Blender 5.2 自带 Python 3.13（脚本仅依赖标准库，无第三方包）：

```powershell
& 'D:\Blender Foundation\Blender 5.2\5.2\python\bin\python.exe' `
  'D:\UE-Portfolio\output\DeepSeek-UI\extract_ui_manifest.py'
```

可选参数：`--package-root <素材包根>`、`--out-dir <输出目录>`、`--catalog <catalog_relevant.jsonl.gz>`。默认只读 `D:\UE-Portfolio\ZZZ-Extraction`，只写脚本所在目录（即 `D:\UE-Portfolio\output\DeepSeek-UI`）。

预期 stdout 摘要：

```json
{
  "catalog_entries_scanned": 663924,
  "candidate_unique_items": 4782,
  "candidate_raw_entries_covered": 14854,
  "by_group": {"street_hud": 579, "esc_main_menu": 123, "activity_overview_detail": 3470, "shared_components": 610},
  "by_group_and_confidence": {
    "street_hud": {"high": 141, "to_confirm": 438},
    "esc_main_menu": {"high": 15, "to_confirm": 108},
    "activity_overview_detail": {"high": 385, "to_confirm": 3085},
    "shared_components": {"high": 352, "to_confirm": 258}
  },
  "exports_ui_candidates_found": 0,
  "exports_png_ok": "166/166"
}
```

脚本不包含当前时间戳，输入文件 SHA-256 固定，连续两次运行 `ui_manifest.json`、`ui_manifest.csv`、`validation_report.json` 哈希一致（已实测）。若素材包或规则变更，需重新以本脚本生成并更新本节哈希。

### 9.2 建议 Codex 独立抽查步骤

1. **确认没有 UI 导出文件**：检查 `ZZZ-Extraction/Exports` 只有 8 个角色目录与 192 个文件；用脚本或 `validation_report.json` 核对 166 PNG 全部可读、0 个 UI 文件名命中、`assets/` 只有说明文件；确认 `ui_manifest.json` 中所有 `exported=false`。
2. **复跑脚本比对哈希**：运行 9.1 命令后比对三个生成文件的 SHA-256 与第 1 节一致；确认没有向素材包或 `Portfolio/` 写入。
3. **抽查高可信条目**：例如 `ui_manifest.json` 搜索 `MainCityInteract_Bg`、`MainCityMenus_PageFadeIn`、`ActivityBanner3.1_01`、`ActivityNormalPageFadeIn`、`ActivityGeneralImg169`、`sactx-1024x1024-DXT5-ActivitySchedule_Packer-60980bce`，核对 `group / confidence / category / rule_id / reason / instances / exported=false`。
4. **抽查误匹配排除**：在 `excluded_summary` 中核对 `EX-TV-EVENT`（`EventIcon*`/`EventState*`）、`EX-OTHER-MENU`（`Menu`/`MenuBG`）、`EX-CALLINGCARD`（`ImgCardEvent*`）、`EX-POSTER-PROP`（`*_Prop_Poster_*`）；确认它们不在 `items` 中。
5. **核对数量与去重**：`ui_manifest.csv` 应有 4,782 条数据行 + 1 行表头；`summary.unique_items=4782`、`catalog_entries_covered=14854`；对同一 `(type, name)` 不应出现重复行；同名不同 `type`（Sprite/Texture2D）应各占一行。
6. **抽查待确认边界**：`SideBar*`（79 条，Esc 待确认）、`UrbanMap*`（249 条，街区待确认）、`items` 中的 `ACT-TC-ACTIVITY-RELATED`（3,085 条）可各抽 3–5 条核对 `reason` 与 `rule_id` 是否符合口径。
7. **可读性复核**：查看 `validation_report.json` 的 `exports_review.png_readability`（166/166，尺寸分布）、`fbx_readability`（8/8）、`obj_readability`（18/18）、`manifest_consistency.mismatches=[]`、`previews_review`（角色预览拼图非 UI）。

---

## 10. 结论

- **素材提取结论**：未完成实际 UI 素材提取；素材包内 **0 个可用 UI 素材文件**，未以角色材质冒充 UI。
- **清单结论**：已从现成 Catalog 索引筛选出 **4,782 个唯一候选条目**（覆盖 14,854 条原始索引行），其中 **高可信 893 条、待确认 3,889 条**，全部明确标记 `exported=false`，仅作后续导出与验收的索引清单，**严禁计作已导出文件**。
- **下一步前提**：要得到真正可用的街区 HUD / Esc 主菜单 / 活动总览与详情 UI 素材，需要另行在允许范围内基于游戏块或 UI prefab/bundle 进行导出，并补齐 SpriteAtlas 切片、prefab 引用与尺寸信息；本任务范围内不执行该步骤。
