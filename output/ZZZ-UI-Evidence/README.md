# ZZZ 3.4.0 UI 静态证据

本目录是从本机安装的《绝区零》`CNPRODWin3.4.0`（Unity `2019.4.41f1`）导出的 UI 结构证据，配套分析见 [../ZZZ-UI-Reverse-Engineering.md](../ZZZ-UI-Reverse-Engineering.md)。

## 来源 block

| block | 内容 | 本轮提取 |
|---|---|---|
| `2322194440` / `3923463194` | `UIConfig`（controller → prefab 注册表） | 1,162 条记录，1,026 条 prefab 路径 |
| `471572344` | `SettingPage`、`TabBtn03Row_Icon`、设置页公共件 | `SettingPage.json`、`TabBtn03Row_Icon.json` |
| `494956140` | 设置行/输入控件 | `GeneralSettings*.json`、`GeneralDropDownBox*.json`、`GeneralSettingSlider.json` |
| `320768105` | 活动页 | `ActivityNormalPage.json`、`ActivityOperationalPage.json` |
| `251022266` | 主城菜单弹层/导航/选项 | `MainCityMenus*.json` |
| `146338211` | 主城 HUD 右侧窗口 | `MainCityRightTop.json` |
| `483746246` | 主城技能按钮 | `MainCitySkillButton01/02.json` |
| `1335079592` | 主城 HUD 页面 | `MainCityPageV2.json` |

## 文件说明

- `UIConfig-records.json`：`UIConfig` 记录解析结果（name/path/tail）。
- `controller-prefabs.tsv`：可直接检索的 controller → prefab 两列表。
- 其余 `*.json` 是 AnimeStudio 导出的 GameObject 组件与 PPtr 结构。完整层级受重名实例跳过影响；只应把文件里实际存在的父子关系当作观察。
- 证据目录不包含游戏原始文件，也不包含可执行代码。

## 复现

```powershell
# 示例：导出单个 prefab 根节点（在 ZZZ-Extraction/_work 下运行）
& .\AnimeStudio-DepFix\AnimeStudio.CLI.exe `
  "E:\miHoYo Launcher\games\ZenlessZoneZero Game\ZenlessZoneZero_Data\StreamingAssets\Blocks\1335079592.blk" `
  "D:\UE-Portfolio\tmp\out" --game ZZZ --map_op None `
  --types GameObject --names '^MainCityPageV2$' --export_type JSON
```

## 限制

- 游戏 `global-metadata.dat` 头部为 `MHY\0`，不是标准 IL2CPP 元数据，未恢复 C# 方法体。
- UI prefab 内 UGUI/自定义 MonoBehaviour 的 TypeTree 被裁剪，导出只有 `m_Script`、`m_GameObject` 等基础字段，无法读取自定义字段值。
- 同名 GameObject 在 CLI 导出时会跳过后续实例，部分子树缺失。
