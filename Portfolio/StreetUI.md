# 六分街 · UE 5.8.4 界面作品

在本机运行 [RunStreetUI.cmd](RunStreetUI.cmd)，或打开 [Portfolio.uproject](Portfolio.uproject) 后选择独立游戏窗口。PIE 会把 Esc 用作停止键。启动脚本使用本机的 D 盘 UE 5.8，其他安装位置可设置环境变量 `UE58_ROOT`。脚本只对本次演示进程关闭编辑器用的 MCP 和 ToolsetRegistry 插件，避免独立游戏模式下编辑器 Python 测试组件初始化报错。

## 体验路线

1. 街区按 A / D 平移背景，点击左上角菜单或按 Esc 进入主菜单。手柄使用左摇杆和 Menu 键。
2. 主菜单按 Enter、手柄 A 或点击「活动一览」进入活动页；点击「设置」进入设置页。代理人、仓库仅作视觉展示。
3. 活动页的方向键、W / S、滚轮、鼠标点击、十字键或左摇杆都会从 Model 的活动列表驱动行选择；行 Widget 在页面激活时按列表长度动态创建。
4. 设置页用 W / S 或上下键选择行，A / D 或左右键调整数值，Enter / 空格 / 手柄 A 确认。点击「恢复默认设置」会在 Modal 层弹出确认框；确认后恢复默认值，Overlay 层显示 Toast。
5. Esc、右键、手柄 B 和左上角返回键逐级退出。退出设置回到主菜单，再退回街区。重新进入活动页会恢复上次选择。

## 启动与 UI 所有权

- 项目地图是 `Content/Maps/L_Street.umap`，`Config/DefaultEngine.ini` 的 `GameDefaultMap` / `EditorStartupMap` 都指向 `/Game/Maps/L_Street`。
- 地图 World Settings 的 `GameMode Override` 指向 `/Game/Blueprints/BP_StreetGameMode`（父类 `AStreetGameMode`）；GameMode Blueprint 的 Class Defaults 中 `PlayerControllerClass = AStreetPlayer`、`DefaultPawnClass = None`、`HUDClass = None`。
- **`AStreetPlayer` 不再加载或持有 UI 根。** `UStreetUIManager` 是 `ULocalPlayerSubsystem`，负责解析 `/Game/StreetUI/WBP_StreetRoot.WBP_StreetRoot_C`、调用 `CreateWidget`、`AddToViewport` 并在本地玩家销毁时移除根布局。
- `UStreetUIManager::PlayerControllerChanged()` 会绑定本地控制器；`AStreetPlayer::BeginPlay()` 只调用一次 `EnsureRoot(this)` 作为启动保险，并保留 Enhanced Input 平移映射。UI 生命周期跟随 LocalPlayer，而不是关卡或 PlayerController。
- `WBP_StreetRoot` 根节点是 `LayerRoot`（`UOverlay`），包含三个独立的 `UCommonActivatableWidgetStack` 和一个 Overlay Canvas：

| 层 | 控件 | 内容 | 输入语义 |
| --- | --- | --- | --- |
| HUD | `HudStack` | `WBP_StreetDistrict` | 街区底图和常驻 HUD，页面层打开时保持激活 |
| Page | `PageStack` | `WBP_StreetMenu`、`WBP_StreetEvents`、`WBP_StreetSettings` | 页面导航栈 |
| Modal | `ModalStack` | `WBP_StreetConfirm` | 阻塞页面层输入，关闭后焦点回到页面层 |
| Overlay | `OverlayRoot` | `UStreetToast` | 非激活提示，不抢输入 |

- `UStreetRoot::Top()` 的优先级是 **Modal → Page → HUD**；栈的 `OnDisplayedWidgetChanged` 会触发 `FocusTop()`，所以关闭弹窗、页面或返回 HUD 时焦点会回到新的最上层。
- 这是纯 UI 作品，`L_Street` 里没有场景 Actor；GameMode 绑定放在地图 World Settings + GameMode Blueprint Class Defaults 中，而不是藏在全局 INI 或关卡蓝图里。

## 代码职责划分

| 文件 | 职责 |
| --- | --- |
| [StreetGameMode.cpp](Source/Portfolio/StreetUI/StreetGameMode.cpp) | 原生默认值：`PlayerControllerClass = AStreetPlayer`、空 Pawn；由 `BP_StreetGameMode` 继承。 |
| [StreetPlayer.cpp](Source/Portfolio/StreetUI/StreetPlayer.cpp) | 本地输入启动：向 UI 管理器请求根布局、注册 Enhanced Input 平移映射、退出清理；不再创建 WBP。 |
| [StreetUIManager.cpp](Source/Portfolio/StreetUI/StreetUIManager.cpp) | `ULocalPlayerSubsystem` 根宿主：解析并创建 `WBP_StreetRoot`、管理本地玩家生命周期。 |
| [StreetRoot.cpp](Source/Portfolio/StreetUI/StreetRoot.cpp) | 四层宿主：HUD/Page/Modal 三个 CommonUI 栈 + Overlay Canvas；`Push` / `PushModal` / `Confirm` / `ShowToast` / `FocusTop`；持有 `UStreetModel`。 |
| [StreetPage.cpp](Source/Portfolio/StreetUI/StreetPage.cpp) | 页面基类：焦点、输入模式、键盘/手柄/鼠标/滚轮分发、`Step` / `Adjust` / `Submit` 钩子、悬停与刷新。 |
| [StreetDistrict.cpp](Source/Portfolio/StreetUI/StreetDistrict.cpp) | 街区 HUD；绑定菜单、快捷入口、提示条三个自包含按钮和 HUD 视觉元素。 |
| [StreetMenu.cpp](Source/Portfolio/StreetUI/StreetMenu.cpp) | 主菜单；绑定返回、活动一览、设置、活动速览、Enter 提示五个按钮。 |
| [StreetEvents.cpp](Source/Portfolio/StreetUI/StreetEvents.cpp) | 活动页；订阅 Viewmodel 字段，按 `Events.Num()` 动态创建活动行，管理列表、海报、计数与描述。 |
| [StreetSettings.cpp](Source/Portfolio/StreetUI/StreetSettings.cpp) | 设置页；按 `Model.Settings` 动态创建设置行，处理选择、调整、提交与恢复默认确认。 |
| [StreetConfirm.cpp](Source/Portfolio/StreetUI/StreetConfirm.cpp) | Modal 确认页；左右切换确认/取消，Enter 确认，Esc/右键取消；关闭后执行回调。 |
| [StreetButton.cpp](Source/Portfolio/StreetUI/StreetButton.cpp) | **自包含组合按钮**：`UButton` 负责点击/悬停，Content slot 持有完整视觉树（面板、图标、文字、键帽）；不再有透明覆盖壳。 |
| [StreetEventRowButton.cpp](Source/Portfolio/StreetUI/StreetEventRowButton.cpp)、[StreetEventRow.cpp](Source/Portfolio/StreetUI/StreetEventRow.cpp) | 运行时创建的活动行按钮及其 Slate 绘制内容；`UButton` 与行视觉在同一棵子树。 |
| [StreetSettingRow.cpp](Source/Portfolio/StreetUI/StreetSettingRow.cpp) | 运行时创建的设置行按钮及 `UStreetSettingRowVisual`；视觉、悬停、点击都在同一控件子树。 |
| [StreetHitBlocker.cpp](Source/Portfolio/StreetUI/StreetHitBlocker.cpp) | 全屏输入拦截面：菜单/活动/设置页阻止点击穿透到 HUD，确认页兼作遮罩。 |
| [StreetToast.cpp](Source/Portfolio/StreetUI/StreetToast.cpp) | Overlay 层非激活提示条。 |
| [StreetElement.cpp](Source/Portfolio/StreetUI/StreetElement.cpp)、[StreetElementSlate.cpp](Source/Portfolio/StreetUI/StreetElementSlate.cpp) | 通用 Slate 组件基类：绘制、刷新，以及向子类暴露鼠标事件。 |
| [StreetPanel.cpp](Source/Portfolio/StreetUI/StreetPanel.cpp)、[StreetImage.cpp](Source/Portfolio/StreetUI/StreetImage.cpp)、[StreetLabel.cpp](Source/Portfolio/StreetUI/StreetLabel.cpp)、[StreetGradient.cpp](Source/Portfolio/StreetUI/StreetGradient.cpp)、[StreetArrow.cpp](Source/Portfolio/StreetUI/StreetArrow.cpp) | 圆角/斜切面板、贴图/图集/平铺图、文字、渐变、箭头。 |
| [StreetStepDots.cpp](Source/Portfolio/StreetUI/StreetStepDots.cpp) | 活动分页圆点。 |
| [StreetDraw.cpp](Source/Portfolio/StreetUI/StreetDraw.cpp) | Slate 绘制工具函数。 |
| [StreetLayout.h](Source/Portfolio/StreetUI/StreetLayout.h) | 按钮动作常量（Back / Forward / Shortcut / Prompt / Settings / Yes / No）；不再提供第二套命中矩形。 |
| [StreetModel.cpp](Source/Portfolio/StreetUI/StreetModel.cpp) | Viewmodel：活动列表、设置列表、FieldNotify 状态、活动选择、设置循环/重置、异步海报加载。 |
| [StreetReview.cpp](Source/Portfolio/StreetUI/StreetReview.cpp) | 仅非 Shipping 的自动走查与截图。 |
| [StreetUIWidgetsCommandlet.cpp](Source/Portfolio/Editor/StreetUIWidgetsCommandlet.cpp)、[StreetWidgetBuilder.cpp](Source/Portfolio/Editor/StreetWidgetBuilder.cpp) | 仅在编辑器下生成 WBP 资产与字体 UFont 的 Commandlet/构建器。 |

## UMG 资产

布局、视觉组件和组合按钮全部摆在 Content 的 Widget Blueprint 中；按钮不是透明命中层，而是自己包含可见内容：

| 资产 | 父类 | 内容 |
| --- | --- | --- |
| `Content/StreetUI/WBP_StreetRoot` | `UStreetRoot` | `LayerRoot`（`UOverlay`）→ `HudStack` / `PageStack` / `ModalStack`（`UCommonActivatableWidgetStack`）+ `OverlayRoot`（`UCanvasPanel`）。 |
| `Content/StreetUI/WBP_StreetDistrict` | `UStreetDistrict` | 街区底图、渐隐、时钟、信息卡、右上图标栏、标题、提示条；菜单按钮、礼物快捷按钮、提示条按钮各自持有完整子内容。 |
| `Content/StreetUI/WBP_StreetMenu` | `UStreetMenu` | 橙色背景、角色立绘、面板、玩家卡、快捷入口；返回、活动一览、设置、活动速览、进入提示都是独立内容树。 |
| `Content/StreetUI/WBP_StreetEvents` | `UStreetEvents` | 平铺背景、头部、海报框、海报、描述、计数、圆点、底部提示；`EventList` 是运行时挂载动态活动行的 `UVerticalBox`。 |
| `Content/StreetUI/WBP_StreetSettings` | `UStreetSettings` | 设置页骨架、返回按钮、系统设置面板、`SettingList`（`UVerticalBox`）、底部键位提示。 |
| `Content/StreetUI/WBP_StreetConfirm` | `UStreetConfirm` | 遮罩、对话框、标题/消息、确认与取消两个自包含按钮。 |

`Content/StreetFonts/F_HYWenHei`、`F_MontHeavy` 是由 FontFace 生成的运行期 UFont，供 `UTextBlock` 和 `UStreetLabel` 在编辑器与运行时使用；原始 TTF/OTF 仍按 UFS 随项目加载。

### 重新生成 UMG 资产

修改 `WBP_*` 或字体后可重新运行生成命令（会覆盖同名资产）：

```powershell
& 'D:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' "$PWD\Portfolio.uproject" -run=StreetUIWidgets -DDC-ForceMemoryCache -unattended -nosplash -nop4 -nosound
```

生成器创建页面时会在按钮的 Content slot 里构造真正的视觉子树，并把动态行控件（活动行、设置行）保留为运行时代码创建的 `UStreetButton` 子类；因此活动行和设置行的数量、内容都来自 Model。

## 复验

在项目目录运行 `RunStreetUI.cmd -StreetReview`。仅非 Shipping、独立游戏模式启用此开关。运行时自动走查并退出；日志在 `Saved/Logs/Portfolio.log`，搜索 `StreetReview`。

当前走查共 48 步：

- 第 1–13 步：街区、菜单、五项活动的图文与选择同步。
- 第 15–22 步：活动选项恢复和逐层返回。
- 第 23–28 步：鼠标命中街区菜单、主菜单活动卡、活动行和活动页返回。
- 第 29–35 步：手柄确认、切换和逐层返回。
- 第 36–48 步：打开设置页、选中帧率行并调整、进入恢复默认确认框、确认后校验设置值复位、从设置返回主菜单并退回街区。
- `StreetReview setting 40 PASS` / `StreetReview setting 44 PASS` 分别校验帧率从 60 调到 120、确认重置后回到 60。
- 截图输出在 `Saved/Screenshots/WindowsEditor/Street_*.png`，包含 `01/03/05/07/09/11/13/29/39/42/44`。
- 本次最终走查的截图与过滤日志也已整理到 [output/StreetUI-Preview-Layered](../output/StreetUI-Preview-Layered/Review-Layered.log)。

实机手柄的十字键/摇杆手感仍需单独验证；自动走查只注入 Slate 键鼠事件和命中路径。

## 实际范围与已知取舍

- 活动固定 5 项、设置固定 8 行；无联网、领奖、存档。恢复默认只重置演示 Model，不写配置文件。
- 根 WBP 在 UI 管理器首次 `EnsureRoot` 时同步加载；生产项目可替换为 AssetManager 异步加载。
- 叶子按钮使用 `UButton` + 完整 Content 子树，CommonUI 负责页面/弹窗层激活与输入路由；若后续需要 CommonUI Bound Action Bar 或样式资产统一接管按钮，可把 `UStreetButton` 迁移到 `UCommonButtonBase`，无需改动页面分层。
- 生成器在创建空 WBP 时可能打印一次性的 BindWidget 警告；以最终命令式资产编译、运行时绑定和 StreetReview 结果为准。

## 重新编译

```powershell
& 'D:\UE_5.8\Engine\Build\BatchFiles\Build.bat' PortfolioEditor Win64 Development "-Project=$PWD\Portfolio.uproject" -WaitMutex -gather
```
