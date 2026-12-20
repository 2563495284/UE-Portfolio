# 绝区零 3.4.0 角色资源提取包

从本机安装的《绝区零》（`CNPRODWin3.4.0`，数据版本 `20542020`）通过 AnimeStudio 1.1.0 提取，并用 REA 检查了导出器的实际行为。游戏原文件和 AnimeStudio 原始安装均未改动。

![八位角色主贴图预览](previews/Character_Albedo_Sheet.png)

## 已交付内容

这是**精选的角色资源包**，不是整个 108 GB 游戏的全量转储。范围是 8 位代理人的默认服装/基础形态：带蒙皮骨架和混合形状的 FBX、从材质中解码出的独立 PNG 贴图，以及给两个 Blender 兼容性受限的 FBX 准备的静态 OBJ 备用件。

| 目录 | 角色 | 游戏内部 Animator | 源块 | 网格 | 材质 | PNG | 混合形状组 | 验证状态 |
|---|---|---|---:|---:|---:|---:|---:|---|
| `Miyabi` | 星见雅 | `Avatar_Female_Size02_Unagi_Model` | `2367377508.blk` | 10 | 6 | 19 | 1 | Blender 5.2 重新导入成功，219 骨、29,383 顶点 |
| `Yuzuha` | 浮波柚叶 | `Avatar_Female_Size02_Yuzuha_Model` | `386659901.blk` | 8 | 9 | 24 | 1 | FBX 结构已核对；Blender 导入报骨架绑定异常，附 8 个 OBJ |
| `YiXuan` | 仪玄 | `Avatar_Female_Size03_YiXuan_Model` | `1906130191.blk` | 10 | 8 | 21 | 1 | FBX 结构已核对；Blender 导入报骨架绑定异常，附 10 个 OBJ |
| `Ellen` | 艾莲·乔 | `Avatar_Female_Size02_Ellen_Model` | `556270072.blk` | 6 | 6 | 18 | 2 | Blender 5.2 重新导入成功，195 骨、27,501 顶点 |
| `Anby` | 安比·德玛拉 | `Avatar_Female_Size02_Anbi_Model` | `54620123.blk` | 6 | 7 | 19 | 1 | Blender 5.2 重新导入成功，136 骨、25,418 顶点 |
| `ZhuYuan` | 朱鸢 | `Avatar_Female_Size03_ZhuYuan_Model` | `1129124386.blk` | 15 | 7 | 26 | 1 | Blender 5.2 重新导入成功，248 骨、37,164 顶点 |
| `JaneDoe` | 简·杜 | `Avatar_Female_Size03_JaneDoe_Model` | `324126999.blk` | 8 | 8 | 21 | 1 | Blender 5.2 重新导入成功，256 骨、27,673 顶点 |
| `Burnice` | 柏妮思·怀特 | `Avatar_Female_Size02_Burnice_Model` | `3735969548.blk` | 5 | 9 | 18 | 1 | Blender 5.2 重新导入成功，217 骨、25,474 顶点 |

总计：**8 个 FBX、68 个角色网格、166 张 PNG（全部通过 Pillow 完整解码校验）、18 个 OBJ 备用网格、约 177 MB**。6 个 FBX 通过了 Blender 5.2.3 LTS 实际重新导入，共 1,271 根骨骼；所有 8 个 FBX 的二进制对象图都已解析，其中的 `Geometry/Mesh`、`Model/Mesh`、`Material`、`Texture` 计数与实际导出的模型一致。

- [manifest.json](manifest.json)：完整机器可读清单，含每个 FBX 的 SHA-256、网格/材质/贴图数量、贴图尺寸、Blender 校验结果。
- [manifest.csv](manifest.csv)：可直接筛选的简表。
- 每个角色目录形如 `Exports/Characters/<Key>/Animator/`，里面是一个 `<Animator>.fbx` 加它引用的 PNG；Yuzuha 和 YiXuan 另有 `ObjFallback/Mesh/*.obj`。
- FBX 由 AnimeStudio 的 `ModelConverter`/FBX SDK 导出：包含蒙皮网格、骨骼、UV、法线、材质引用、嵌入贴图，以及混合形状几何。独立 PNG 和 FBX 内嵌贴图内容对应，方便 UE/Blender 直接改材质。

## 重要限制

1. **没有动画片段。** 8 个 FBX 的动画轨道数都是 0。AnimeStudio 的空控制器路径未能收集到动作；尝试显式传入 17 个柚叶 AnimationClip 时，`AnimeStudio.ACL.ZZZV2` 在解压 `ZZZV2` transform tracks 时发生原生访问冲突（`0xC0000005`）。这是导出器的 ACL V2 兼容性问题，不影响上面的静态骨架、网格、材质、贴图和 Morph。
2. **Yuzuha 与 YiXuan 的 FBX 未通过 Blender 5.2 导入。** Blender 报 `KeyError: <Animator> Model`（其 FBX 导入器在多层骨架绑定到同一网格时出错）；同一 FBX 的原始二进制统计完整。目标工程若是 Unreal，可先尝试原生 FBX 导入；若也在 Blender 遇到相同问题，两个目录里的 `ObjFallback` 是可用的静态网格后备（不含骨骼/权重/材质，仅用于几何）。
3. **只包含默认形态。** 不含其他时装、NPC 服装、怪物、场景、UI 集成、全部 LOD、全部武器皮肤或音频/视频文件。
4. **不是全游戏导出。** 完整索引含 1,110 万条资源记录，其中约 1,044 万条是 MonoBehaviour 内部数据；逐条转换为全部可用资产会非常庞大且耗时。本包是面向 3D 资产复用/导入的高价值子集。
5. 角色名称与素材版权归 miHoYo 所有；请在个人学习、创作或已获授权的范围内使用，不要将原始素材作为商业产品再分发。

## 完整资源索引（可用于继续提取）

AnimeStudio 的 `--map_op Both` 已扫描全部 **12,214 个 `.blk` 块（约 72.91 GB）**，得到：

- [zzz_assets.xml](_catalog/zzz_assets.xml)：3,180 MiB 的完整 AnimeStudio AssetMap（XML）。
- `_work/Maps/zzz_assets.bin`：162.8 MB / 837,001 条 bundle 记录的 CABMap。
- [asset_inventory_summary.json](Catalog/asset_inventory_summary.json)：资源数量统计。
- [catalog_relevant.jsonl.gz](Catalog/catalog_relevant.jsonl.gz)：除 1,044 万条 MonoBehaviour 外的 **66.4 万条可检索艺术资源**（约 21 MB gzip JSONL），每行字段为 `name / type / container / path_id / source`。`source` 是块文件名，可用于定位任意模型、贴图或动画。
- [agent_model_candidates.csv](Catalog/agent_model_candidates.csv)：143 个 `Avatar_*_Model` 候选人形模型 Animator 及其所在块，便于扩展到更多角色。

全量索引按类型统计（单位为资源条目数）：

| 类型 | 条目数 | 唯一名称数 |
|---|---:|---:|
| MonoBehaviour | 10,442,965 | —（未展开） |
| Mesh | 200,149 | 139,342 |
| Material | 105,530 | 75,411 |
| Texture2D | 100,041 | 77,686 |
| Animator | 77,620 | 11,365 |
| AnimationClip | 70,267 | 42,433 |
| TextAsset | 59,181 | 52,092 |
| Sprite | 49,318 | 35,152 |
| Shader | 1,766 | 514 |
| Font | 52 | 30 |

`Zip`/XML 索引用的是资源块内的原始路径，不保证每条都适合直接导出；`source` + `name` 就是 AnimeStudio 命令行的 `--names`、`--types` 以及本包辅助脚本的检索键。

## 为什么需要 REA

直接调用 AnimeStudio CLI 时遇到两个问题，均已定位：

1. **CLI 的 CABMap 分支写反。** REA 的托管程序集检查和实际 IL 显示：`CABMap` 与 `Load` 同时指定时原版走 `BuildCABMap`，不会加载现有映射或设置 `ResolveDependencies`；不加 `Load` 又不导出。于是只对 `_work/AnimeStudio-DepFix` 私有副本做了一字节修正（`brfalse.s`→`brtrue.s`），原安装未动。详见 [证据与说明](evidence/REA_FINDINGS.md)、[补丁脚本](tools/patch_animestudio_cli.py)。
2. **新版本 ZZZ 的网格被分包和延迟绑定。** 旧角色 prefab 的 `SkinnedMeshRenderer.m_Mesh` 为空，实际网格名为 `SeparateMesh_<Animator>_<子对象>`，且该版本不再带 AnimeStudio 寻找的 `NapLodController`。只加载原依赖会得到 0 顶点空骨架。本包用 `tools/cabmap_tool.py` 给相关块补上网格/材质/贴图依赖，并由 `_work/FixRunner` 在调用 AnimeStudio 自带转换器前按名字把正确 Mesh PPtr 绑回去；未重写 FBX 导出或渲染器。

REA 证据保存在 `evidence/`：`cli-artifact.json`、`cli-members.json`、`core-members.json`、`cli-run.il.txt` 以及说明文件。`evidence/catalog_survey.json` 是完整扫描统计。

## 复现/继续扩展

本机工具和中间产物位于 `_work/`：

- `_work/AnimeStudio-DepFix/`：已修正的 AnimeStudio 私有副本与 `FixRunner.exe`。
- `_work/FixRunner/`：FixRunner 的 C# 源码与工程。
- `_work/Maps/zzz_pack_full.bin`：为此 8 位角色补好网格、材质、贴图依赖边的 CABMap；`tools/cabmap_tool.py` 的 `inspect`/`augment` 可检查和继续扩充。
- `logs/`：全量扫描、导出、Blender/原始 FBX 校验日志。`catalog_scan.log` 记录了 12,214 个块全部处理成功、0 条错误/警告、169,936 次 CAB 冲突（CABMap 只保留首个同名记录，这也是少数块要在辅助映射里跳过/替换的原因）。
- `tools/`：目录扫描、映射扩容、FBX 校验、清单生成脚本。脚本中的路径按当前机器硬编码；换机器/版本时修改顶部常量即可。

典型导出调用（从 `_work` 目录运行，以便找到 `Maps/zzz_pack_full.bin`）：

```powershell
.\AnimeStudio-DepFix\FixRunner.exe `
  "D:\UE-Portfolio\ZZZ-Extraction\_work" zzz_pack_full `
  "E:\miHoYo Launcher\games\ZenlessZoneZero Game\ZenlessZoneZero_Data\StreamingAssets\Blocks\386659901.blk" `
  "D:\UE-Portfolio\ZZZ-Extraction\Exports\Characters\Yuzuha" `
  Avatar_Female_Size02_Yuzuha_Model
```

底层 FBX SDK 写入时会直接覆盖输出目录里的同名 FBX；要保留旧产物请先备份或换输出目录。清单可用 `tools/build_manifest.py` 和 `tools/make_preview_sheet.py` 重新生成；它们只读取最终目录和日志，不碰游戏。
