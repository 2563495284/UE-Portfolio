# 《绝区零》UI 静态拆解与 StreetUI 架构复盘

- 目标：`CNPRODWin3.4.0`（`data_version` 20542020，Unity `2019.4.41f1`）
- 方法：读取本机 `StreamingAssets/Blocks`，用 AnimeStudio 1.1.0 私有副本解包，提取 `UIConfig`、GameObject / MonoBehaviour 清单与关键 prefab 的组件结构。
- 证据目录：[ZZZ-UI-Evidence](ZZZ-UI-Evidence/)
- 机器可读映射：[UIConfig-records.json](ZZZ-UI-Evidence/UIConfig-records.json)、[controller-prefabs.tsv](ZZZ-UI-Evidence/controller-prefabs.tsv)

## 0. 结论先说

1. **当前 `WBP_StreetRoot` 由 `AStreetPlayer::BeginPlay()` 同步加载并 `AddToViewport()`，不是 Level Blueprint。**
   放在 PlayerController 比 Level Blueprint 合理，但它仍然只是“演示级启动器”，不是可扩展的 UI 宿主。
2. **当前只有一个 `UCommonActivatableWidgetStack`，把 District / Menu / Events 串成一条线，确实太薄了。**
   但问题不是“官方规定必须至少 N 层”，而是把**导航栈**当成了**窗口分层系统**：没有 HUD、页面栈、模态弹窗、Toast/加载等可以同时存在的层，也没有跨层焦点恢复。
3. **“图片上套一个透明 UButton”确实是坏味道，而且《绝区零》不是这么做的。**
   绝区零的按钮是**自包含 prefab**：Image/GraphicCast + 自定义 Button/UIButtonEx + 文本/图标子节点 + 手柄选择 + 缩放动画 + 红点等都在同一棵控件树里；不是两套几何、两个 owner。
4. **绝区零的 UI 是数据驱动 + 分层控制器体系**：`UIConfig` 里有 **1,162 条 controller 记录、1,026 条 prefab 路径**，按 `Page / Widget / Dialog(PopWindow) / ChildWindow / 3DModel` 分类，预制体路径集中在 `Assets/NapResources/UI/Menus/{Page,Widget,Dialog}` 与 `UI/3D`。

## 1. 证据边界（很重要）

这次能确认的是**资产结构、控制器到 prefab 的映射、prefab 上的组件构成、部分父子层级**。没有恢复 C# 方法体：

- `global-metadata.dat` 头部是 `MHY\0`（非标准 `0xFAB11BAF`），REA 的 IL2CPP metadata reader 拒绝解析，属于加密/定制元数据。
- 运行时 prefab 里的 UGUI 组件是被剥离 TypeTree 的 MonoBehaviour；AnimeStudio 只导出 `m_Script`、`m_GameObject` 等基础字段，无法读出自定义字段值。
- prefab 中存在同名子节点，CLI 按资产名导出时会跳过重名实例，所以部分树不完整；下面只对**实际导出的组件和层级**下结论。

因此本文的“反编译”指**资源与界面结构反编译**，不是“还原了绝区零的 UI 控制器源码”。凡是推断都会标成推断。

## 2. 绝区零的 UI 框架长什么样

### 2.1 Controller 到 prefab 的注册表

`UIConfig` 是游戏内 `TextAsset`（152,564 字节，位于 block `2322194440` 与 `3923463194`），记录了 UI 控制器名和 prefab 路径。命名和路径形成稳定分类：

| 后缀 | 含义 | 典型路径 |
|---|---|---|
| `...PageController` | 整页 | `UI/Menus/Page/...` |
| `...WidgetController` | 可复用组件/行 | `UI/Menus/Widget/...` |
| `...PopWindowController` | 弹窗/模态窗口 | `UI/Menus/Dialog/...` |
| `...ChildWindowController` | 挂在页面上的子窗口 | 多为 `Widget` |
| `...3DModelController` | 3D 背景/展示 | `UI/3D/...` |

关键页面映射（来自 `UIConfig` 原始记录）：

| Controller | Prefab |
|---|---|
| `UIMainCityMiniMenuWidgetController` | `.../Page/MainCity/MainCityPage.prefab` |
| `UIMainCityMenuPageController` | `.../Page/MainCity/MainCityMenusPage.prefab` |
| `UIMainCityMenusPopWindowController` | `.../Dialog/MainCity/MainCityMenusDialog.prefab` |
| `UIMainCityMenusNavigationWidgetController` | `.../Widget/MainCity/MainCityMenusNavigationWidget.prefab` |
| `UIMainCityMenusOptionWidgetController` | `.../Widget/MainCity/MainCityMenusOptionWidget.prefab` |
| `UIMainCityRightTopChildWindowController` | `.../Widget/MainCity/MainCityRightTop.prefab` |
| `UIMainCityQuicFuncBtnChildWindowController` | `.../Widget/MainCity/MainCitySkillButton02.prefab` |
| `UIMainPage` | `.../Page/MainPage/MainPage.prefab` |
| `UISettingPageController` | `.../Page/SettingPage/SettingPage.prefab` |
| `UIActivityNormalPageController` | `.../Page/Activity/ActivityNormalPage.prefab` |
| `UIActivityOperationalPageController` | `.../Page/Activity/ActivityOperationalPage.prefab` |
| `UIActivitySchedulePageController` | `.../Page/Activity/ActivitySchedulePage.prefab` |
| `UIGeneralSettingsWidgetController` | `.../Widget/General/GeneralSettings.prefab` |
| `UIGeneralSettingsTitleRowWidgetController` | `.../Widget/General/GeneralSettingsTitleRow.prefab` |
| `UIGeneralSettingsListRowWidgetController` | `.../Widget/General/GeneralSettingsListRow.prefab` |

推断：运行时由 UI 管理器按 controller 名/页面类型加载 prefab，并把页面、子窗口、弹窗放到不同层；**不是**在关卡蓝图里手摆一个根控件再线性压栈。具体入栈/排序代码未恢复。

### 2.2 组件工具箱

从 UI block（`251022266`、`471572344`、`494956140`、`320768105`）导出的 MonoBehaviour 类型名可见，绝区零在 UGUI 之上自建了一层相当完整的 UI 框架：

- 控件：`UIButtonEx`、`UITabButton`、`UITabButtonGroup`、`UIToggleButton`、`UISlider`、`UIInputFieldEx`、`MonoScrollBarEx`、`MonoScrollXLoop`、`MonoUITableScrollV2`
- 手柄/输入：`MonoGamepadSelectable`、`MonoGamepadTabButtonGroup`、`MonoGamepadNavigatableList`、`MonoGamepadCustomList`、`MonoGamepadScrollView`、`MonoGamepadSlider`、`MonoInputActionConfig`、`MonoInputKey`
- 动画/反馈：`MonoUIBtnScaleAnim`、`MonoUIAnimCell`、`MonoUIFocus`、`MonoUICurveConfig`、`UIGeneralButtonController`
- 数据/绑定：`UIControllerExtension`、`UIControlReference`、`UIViewReference`、`UIViewModelReference`、`UIItemReference`、`UIItemVariable`、`UIDynamicPrefabReference`、`UIDynamicNumberLabel`、`UILocalizationText`
- 布局/适配：`MonoUILayoutAdaptor`、`MonoUIGridLayoutGroupAdaptor`、`MonoUIHorizontalLayoutGroupAdaptor`、`LayoutLimiter`、`MonoUIKeepFixed`
- 视觉：`UIBlurImage`、`UIBlurFlag`、`SmoothMask`、`UIRectMask2DExt`、`UICustomCorner`、`UIImgText`、`UIFullScreenHandler`

这些不是装饰：下面的页面结构会直接用到它们。

## 3. 主菜单/主城市 HUD

### 3.1 主城市 HUD 外壳

从 block `1335079592` 导出的 `MainCityPageV2`（当前主城市页面版本）根节点组件：

`MonoUILayoutAdaptor, MonoInputActionConfig, UIControlReference, UIControllerExtension, MonoUIBlurController, UICloudController, MixedSlotAnimationList`

其直接子节点（实际导出的层级）：

```text
MainCityPageV2
├─ GuideRoots / GuideRoot [MonoUIHideItem]
├─ InteractingPanel [UIDynamicPrefabReference]
│  └─ InteractingPanelRoot [UIDynamicPrefabReference]
├─ MiniMenuRoot [MixedSlotAnimation]
├─ MissionSlot [MixedSlotAnimation, MonoUIHideItem]
│  └─ MessagePop [UIDynamicPrefabReference, GraphicRaycaster]
├─ RoulettMaskContainer [GraphicCast, UIImgEventTrigger]
├─ InputControlRoot [GraphicRaycaster]
├─ ButtonContainer [GraphicRaycaster]
│  ├─ LocalLevel [Image, UIButtonEx]
│  ├─ LocalStreet [Image, UIButtonEx] / DebugText [UILocalizationText]
│  └─ SDKLogout [Image, UIButtonEx]
├─ MainCityOverNightWidget [UIDynamicPrefabReference, GraphicRaycaster]
└─ FocusWidget
```

观察到的做法：

- HUD 页面本身只做**槽位、输入、动态加载、层级**；交互区、任务提示、夜间控件通过 `UIDynamicPrefabReference` 注入。
- 按钮节点是 `Image + UIButtonEx`，子节点放本地化文本；不是透明壳。
- 页面与 HUD 子窗口（右侧入口、技能按钮、夜间窗口）是**独立 prefab**，有各自的 controller 映射。

### 3.2 菜单弹层

`MainCityMenusDialog`（PopWindow）根节点：`GraphicCast, UIBlurFlag, UIButtonEx, MonoInputActionConfig, UIControllerExtension, UIControlReference`。

同块中独立导出的菜单部件：

| Prefab | 根组件 | 说明 |
|---|---|---|
| `MainCityMenusNavigationWidget` | `Image, UIControlReference, MonoGamepadSelectable` | 导航项，带手柄选中 |
| `MainCityMenusOptionWidget` | `Image, UIButtonEx, MonoGamepadSelectable, UIControlReference` | 选项项，点击 + 手柄选中 |
| `MainCityMenusDialog` | `GraphicCast, UIBlurFlag, UIButtonEx, MonoInputActionConfig, UIControllerExtension, UIControlReference` | 整块遮罩/模糊/输入配置的弹窗 |

结构与 `UIConfig` 的映射互相印证：主菜单不是塞进 District 页面里的第三个列表，而是 **HUD 页（`MainCityPage*`）之上叠 `MainCityMenusPage` / `MainCityMenusDialog`，弹窗内部再复用自己的 Navigation/Option Widget**。这既解释“按钮为什么是 prefab”，也解释“为什么需要多层”。

主 HUD 右侧和技能入口的组件（block `146338211`、`483746246`）：

```text
MainCityRightTop [MonoInputActionConfig, UIControlReference, UIControllerExtension]
└─ SkipBtn [Image, SkipBtn, HorizontalLayoutGroup, UIButtonEx, MonoGamepadSelectable, UIGeneralButtonController]
   ├─ Text02 / Text03Grey / Text04White [TextItalicAdobeStyle, LayoutElement]
   └─ NumPanel [HorizontalLayoutGroup, LayoutElement]
      └─ Num [TextItalicAdobeStyle]

MainCitySkillButton02 [MonoUILayoutAdaptor, MonoGamepadSelectable]
└─ SwitchBtn [UIButtonEx, MonoGamepadSelectable]
```

`SkipBtn` 是典型反例：同一节点同时拥有 Image、布局、按钮、手柄选中和通用按钮控制器，文本/数字是它的子节点；**视觉、命中、焦点、动画没有拆成两套树**。

## 4. 设置页

### 4.1 页面与配置

`UISettingPageController -> Assets/NapResources/UI/Menus/Page/SettingPage/SettingPage.prefab`（block `471572344`）。

`SettingPage` 根组件：`UIControlReference, MonoInputActionConfig, UIControllerExtension`。页面逻辑通过 controller extension 组织，输入通过 `MonoInputActionConfig` 配置。

设置并不是一张写死的表单。配置资产按平台拆分（block `1925383308` / `3923463194`）：

`ConfigAccountSetting`、`ConfigCloudGraphicSetting`、`ConfigCoopVFXQualitySetting`、`ConfigGamepadBindingSetting`、`ConfigGraphicSetting_Android / IOS / PC / PC_DX12 / PC_Handheld / PS / Switch / Xbox`、`ConfigInputSetting`、`ConfigKeyboardBindingSetting`、`ConfigLanguageSetting`、`ConfigOtherSetting`、`ConfigSoundSetting`、`ConfigSystemSetting`、`ConfigVideoQualitySetting`、`ConfigUIAdapt`。

推断：同一套 `SettingPage` 骨架，按平台配置决定可见项、默认值、输入绑定和画质选项。

### 4.2 控件是独立 prefab，按行类型组合

从 block `494956140` 与 `471572344` 导出的关键 prefab：

```text
GeneralSettings [UIControlReference]
├─ GeneralVerticalArrows [LayoutElement]
└─ BottomMarker

GeneralSettingsTitleRow [HorizontalLayoutGroup, MonoGamepadSelectable, UIControlReference]
└─ En [Image, HorizontalLayoutGroup, ContentSizeFitter]

GeneralSettingsListRow [MonoGamepadSelectable, UIControlReference]
└─ BGMask [Image]

GeneralDropDownBox [GeneralDropDownBox, GraphicCast, UIButtonEx, MonoGamepadSelectable, UIControlReference]
├─ TipsRoot / RootUp / RootDown
└─ PopUpImage [LayoutElement] / Track [Image, LayoutElement, ContentSizeFitter]

GeneralDropDownBoxRow [GeneralDropDownBoxRow, UITabButton, GraphicCast, UIControlReference]

GeneralSettingSlider [MonoGamepadSelectable, MonoGamepadSlider, UIControlReference]
├─ Data
└─ Slider
   └─ GeneralSlider [UISlider]
      ├─ FillArea / Fill [Image]
      └─ HandleSlideArea
```

以及 `TabBtn03Row_Icon`：`GraphicCast, TabBtn03Row_Icon, UIControlReference, HorizontalLayoutGroup, UIToggleButton`，子节点有 `NewPopUp`、`LimitedTimeIcon`。

观察到的做法：

- 标题、说明行、下拉、滑条、页签分别是独立 prefab，带自己的组件和内容。
- 滚动列表、手柄列表、动态内容由 `MonoUITableScrollV2`、`MonoGamepadCustomList`、`MonoGamepadNavigatableList`、`UIDynamicPrefabReference` 处理；不是 C++ 里硬编码 5 行 + 5 个透明按钮。
- 每个控件根上同时组合“外观 + 交互 + 手柄/焦点 + 布局”，而不是先画一张图再覆盖一个空按钮。

## 5. 活动页

`UIActivityNormalPageController -> ActivityNormalPage.prefab`（block `320768105`）：

```text
ActivityNormalPage [GraphicCast, UIBlurFlag, UIButtonEx, MonoInputActionConfig, UIControlReference, UIControllerExtension]
└─ Center [MonoUILayoutAdaptor, UIControllerExtension]
   └─ ActivityContent [UIDynamicPrefabReference]
```

`ActivityOperationalPage` 根组件：`MonoUILayoutAdaptor, UIControlReference, UIControllerExtension, MonoInputActionConfig`。

`UIConfig` 还列出大量活动子部件/页面：

- 页面：`ActivityNormalPage`、`ActivityOperationalPage`、`ActivitySchedulePage`、`ActivityGoldenWeekPage`、`GroceryActivityPage` 等；
- 组件：`ActivityTaskRow`、`ActivityTaskWidget`、`ActivityChainRow`、`ActivityChainWidget`、`ActivityModuleRewardListBtn`、`ActivityDemoInfoBgRow` 等。

观察到的做法：**活动页是通用壳，具体活动内容通过 `ActivityContent` 的动态 prefab 槽位替换**；活动类型对应不同的页面/内容 prefab，任务、奖励、进度链再拆成独立 widget。这与当前 StreetUI 把 5 个活动写死在 `UStreetEvents` / `WBP_StreetEvents` 中是两种维护模型。

## 6. 对照：当前 StreetUI 的问题

| 维度 | 当前实现 | 绝区零的做法 | 判断 |
|---|---|---|---|
| 根加载 | `AStreetPlayer::BeginPlay()` 同步 `LoadSynchronous` + `AddToViewport` | controller→prefab 注册表，UI 管理器分发 | 不是 Level BP 就够好；应改为 LocalPlayer/UI manager 持有 |
| 分层 | 单个 `UCommonActivatableWidgetStack`，三个页面严格顺序压栈 | Page / Widget / Dialog(PopWindow) / ChildWindow 多类资产，HUD 上叠菜单弹窗 | 当前把导航栈当窗口系统 |
| 输入 | 页面 `NativeOnPreviewKeyDown` 手判 Esc/Enter/W/S；手柄手动轮询 | `MonoInputActionConfig`、`MonoGamepadSelectable`、`MonoGamepadTabButtonGroup` 等数据化配置 | 应改 CommonUI Bound Actions + CommonInput |
| 按钮 | Slate 画图 + `UButton` 透明命中壳，命中矩形来自 `FStreetLayout::Bounds` | 按钮 prefab 自包含 Image/文本/图标/UIButtonEx/动画/红点 | 当前是双 owner，几何易漂移，交互态残缺 |
| 列表 | 5 个活动行 + 5 个按钮写死在 WBP/代码 | 行 prefab + 动态加载 + TableScroll/GamepadList | 应改动态列表 |
| 状态/焦点 | 页面自己维护 `Hovered`、`Ease`、`bGamepad` | 控件自身带 selectable/focus/anim 组件 | 应把控件状态还给控件/CommonUI |

## 7. 建议的改造顺序

### 第 1 步：先把“宿主”摆正

- 做一个 `UStreetUIManager`（优先 `ULocalPlayerSubsystem`；单机演示可 `UGameInstanceSubsystem`，但要注明本地玩家作用域），由它加载并持有根布局。
- `AStreetPlayer` 只保留本地输入/相机；不要负责 UI 生命周期。
- 根布局不再是一个 `WBP_StreetRoot` + 一条 Stack，而是包含多个 `UCommonActivatableWidgetStack` 的层容器：
  - `HUD`（District 底图/常驻信息）
  - `Page`（Menu / Events / Settings 等导航栈）
  - `Modal`（确认框、设置弹窗、菜单弹窗）
  - `Overlay`（Loading、错误提示、Toast；非激活型 widget）
- 页面可见性由层决定，不再用 `Stack->GetNumWidgets() == Screen` 做严格单步压栈。

### 第 2 步：把按钮做成真正的一个控件

- 首选 `UCommonButtonBase` 派生 `UStreetButton`（或 `UStreetMenuButton` / `UStreetTabButton` / `UStreetListRow`），内部是实际的 Image/文字/图标子树；焦点、按下、禁用、手柄提示、缩放动画都绑在同一控件上。
- 删除 `FStreetWidgetBuilder::AddButton()` 这种“按 `FStreetLayout::Bounds` 补一个透明 UButton”的做法；`StreetLayout::Bounds` 最多只服务生成脚本或 Slate 绘制，不再同时作为命中真值。
- 如果某些斜切/渐变/图集绘制确实要用 Slate，就让该 Slate 控件自己处理 `OnMouseButtonDown`/焦点，而不是再套 UMG 壳。

### 第 3 步：数据驱动和动态列表

- 把活动页改成 `UStreetEvents` 页面壳 + `UStreetActivityList`/行 widget，行数来自 Model；活动页内容槽位按活动类型加载不同 Widget。
- 设置页用同样的 `Row` 体系：`TitleRow / SwitchRow / SliderRow / DropDownRow / KeyBindRow`，行的数据由配置决定。
- 输入改为 CommonUI `BindAction`（Back/Confirm/Navigate）和 Input Action 配置，移除 `NativeOnPreviewKeyDown` 中的硬编码按键分支。

### 第 4 步：再谈“层数”

层不是越多越好。官方 CommonUI 文档强调的是：

- 多层界面下，只有最上层接收输入，下层保持 active 以便关闭后恢复；
- 弹窗/模态适合 `CommonActivatableWidget`，tooltip 等不该抢占输入的控件用普通 `CommonUserWidget`；
- 关闭最上层后，焦点要回到下层正确元素。

所以对这个作品集，**4 层（HUD / Page / Modal / Overlay）** 是合理起点，但每一层必须对应“能同时存在、且有不同的输入/焦点策略”的真实需求；不要为了凑数再切 10 个空栈。

## 8. 参考

- Epic CommonUI Overview：<https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-advanced-multiplatform-user-interfaces-with-common-ui-for-unreal-engine>
- Epic CommonUI Design Guidelines：<https://dev.epicgames.com/documentation/en-us/unreal-engine/design-guidelines-for-using-commonui-in-unreal-engine>
- 绝区零 3.4.0 资源拆解（本轮）：[ZZZ-UI-Evidence](ZZZ-UI-Evidence/)
