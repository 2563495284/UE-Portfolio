# REA 检查记录

目标：确认本机已安装的 AnimeStudio 1.1.0 实际如何加载 ZZZ 的 CABMap。只读检查安装副本；原始安装未改动。

## 观察到的证据

- `cli-artifact.json`：REA `inspect-managed-artifact`，Evidence ID `ev_8d584afe00e1867a84ec3f08cee231f89e312f7acca0c6ca68089b820456c5ae`。`AnimeStudio.CLI.dll` 是 PE/CLI、x86-64、托管 .NET，程序集版本 `1.1.0.0`，SHA-256 `fa7a6954355f4b4d1cf0bd1907deefdb04475dc0b4b4bd7d9394958cabe5954d`。
- `cli-members.json`：REA `inspect-managed-members`，Evidence ID `ev_2cada2b08da1ff0bf1c77ac8a2ee5150b9b6b6e97402dcf361fc3a13e5aff7e3`。其中解码的 `AnimeStudio.CLI.MapOpType` 常量值为 `None=0, Load=1, CABMap=2, AssetMap=4, Both=8, All=9`。
- `core-members.json`：REA `inspect-managed-members`，Evidence ID `ev_25cbc22b569070acdfa5b8674950b6d6b15d768187c8ed96a57e14d34eec0af6`。核实了安装的 `AnimeStudio.dll`（SHA-256 `beedc25cfb433e4b20a33a411842e7ac06dec730c21b1c62e6fd80324e6f2f30`）中的 `GameManager.LoadGames`、`GameTypes.IsZZZ`、`GameTypes.IsZZZGroup` 等声明。
- `cli-run.il.txt`：用 Mono.Cecil 读取安装 DLL 的 `AnimeStudio.CLI.Program.Run` 方法体得到的 IL。与 REA 证据相互校验 Enum 值。

## 由 IL 得出的结论

在 `Program.Run` 中，进入 `CABMap` 分支后：

1. `IL_04AD` 取 `MapOp`，`IL_04B7` 压入 `Load(1)`，调用 `Enum.HasFlag`。
2. `IL_04C2` 是 `brfalse.s IL_04F2`：`Load` 为真时落入 `BuildCABMap`，为假时才走 `LoadCABMapInternal` 并设置 `ResolveDependencies=true`。
3. 然而后续只有 `MapOp==None` 或带 `Load` 标志才执行导出。因此原版 CLI 无法在同一次调用里既加载已有 CABMap、开启依赖解析，又继续处理资产。传 `CABMap,Load` 实际会重建映射且不会启用依赖解析。

## 私有副本的最小修正

只在 `_work/AnimeStudio-DepFix/AnimeStudio.CLI.dll` 的副本上把程序入口方法内 `0x270A` 文件偏移处的 `brfalse.s`（`0x2C`）改成 `brtrue.s`（`0x2D`）。修正后 `CABMap,Load` 会先加载完整映射并启用依赖解析。补丁脚本为 `tools/patch_animestudio_cli.py`，会拒绝修改 AppData 下的原始安装。

复现验证：修正副本运行 ZZZ 角色块时日志先出现 `Loading zzz_assets... / Loaded zzz_assets !! / Resolving Dependencies...`，随后才加载角色及其依赖块。

原始安装 SHA-256 仍为 `fa7a...954d`；私有副本 SHA-256 为 `20dad18880b032ed10222d20b20048fd87bd18db5732e9004f98372259da7ab6`。

## 后续运行期观察（非 REA 静态结论）

对 ZZZ 3.4.0 的旧式角色 prefab，游戏把骨骼 prefab 中 `SkinnedMeshRenderer.m_Mesh` 留空，实际网格以 `SeparateMesh_...` 名称放在另外的 bundle；该版本的 prefab 没有 AnimeStudio 目前查找的 `NapLodController` 绑定组件。因此即使 CABMap 正确加载，命令行直接导出只会得到空骨架。

`_work/FixRunner` 是调用 AnimeStudio 自身加载器、`ModelConverter` 和 FBX 导出器的辅助程序：它在加载后先按角色子对象名补回指向 `SeparateMesh_<Animator>_<Child>`（或同名网格）的 PPtr，再调用 AnimeStudio 原生转换。`tools/cabmap_tool.py` 还为被游戏间接引用的网格、材质块增加了依赖边，输出 `_work/Maps/zzz_pack_full.bin`。这些是导出辅助，不改变游戏文件或原始 AnimeStudio 安装。
