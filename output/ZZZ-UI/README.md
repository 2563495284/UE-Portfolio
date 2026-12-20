# 绝区零三屏 UI 素材实际提取报告（REA + AnimeStudio）

> **本次已从本机《绝区零》CNPRODWin 3.4.0 资源块实际导出 UI 视觉资源。**
> 输出目录：`D:\UE-Portfolio\output\ZZZ-UI\`
> 共导出 **3,093 个独立文件，990,577,323 字节（约 944.6 MiB）**；另组装 **69 套完整 Spine 目录**（含页面贴图副本）并生成高可信预览页 `gallery.html`。总输出目录约 1.15 GB。
> 仅 **2 个字体**（`ComNumNormalFont`、`SPNumFont`）被 AnimeStudio 判定为不可提取；其余 3,095 个视觉候选中 3,093 个成功导出。
> 原始素材包 `ZZZ-Extraction`、`Portfolio` 工程、游戏安装目录与既有 `output/DeepSeek-UI` 交付物均未修改；未提交 Git。

---

## 1. 交付物

| 路径 | 大小 | 说明 |
|---|---:|---|
| `extracted/` | 3,300 文件 / 1,141.2 MB | 按 `分组/类型` 存放的导出素材（3,093 个原始导出文件 + 207 个 Spine 组装副本） |
| `extraction_manifest.json` | 3,881,060 字节 | 机器可读清单：每个导出文件的名称、类型、分组、可信度、类别、源块、尺寸、字节、SHA-256、可读性校验结果，以及缺失清单 |
| `extraction_manifest.csv` | 1,068,344 字节 | 精简表格（UTF-8 with BOM，3,093 行数据 + 表头） |
| `extraction_summary.json` | 1,787 字节 | 汇总统计（分组/类型/可信度/类别/缺失/Spine） |
| `spine_bundles.json` | 52,082 字节 | 69 套 Spine 组装索引（atlas / skel / 页面贴图对应关系） |
| `gallery.html` | 146,114 字节 | 高可信素材离线预览（401 张高可信 PNG 懒加载 + 高可信字体/Spine 链接） |
| `extract_ui_assets.py` | 47,636 字节 | 可复现提取脚本（仅用 Python 标准库；调用 REA 核验过的 AnimeStudio 修补副本） |
| `extraction_logs/` | 10 个日志 | 4 个批量导出日志 + 6 个缺失条目重试日志 |
| `rea_evidence/` | 9 个文件 | REA 7.2.0 对修补后 CLI 与核心库的只读检查证据及 `rea_summary.json` |
| `README.md` | 本文件 | 中文提取报告 |

> 重新运行脚本时 `run_id`/`elapsed_seconds` 会变化；`extracted/` 文件内容与命名确定。`extraction_manifest.json` 当前 SHA-256：`15ca2ec7ffe313b13b4e6ba6a18b58a8eb01d25d6ff38bee97e0c191ce70f2c5`。

---

## 2. 方法：REA 核验 + AnimeStudio 实际导出

### 2.1 REA 只读核验（rea 7.2.0）

使用 `rea inspect-managed-artifact` / `rea inspect-managed-members` 检查工作区私有修补副本 `_work/AnimeStudio-DepFix/AnimeStudio.CLI.dll`（SHA-256 `20dad18880b032ed10222d20b20048fd87bd18db5732e9004f98372259da7ab6`）与 `AnimeStudio.dll`（SHA-256 `beedc25cfb433e4b20a33a411842e7ac06dec730c21b1c62e6fd80324e6f2f30`，原安装未动）。证据保存在 `rea_evidence/`：

| 证据文件 | REA Evidence ID | 核验事实 |
|---|---|---|
| `members-cli-options.json` | `ev_54c7ce3a055fa06d7ce108268ccd480578ee37f4d76d27382338a3baee1b8527` | `AnimeStudio.CLI.Options` 声明 `TypeFilter`/`NameFilter`/`ContainerFilter`/`MapOp`/`MapName`/`AssetExportType`/`GroupAssetsType`/`Input`/`Output` 等属性，对应 `--types/--names/--containers/--map_op/--map_name/--export_type/--group_assets` |
| `members-cli-mapop.json` | `ev_3e0028b8a736ce236897213c874000602a018dee3a067a65d4dc238347f6a9ad` | `MapOpType` 常量：`None=0, Load=1, CABMap=2, AssetMap=4, Both=8, All=9` |
| `members-cli-studio.json` | `ev_3206023074b4e83048213009022bdf5817f8b7cec8a554072de9b0742893c503` | `AnimeStudio.CLI.Studio` 声明 `BuildAssetData`、`ProcessAssetData`、`ExportAssets(string, List<AssetItem>, AssetGroupOption, ExportType)` 等 24 个方法 |
| `members-core-exportflags.json` | `ev_58b6f517389033e65a7fd819c917161400fbeb04edbc386f71f6609371b75a07` | `ExportType`：`Convert=0, Raw=1, Dump=2, JSON=3`；`AssetGroupOption`：`ByType=0, ByContainer=1, BySource=2, None=3`；`TypeFlags.SetTypes/CanExport/CanParse` |
| `members-core-assetshelper.json` | `ev_bd3e62a8cb01d6a95263934f8c944b969f570016c1b11d5b86d9e6c75a9d104d` | `AssetsHelper.LoadCABMapInternal(string)`、`BuildCABMap`、`DumpCABMap`、`ParseAssetMap` 等声明 |
| `patched-cli-artifact.json` | — | 确认私有副本 PE/CLI 身份、哈希与程序集元数据 |

结合工作区既有 REA 结论（`ZZZ-Extraction/evidence/REA_FINDINGS.md`）：原版 CLI 在 `--map_op CABMap,Load` 时分支写反，会重建 CABMap 且不启用依赖解析；私有副本把单个 `brfalse.s` 改为 `brtrue.s` 后，`CABMap,Load` 会先加载既有 `_work/Maps/zzz_assets.bin` 并开启 `ResolveDependencies`，然后继续执行导出。**原 AnimeStudio 安装未修改。**

### 2.2 AnimeStudio 导出参数与流程

- 工具：`D:\UE-Portfolio\ZZZ-Extraction\_work\AnimeStudio-DepFix\AnimeStudio.CLI.exe`（修补副本），工作目录 `_work`，只读加载 `Maps/zzz_assets.bin`（837,001 条 CAB 记录，`baseFolder` 指向游戏 `StreamingAssets\Blocks`）。
- 选择输入：以 `output\DeepSeek-UI\ui_manifest.json` 为索引，取全部视觉类型条目（`Sprite`/`Texture2D`/`Font`/`TextAsset`）共 **3,095 条**，对应 **333 个源 `.blk` 块**（合计 1,537,857,793 字节）。
- 批量处理：将每批所需源块复制到输出目录下的临时 staging 文件夹（不写游戏目录），通过文件夹输入让 AnimeStudio 每批只加载一次 CABMap，处理完立即删除 staging；共 4 批，耗时 301 秒。游戏安装目录全程只读。
- 核心参数：
  ```
  AnimeStudio.CLI.exe <staging_dir> <raw_out_dir>
    --game ZZZ --map_op CABMap,Load --map_name zzz_assets
    --types Texture2D Sprite Font TextAsset
    --names "^(?:\s*(?:name1|name2|...)\s*)$"
    --export_type Convert --group_assets ByType --logger_flags Info
  ```
- 导出行为实测与处理：
  - `Sprite`：导出裁剪后的单张 PNG（例如 `MainCityInteract_Bg` 224×250），适合直接当 UI 元件使用；
  - `Texture2D`：导出完整贴图 PNG（同例 224×268，含额外透明边），适合原始整图/图集；
  - 同名 `Sprite` 与 `Texture2D` 均保留，分放 `Sprite/` 与 `Texture2D/`；`sactx-*` 打包图集仅导出完整图集 PNG（无 SpriteAtlas 切片信息）；
  - `Font`：导出 `.otf` / `.ttf`；
  - `TextAsset`：AnimeStudio 在文件名后追加 `.txt`（如 `X.atlas.txt`），脚本已还原为原扩展名 `X.atlas` / `X.skel`；
  - `--names` 允许首尾空白，修复了游戏内实际名为 `Activityvictoria `（带尾随空格）的条目；
  - Windows 大小写不敏感导致同名仅大小写不同的 `SideBarPress_IconModification` 被跳过：脚本对缺失项用 `--map_op None` 逐源块回退重试，从 `2022514341.blk` 成功导出，并另存为 `SideBarPress_IconModification__case.png`（与 `SidebarPress_IconModification.png` 内容不同）。

### 2.3 最终目录组织

```
extracted/
  street_hud/
    Sprite/            # 183 个裁剪 UI 元件 PNG
    Texture2D/         # 124 个完整贴图/图集 PNG
    Spine/             # 无（该组此次无 Spine atlas）
  esc_main_menu/
    Sprite/            # 66
    Texture2D/         # 23（MainCityMenus_Packer 图集 + 菜单/暂停图标等）
  activity_overview_detail/
    Sprite/            # 1,202
    Texture2D/         # 1,232
    TextAsset/         # 31（15 套活动 Spine 的 atlas/skel）
    Spine/<name>/      # 15 套 Spine 组装目录（atlas + skel + 页面贴图）
  shared_components/
    Font/              # 28（9 OTF + 19 TTF）
    Sprite/            # 9
    Texture2D/         # 87
    TextAsset/         # 108（54 套 UISpine 的 atlas/skel，含额外 _body.skel）
    Spine/<name>/      # 54 套 UISpine 组装目录
```

每个 `Spine/<name>/` 目录已放好 `.atlas`、`.skel` 与该 atlas 首页引用的页面贴图 PNG，可直接连同 Spine 运行时导入。两处特殊处理：
- `ActivityNeighborGiftsspine.atlas` 第一行引用 `spine.png`，实际页面贴图为 `ActivityNeighborGiftsspine.png`，组装目录内已按 `spine.png` 复制（`page_remapped_from` 有记录）；
- `UISpine_Lindverne.atlas` 对应 `UISpine_Lindverne_body.skel`，已正确绑定，69 套 Spine 全部完整（`complete=true`）。

---

## 3. 各分类导出数量

### 3.1 分组 × 类型（实际导出文件）

| 分组 | Sprite | Texture2D | TextAsset | Font | 合计 | 高可信 | 待确认 | 字节 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 街区 HUD (`street_hud`) | 183 | 124 | 0 | 0 | 307 | 14 | 293 | 98.5 MB |
| Esc 主菜单 (`esc_main_menu`) | 66 | 23 | 0 | 0 | 89 | 6 | 83 | 4.5 MB |
| 活动总览与详情 (`activity_overview_detail`) | 1,202 | 1,232 | 31 | 0 | 2,465 | 358 | 2,107 | 709.0 MB |
| 共用组件 (`shared_components`) | 9 | 87 | 108 | 28 | 232 | 51 | 181 | 178.6 MB |
| **合计** | **1,460** | **1,466** | **139** | **28** | **3,093** | **429** | **2,664** | **990.6 MB** |

### 3.2 文件扩展名 / 体积

| 扩展名 | 数量 | 字节（约） | 说明 |
|---|---:|---:|---|
| `.png` | 2,926 | 922,997,057（923.0 MB） | Sprite 1,460 + Texture2D 1,466，全部 RGBA 8-bit |
| `.ttf` | 19 | 21.4 MB | 字体 |
| `.otf` | 9 | 26.6 MB | 字体 |
| `.atlas` | 69 | 0.4 MB | Spine atlas（15 活动 + 54 共用 UISpine） |
| `.skel` | 70 | 19.2 MB | Spine 骨骼（含 `UISpine_Lindverne_body.skel`） |
| **合计** | **3,093** | **990,577,323** | 不含 Spine 组装目录中的 207 个副本文件（150.6 MB） |

### 3.3 按素材用途类别（实际导出文件）

| 类别 | 数量 | 类别 | 数量 |
|---|---:|---|---:|
| 其他 UI 元素 `other` | 1,052 | 图标 `icon` | 258 |
| 底板/背景/面板 `panel_background` | 686 | 卡片/列表/奖励 `card_list` | 205 |
| 插画/内容图 `illustration` | 398 | UI Spine `ui_spine` | 194 |
| 图集贴图 `sprite_atlas` | 126 | 按钮/页签 `button_tab` | 65 |
| 海报/横幅 `poster_banner` | 58 | 字体 `font` | 28 |
| 文字/标签/标题 `text_label` | 23 | | |

### 3.4 三屏核心高可信条目示例

- **街区 HUD（14 个高可信）**：
  - `MainCityControlBG`（Sprite 2036×548 / Texture2D，街区 HUD 控制底板）
  - `MainCityInteract_Bg`（224×250）、`MainCityInteract_Mask`（214×236）、`MainCityInteract_Text`（284×40）
  - `IconMainCityChange`（58×38）、`MainCityRevivalEFIcon01`（28×28）、`MainCityRevivalEFIcon02`（44×26）
  - `sactx-512x128-DXT5-MainCitySwitchRole_Packer-c435bc98`（512×128 切换角色图集）
- **Esc 主菜单（6 个高可信，均由 MainCityMenus 系列导出）**：
  - `sactx-1024x1024-DXT5-MainCityMenus_Packer-3c44cd2b` / `-4d2d4770`
  - `sactx-512x1024-DXT5-MainCityMenus_Packer-*` 2 张、`sactx-512x512-DXT5-MainCityMenus_Packer-*` 2 张
  - 另导出待确认侧栏/菜单/暂停相关 **83 个**（`SideBar*` 图标与底板、`IconMenu*`、`MenuPanel*`、`PauseBtn`、`InLevelPause*` 贴图等）
- **活动总览与详情（358 个高可信视觉条目）**：
  - 54 个 Banner/海报（如 `ActivityBanner3.1_01` 852×162、`ActivityBanner2.3` 848×160、`ActivityArpeggioBanner`）
  - 222 个 `ActivityGeneralImg*` 通用活动内容图（111 对 Sprite/Texture2D，如 `ActivityGeneralImg169` 512×512）
  - 31 个 `ActivityIcon*`/`IconActivity*` 图标（如 `ActivityIcon_Task` 50×56）
  - 20 个 `ActivitySeries*` 活动系列卡片/底板（如 `ActivitySeriesCard2` 752×298）
  - 10 个 `ActivityGeneralBtn*` 按钮底板、7 个 `ActivityNormal*` 通用活动详情页动效相关图集等
  - 待确认 2,107 个（具体活动玩法/主题 UI、Spine 贴图等，按 `manifest` 中 `confidence=to_confirm` 区分）
- **共用组件（51 个高可信 + 181 待确认）**：
  - 28 个字体（如 `SourceHanSansCN-Heavy`、`SourceHanSerifCN-Heavy`、`HYWenHei-75W/85J`、`ZZZBangBooCode-A`、`MedalUI`、`Inter-Bold/Regular`、`Asap-Regular-ProGrids`）
  - `General*` 通用 UI 套件 Sprite/Texture2D（如 `GeneralBg`、`GeneralPageBG1/2`、`GeneralBtnIcon_Packer`、`General_Packer`、`BtnBg`）
  - 待确认：54 套 `UISpine*` 立绘 Spine（已组装完整）、通用图集 `BuffIcon`/`Timer`/`NewHint`/`LevelBtn` 等

---

## 4. 可读性、尺寸与一致性检查

### 4.1 PNG（2,926 张）

用标准库逐张校验：PNG 签名、块 CRC、zlib 完整解压、非隔行扫描行过滤字节、预期解码长度、宽高解析。

- **通过：2,926 / 2,926；失败：0**。
- 颜色模式：全部 RGBA 8-bit（`color_type=6, bit_depth=8`）。
- 尺寸：共 796 种宽高组合；最大边 4096；最小 8×8。常见尺寸：512×512 ×272、1024×1024 ×193、400×300 ×118、220×190 ×92、256×256 ×86、2048×2048 ×81、800×600 ×58、568×320 ×56、32×32 ×47。
- 字节：最小 97 B，中位 68,439 B，最大 17,060,176 B，合计 923.0 MB。
- 独立复核：磁盘文件路径与 `extraction_manifest.json` 完全一致（3,093/3,093），逐文件字节数与 SHA-256 0 处不一致。

### 4.2 字体（28 个）

- 28 / 28 文件头魔数有效：OTF（`OTTO`）9 个、TTF/TTC（`0x00010000`）19 个；合计 48.0 MB。
- 2 个源字体未能导出（见第 5 节）。

### 4.3 Spine（69 套）

- 导出 69 个 `.atlas` + 70 个 `.skel`（共用组件 108 个 TextAsset，活动 31 个 TextAsset）。
- 组装 69 套 `extracted/<group>/Spine/<name>/`，`spine_bundles.json` 中 `complete=true` **69 / 69**；页面贴图副本合计 150.6 MB（207 个文件）。
- `.atlas` 为文本格式、首页页面贴图均可定位；`.skel` 为二进制骨骼（含 4.3.23 版本标记等）。

---

## 5. 缺失、未导出类型与已知限制

### 5.1 选择 3,095 条，成功 3,093 条，缺失 2 条

| 缺失项 | 类型 | 分组 | 原因 |
|---|---|---|---|
| `ComNumNormalFont` | Font | 共用组件 | AnimeStudio 转换器日志：`Nothing exported. 2 assets skipped (not extractable or files already exist)`；在两个源块（`1014367916.blk`、`1874982280.blk`）和 `--map_op None` 单块重试下均无法提取，判定为 `not_extractable_by_anime_studio` |
| `SPNumFont` | Font | 共用组件 | 同上 |

这两项已在 `extraction_manifest.json → missing` 中记录，不计入 3,093 个已导出文件；日志见 `extraction_logs/retry_02*.log`、`retry_03*.log`。

### 5.2 未导出的非视觉类型

`DeepSeek-UI/ui_manifest.json` 中的视觉候选已全部纳入本次提取；以下非视觉类型**未导出**（仍只存在于索引清单，不计作已导出文件）：

| 类型 | DeepSeek-UI 清单唯一条目 | 高可信 | 说明 |
|---|---:|---:|---|
| Material | 254 | 55 | UI/特效材质无法脱离 prefab/Shader 直接用于 UE；未导出 |
| Animator | 143 | 125 | UI 控制器，需 prefab 绑定；未导出 |
| AnimationClip | 1,290 | 282 | UI 动效片段，单独导出无法还原界面动画；未导出 |
| Shader/其他 | — | — | 索引中存在但不在三屏视觉筛选范围 |

因此 DeepSeek-UI 中 893 个高可信条目里：**431 个视觉条目（Sprite/Texture2D/Font）已尝试导出并成功 429 个**，其余 462 个（Material 55 + Animator 125 + AnimationClip 282）为索引级非视觉资产，保持未导出。

### 5.3 残余限制与风险

1. **sactx 图集缺少切片关系**：`sactx-*` 仅导出整张打包图集 PNG（如 `MainCityMenus_Packer`），没有 SpriteAtlas 区域元数据；需要逐片切图时仍需 prefab/Atlas 资产。
2. **Sprite 与 Texture2D 并存**：同一名称两种输出分别对应裁剪图与整图；UI 拼装优先用 `Sprite/`，保留原图备用。
3. **活动待确认素材占比大**：导出的 3,093 个文件中 2,664 个为待确认（如具体活动玩法/主题 UI 与 `UISpine*` 立绘）；请按 `extraction_manifest.json` 的 `confidence` 字段区分使用，勿把全部 `Activity*` 当活动总览/详情。
4. **2 个字体不可提取**；若需要字体完整集合，应另行检查字体数据来源。
5. **Spine 页面贴图重命名**：`ActivityNeighborGiftsspine` 组装目录内页面贴图为 `spine.png`（按 atlas 引用名），源文件仍保留在 `Texture2D/ActivityNeighborGiftsspine.png`。
6. **未做 prefab 验证**：本次直接导出了素材文件，但未解析 UI prefab/MonoBehaviour 层级来验证屏幕归属；三屏分组沿用 DeepSeek-UI 索引规则。
7. **仅提取视觉资源**：未导出音频、视频、3D 场景、角色模型/材质；未修改 `Portfolio` 工程或 `DeepSeek-UI` 既有交付物。

---

## 6. 复现方法（REA + AnimeStudio）

前置条件：本机已有游戏 CNPRODWin 3.4.0 资源块 `E:\miHoYo Launcher\games\ZenlessZoneZero Game\ZenlessZoneZero_Data\StreamingAssets\Blocks`、工作区 `_work/Maps/zzz_assets.bin` 与修补后的 `_work/AnimeStudio-DepFix/AnimeStudio.CLI.exe`，以及 `output/DeepSeek-UI/ui_manifest.json`。

```powershell
# 1) 规划检查（不写文件）：3,095 条视觉候选 / 333 个源块 / 4 批
& 'D:\Blender Foundation\Blender 5.2\5.2\python\bin\python.exe' `
  'D:\UE-Portfolio\output\ZZZ-UI\extract_ui_assets.py' --scope all_visual --dry-run

# 2) 完整导出（约 5 分钟；4 批、复制 1.54GB 块到临时 staging 后自动删除）
& 'D:\Blender Foundation\Blender 5.2\5.2\python\bin\python.exe' `
  'D:\UE-Portfolio\output\ZZZ-UI\extract_ui_assets.py' --scope all_visual

# 3) 仅高可信（431 条视觉候选，约 36 秒）
& 'D:\Blender Foundation\Blender 5.2\5.2\python\bin\python.exe' `
  'D:\UE-Portfolio\output\ZZZ-UI\extract_ui_assets.py' --scope core_high

# 4) 仅基于已有 extraction_manifest.json 重建 Spine 组装与 gallery.html
& 'D:\Blender Foundation\Blender 5.2\5.2\python\bin\python.exe' `
  'D:\UE-Portfolio\output\ZZZ-UI\extract_ui_assets.py' --postprocess-only
```

- 脚本只写 `--out-dir`（默认脚本所在目录），不写游戏目录、不重写 `_work/Maps`，不修改 `ZZZ-Extraction` 或 `Portfolio`；自动清理临时 `_staging_*`、`_raw_*`、`_retry*` 目录。
- REA 证据可按 `rea_evidence/rea_summary.json` 中的 Evidence ID 用 `rea` CLI 重新检查对应 DLL。
- 若要恢复旧版 DeepSeek-UI 说明：本次未改动 `output/DeepSeek-UI/`（其仍记录当时“仅有 Catalog 索引、0 文件”的状态）；实际素材都在本目录 `output/ZZZ-UI/`。

---

## 7. 建议的验收抽查（Codex）

1. **文件数量与分组**：`extracted/` 中应有 3,093 个原始导出文件（PNG 2,926 + TTF 19 + OTF 9 + atlas 69 + skel 70），另有 207 个 Spine 组装副本；`extraction_manifest.csv` 应有 3,093 行数据。
2. **抽看高可信样例**：打开 `gallery.html`（401 张高可信 PNG 预览）或直接抽查：
   - `extracted/street_hud/Sprite/MainCityControlBG.png`（2036×548）、`MainCityInteract_Bg.png`（224×250）、`MainCityInteract_Text.png`（284×40）
   - `extracted/esc_main_menu/Texture2D/sactx-1024x1024-DXT5-MainCityMenus_Packer-3c44cd2b.png`（1024×1024，含 EVENTS 等标识）
   - `extracted/activity_overview_detail/Sprite/ActivityBanner3.1_01.png`（852×162）、`ActivityGeneralImg169.png`（512×512）、`ActivitySeriesCard2.png`（752×298）、`ActivityIcon_Task.png`（50×56）
   - `extracted/shared_components/Font/SourceHanSansCN-Heavy.otf`（8.8 MB）、`extracted/shared_components/Font/MedalUI.ttf`
   - `extracted/shared_components/Spine/UISpine_Lindverne/`（含 atlas + `_body.skel` + png）
3. **验证完整性**：对 `extraction_manifest.json` 中任意记录核对磁盘文件字节数与 SHA-256；核对 2,926 张 PNG 可解码、无 `readable=false`。
4. **核对缺失与边界**：`extraction_manifest.json → missing` 仅包含 `ComNumNormalFont`、`SPNumFont`；`retry_logs` 记录 `SideBarPress_IconModification` 通过 `--map_op None` 从 `2022514341.blk` 恢复、`Activityvictoria` 通过允许名称首尾空白恢复。
5. **REA 证据**：查看 `rea_evidence/rea_summary.json` 与对应 `members-*.json`，核对 MapOpType、ExportType、AssetGroupOption 常量及 Options/Studio/AssetsHelper 方法声明。
6. **只读边界**：确认 `git status` 未出现提交变更；`ZZZ-Extraction` 与 `Portfolio` 未被修改；游戏目录未被写入（临时 staging 已清理）。

---

## 8. 结论

- 已使用 **REA + AnimeStudio** 从本机绝区零资源块实际导出三屏及共用组件可用的 UI 视觉资源：**3,093 个文件（990.6 MB）**，其中高可信 429 个、待确认 2,664 个；并组装 **69 套完整 Spine**、生成 `gallery.html` 预览。
- 仅 `ComNumNormalFont`、`SPNumFont` 两个字体因 AnimeStudio 判定不可提取而缺失；`Material`、`Animator`、`AnimationClip` 等非视觉索引条目未导出（已在报告中说明，不计作已导出文件）。
- 原始素材包、Portfolio 工程、既有 DeepSeek-UI 输出与游戏安装均未修改；素材文件、机器清单、复现脚本与 REA 证据均位于 `D:\UE-Portfolio\output\ZZZ-UI\`。
