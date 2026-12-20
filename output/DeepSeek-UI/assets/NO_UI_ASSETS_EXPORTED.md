# 本目录没有 UI 素材文件

- 交付 UI 素材数量：**0**。
- 原因：`D:\UE-Portfolio\ZZZ-Extraction` 素材包的 `Exports/` 仅含 8 位角色的 166 张材质 PNG、8 个 FBX 与 18 个 OBJ 备用网格；`previews/Character_Albedo_Sheet.png` 是角色贴图预览拼图。全包 381 个文件中没有已导出的 UI 图标、底板、海报或其它界面素材。
- `../ui_manifest.json` 与 `../ui_manifest.csv` 中的条目全部来自 `Catalog/catalog_relevant.jsonl.gz` 索引，仅记录名称、类型、类别、可信度与定位信息，`exported` 恒为 `false`，**不是已导出文件**。
- 按任务边界，未访问游戏安装包、`.blk` 块或受保护内容，未执行解包/绕过保护，未下载外部素材，也未修改 Portfolio 工程或原始素材。
