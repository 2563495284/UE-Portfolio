# StreetUI 框架学习讲义

> 面向准备面试的 UE C++ 初学者。基线工程：`D:\UE-Portfolio\Portfolio`，UE 5.8.4，模块 `Portfolio`，UI 代码位于 `Portfolio/Source/Portfolio/StreetUI`。
>
> 阅读约定：本文的源码链接全部是相对于本文件 `output/StreetUI-Framework.md` 的相对链接，直接点击即可定位到工作区文件；`#L…-L…` 为行号。文中的“引擎”指 UE 5.8 / UMG / Slate / CommonUI / Enhanced Input / ModelViewViewModel 自带的机制；“项目”指 StreetUI 自己写的类、函数与策略。本文只读核对源码、配置与已有日志，未修改工程、未编译、未重新运行游戏。
>
> **更新说明（2026-12-20）**：本讲义记录的是重构前的 `StreetUI.cpp` 单文件基线；当前源码已按职责拆分，UI 外壳已迁移到 `Content/StreetUI/WBP_*` Widget Blueprint，最新结构与复验方式见 [Portfolio/StreetUI.md](../Portfolio/StreetUI.md)。
>
> **更新说明（2026-12-21）**：UI 已再次重构：`UStreetUIManager`（`ULocalPlayerSubsystem`）持有根布局，`UStreetRoot` 提供 HUD / Page / Modal / Overlay 四层；透明覆盖按钮已移除，`StreetButton` 改为自包含 Content 树；活动行与设置行动态创建。本文中关于“单 Stack”“透明命中按钮”“`StreetLayout` 命中矩形”的描述属于历史基线，请以 [Portfolio/StreetUI.md](../Portfolio/StreetUI.md) 为准。

---

## 0. 先给结论：StreetUI 是什么

StreetUI 是“六分街”UI 作品的全部运行时界面层：没有 WBP 蓝图资产，没有 3D 场景 Actor，也没有网络、领奖或存档。它把三层东西叠在一起：

1. **用 UMG 搭一个可缩放、可命中、有生命周期的页面外壳**：`UStreetRoot`、`UStreetPage`、`UStreetMenu`、`UStreetEvents`、`UStreetButton`、`UStreetSurface`。
2. **用 Slate 的单个 `SLeafWidget` 完成几乎所有视觉绘制**：`SStreetSurface` 里的 `FCanvasUI` 直接画盒子、渐变、贴图、图集切片、文字和线。
3. **用 CommonUI 管理页面栈、激活与返回、输入模式和焦点；用 MVVM 的 FieldNotify 做状态变更通知；用 Enhanced Input 做街区平移**；海报由 `UAssetManager::GetStreamableManager().RequestAsyncLoad` 异步加载。

本项目最值得在面试里讲清楚的一句话是：

> **UMG 负责“页面壳与可点击区域”，Slate 负责“像素级画面与动画”，CommonUI 负责“页面何时激活/退出/接收哪类输入”，MVVM FieldNotify 负责“模型变化如何通知页面刷新”，Enhanced Input 只负责“街区的连续平移”。项目没有把 UMG 或 MVVM 当作自动绑定黑盒，而是由页面显式订阅、显式刷新。**

### 0.1 架构总览

```mermaid
flowchart TB
    subgraph Engine["UE 5.8 引擎与插件"]
        EI["Enhanced Input<br/>PlayerInput / IMC / IA / Subsystem"]
        CUI["CommonUI<br/>CommonActivatableWidgetStack / 输入配置 / 焦点"]
        UMG["UMG<br/>UUserWidget / UWidget / WidgetTree"]
        SL["Slate<br/>SWidget / SLeafWidget / 绘制 / 定时器"]
        MVVM["MVVM + FieldNotification<br/>UMVVMViewModelBase / 字段通知"]
        ASM["AssetManager + StreamableManager<br/>同步 TryLoad / 异步 RequestAsyncLoad"]
    end

    subgraph Project["StreetUI 项目自写"]
        GM["AStreetGameMode<br/>设置 AStreetPlayer，无 Pawn"]
        PC["AStreetPlayer<br/>创建 Root / 绑定平移 / EndPlay 清理"]
        Root["UStreetRoot<br/>创建 Model 与 Stack / Push / Top"]
        Model["UStreetModel<br/>Event 数据 / FieldNotify 字段 / 异步请求"]
        Page["UStreetPage<br/>UStreetMenu / UStreetEvents<br/>生命周期 / 输入 / 调度"]
        Surface["UStreetSurface -> SStreetSurface<br/>FCanvasUI 绘制 + 180ms 动画"]
        Button["UStreetButton<br/>透明命中区"]
        Layout["FStreetLayout<br/>统一设计坐标"]
    end

    PC -->|"CreateWidget + AddToViewport"| Root
    PC -->|"NewObject IMC/IA + BindAction"| EI
    Root -->|"NewObject + Initialize"| Model
    Root -->|"WidgetTree 构造"| CUI
    Root -->|"AddWidget + Root 注入"| Page
    Page -->|"ConstructWidget"| Button
    Button -->|"Hover / Execute"| Page
    Page -->|"Page 指针"| Surface
    Surface -->|"SAssignNew View"| SL
    Surface -->|"读取/刷新"| Model
    Page -->|"AddFieldValueChangedDelegate"| MVVM
    Model -->|"RequestAsyncLoad"| ASM
    Layout -->|"同一套 Bounds"| Page
    Layout -->|"同一套 Bounds"| Surface
    EI -->|"A/D/LeftX -> Pan"| PC
    CUI -->|"激活/停用/输入路由"| Page
    UMG -->|"外壳与 Slate 桥接"| Page
```

### 0.2 五者一张表

| 技术 | 在 StreetUI 中解决的问题 | 引擎提供 | 项目自写 | 关键证据 |
| --- | --- | --- | --- | --- |
| **Slate** | 高性能自绘、图集切片、文本、渐变、180 ms 动画 | `SLeafWidget`、`OnPaint`、`FSlateDrawElement`、`FGeometry`、`FSlateBrush`、ActiveTimer、Invalidate | `SStreetSurface`、`FCanvasUI`、`FFonts`、`StreetPaint` 全部绘制和动画代码 | [StreetSurface.cpp](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L305-L375) |
| **UMG** | 页面外壳、1920×1080 设计坐标等比缩放、透明命中按钮、原生 `UTextBlock` 描述、生命周期回调 | `UUserWidget`、`UWidget`、`WidgetTree`、`UCanvasPanel`/`UScaleBox`/`USizeBox`/`UTextBlock`/`UButton` | 全部在 C++ 里 `ConstructWidget`，无 WBP；`UStreetRoot`、`UStreetPage`、`UStreetButton`、`UStreetSurface` | [StreetUI.cpp](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L160-L248) |
| **CommonUI** | 活动页栈、返回、页面激活/停用、输入模式、焦点、Gamepad/鼠标路由 | `UCommonActivatableWidget`、`UCommonActivatableWidgetStack`、`FUserWidgetPool` 池化、`CommonGameViewportClient`、`UCommonInputSubsystem`、`FUIInputConfig` | `UStreetPage` 继承并覆写激活/停用/输入配置/焦点；`Push` 的栈深度不变量；不同子类隔离池化树 | [StreetUI.h](../Portfolio/Source/Portfolio/StreetUI/StreetUI.h#L91-L143)、[StreetUI.cpp](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L299-L350) |
| **MVVM FieldNotify** | 选中项、海报、加载状态变化后通知页面刷新/更新描述 | `UMVVMViewModelBase`、`FieldNotify` 元数据、UHT 生成字段 ID、`Add/RemoveFieldValueChangedDelegate`、`UE_MVVM_SET_PROPERTY_VALUE` | `UStreetModel` 的字段、加载状态机、请求校验；`UStreetPage` 的手动订阅与刷新策略；**没有使用 UMG 自动绑定** | [StreetModel.h](../Portfolio/Source/Portfolio/StreetUI/StreetModel.h#L17-L50)、[StreetModel.cpp](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L45-L91) |
| **Enhanced Input** | 街区里按 A/D 或左摇杆 X 平移背景 | `EnhancedPlayerInput`、`EnhancedInputComponent`、`UEnhancedInputLocalPlayerSubsystem`、`UInputMappingContext`、`UInputAction`、`UInputModifierNegate` | `AStreetPlayer::BeginPlay` 运行时创建 IMC/IA 并绑定；`Pan` 的街区守卫、Clamp、视角刷新 | [StreetUI.cpp](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L115-L158) |

---

## 1. 源码地图、模块依赖与配置入口

### 1.1 文件地图

| 文件 | 内容 | 面试时的用法 |
| --- | --- | --- |
| [StreetUI.h](../Portfolio/Source/Portfolio/StreetUI/StreetUI.h) | 枚举 `EStreetScreen`、`AStreetGameMode`、`AStreetPlayer`、`UStreetRoot`、`FStreetLayout`、`UStreetButton`、`UStreetSurface`、`UStreetPage`、`UStreetMenu`、`UStreetEvents` 的声明 | 先讲类关系和职责边界 |
| [StreetUI.cpp](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp) | 启动、输入、页面栈、控件构造、焦点与按键/鼠标/滚轮/摇杆处理、非 Shipping 的 `ReviewStreetUI` | 主讲调用链与输入路由 |
| [StreetModel.h](../Portfolio/Source/Portfolio/StreetUI/StreetModel.h) | `FStreetEvent`、`UStreetModel` 的 FieldNotify 字段与异步状态 | 讲数据模型、MVVM、异步请求 |
| [StreetModel.cpp](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp) | 五项活动数据、12 张同步贴图 `Art`、`OpenEvents`/`Select`/`LoadSelection`/`CloseEvents` | 讲状态一致性与双重校验 |
| [StreetSurface.cpp](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp) | `StreetPaint` 命名空间的调色板/字体/`FCanvasUI`、三个页面的绘制、`SStreetSurface`、`UStreetSurface` 包装 | 讲 Slate、绘制、动画、性能 |
| [Portfolio.Build.cs](../Portfolio/Source/Portfolio/Portfolio.Build.cs) | 模块依赖 | 证明用了哪些引擎模块 |
| [Portfolio.uproject](../Portfolio/Portfolio.uproject) | 插件启用：CommonUI、ModelViewViewModel、SlateModelViewViewModel、ModelViewViewModelPreview 等 | 说明运行时/编辑器插件来源 |
| [DefaultEngine.ini](../Portfolio/Config/DefaultEngine.ini) | 默认地图、GameMode、CVar、`CommonGameViewportClient`、UMG 设置 | 说明启动入口和输入路由 |
| [DefaultGame.ini](../Portfolio/Config/DefaultGame.ini) | CommonUI 设置与焦点 CVar、Cook/Stage 规则 | 说明焦点与资源打包 |
| [DefaultInput.ini](../Portfolio/Config/DefaultInput.ini) | 默认 `EnhancedPlayerInput`/`EnhancedInputComponent`、鼠标捕获默认值 | 说明 Enhanced Input 默认类 |
| [StreetUI.md](../Portfolio/StreetUI.md) | 体验路线、模块职责、复验断言、实际范围与编译命令 | 只作为行为范围和验收说明，不替代源码 |
| [ImportStreetUI.py](../Portfolio/Tools/ImportStreetUI.py) | 17 张贴图导入、哈希核对、UI 纹理设置 | 说明资源规模和设置 |
| [RunStreetUI.cmd](../Portfolio/RunStreetUI.cmd) | 独立游戏窗口启动参数 | 说明为什么不用 PIE 复验 |
| [Review-1080p.log](../output/StreetUI-Preview/Review-1080p.log) / [Review-810p.log](../output/StreetUI-Preview/Review-810p.log) | 已有自动走查日志（只读） | 作为已有行为日志证据，不等同于本次重新运行 |

### 1.2 模块依赖

[Portfolio.Build.cs](../Portfolio/Source/Portfolio/Portfolio.Build.cs#L11-L16)：

```csharp
PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

PrivateDependencyModuleNames.AddRange(new string[] {
    "UMG", "Slate", "SlateCore", "CommonUI", "CommonInput",
    "ModelViewViewModel", "FieldNotification"
});
```

- `PublicDependency`：`Core`、`CoreUObject`、`Engine` 是基础；`InputCore` 提供 `FKey`/`EKeys`；`EnhancedInput` 提供 `UInputMappingContext`、`UInputAction`、`UEnhancedInputComponent`，也在公共头文件/实现里被 `AStreetPlayer` 使用。
- `PrivateDependency`：
  - `UMG`（`UUserWidget`、`UCanvasPanel`、`UScaleBox`、`USizeBox`、`UTextBlock` 等）；
  - `Slate` / `SlateCore`（`SLeafWidget`、`FSlateDrawElement`、`FSlateBrush`、`FSlateApplication`、`FGeometry` 等）；
  - `CommonUI` / `CommonInput`（`UCommonActivatableWidget`、`UCommonActivatableWidgetStack`、`UCommonInputSubsystem`、`ECommonInputMode`、`FUIInputConfig`）；
  - `ModelViewViewModel` / `FieldNotification`（`UMVVMViewModelBase`、`FieldNotify`、`INotifyFieldValueChanged`）。
- [Portfolio.uproject](../Portfolio/Portfolio.uproject#L36-L50) 启用了 `CommonUI`、`ModelViewViewModel`、`SlateModelViewViewModel`、`ModelViewViewModelPreview`。**源码实际用到的 MVVM 入口是 `UMVVMViewModelBase` 的 FieldNotify 委托 API**；`SlateModelViewViewModel` 与预览插件在 StreetUI 源码里没有直接调用，不要把它们当作“项目用了 Slate MVVM 自动绑定”的证据。

### 1.3 配置入口

| 配置 | 值 | 作用 |
| --- | --- | --- |
| [DefaultEngine.ini L3-L6](../Portfolio/Config/DefaultEngine.ini#L3-L6) | `GameDefaultMap=/Engine/Maps/Entry`；`EditorStartupMap=/Engine/Maps/Entry`；`GlobalDefaultGameMode=/Script/Portfolio.StreetGameMode` | 启动进入引擎空白 `Entry` 地图，由 `AStreetGameMode` 接管；没有自定义关卡或 3D 场景 |
| [DefaultEngine.ini L8-L9](../Portfolio/Config/DefaultEngine.ini#L8-L9) | `CommonUI.ShouldVirtualAcceptSimulateMouseButton=0` | 关闭 CommonUI 的“虚拟接受”模拟鼠标点击；手柄确认由当前页面处理（[StreetUI.md L32](../Portfolio/StreetUI.md#L29-L32) 明确说明） |
| [DefaultEngine.ini L85-L91](../Portfolio/Config/DefaultEngine.ini#L85-L91) | `bAuthorizeAutomaticWidgetVariableCreation=False`；`FontDPIPreset=Standard`；`FontDPI=72`；`GameViewportClientClassName=/Script/CommonUI.CommonGameViewportClient` | Widget 变量不由蓝图自动创建；字体 DPI 配置；输入交给 `CommonGameViewportClient` 路由 |
| [DefaultGame.ini L2-L8](../Portfolio/Config/DefaultGame.ini#L2-L8) | `CommonButtonAcceptKeyHandling=TriggerClick`；三个焦点相关 CVar 为 1 | CommonUI 按钮/焦点行为配置 |
| [DefaultGame.ini L13-L15](../Portfolio/Config/DefaultGame.ini#L13-L15) | `DirectoriesToAlwaysCook=(Path="/Game/StreetUI")`；`DirectoriesToAlwaysStageAsUFS=(Path="StreetFonts")` | 贴图总是 Cook；字体作为 UFS 文件随包体加载（`SStreetSurface`/`BuildControls` 直接按 `Content/StreetFonts/...` 路径读原始字体文件） |
| [DefaultInput.ini L75-L80](../Portfolio/Config/DefaultInput.ini#L75-L80) | 默认 `EnhancedPlayerInput`、`EnhancedInputComponent`；`DefaultViewportMouseCaptureMode=CapturePermanently_IncludingInitialMouseDown` 等 | 确保 `Cast<UEnhancedInputComponent>(InputComponent)` 成功；页面激活时再通过 `FUIInputConfig` 改为不捕获鼠标 |
| [RunStreetUI.cmd L10-L16](../Portfolio/RunStreetUI.cmd#L10-L16) | `-game -windowed -ResX=1440 -ResY=810 -NoSplash -NoScreenMessages -DisablePlugins=... -ExecCmds="t.MaxFPS 90"` | 独立游戏窗口运行；文档说明 **PIE 会把 Esc 用作停止键**，所以观察/调试 Esc 返回必须用独立窗口（[StreetUI.md L3](../Portfolio/StreetUI.md#L1-L3)）。若只能在 PIE 中试验返回，请用鼠标右键（非街区右键触发返回），不要按 Esc |

> 注意：`CommonUISettings` 里的 `CommonButtonAcceptKeyHandling` 是给 `UCommonButton` 的配置；StreetUI 的按钮是普通 `UButton`（`UStreetButton : UButton`），并且被设为不可聚焦，所以不要把它说成“StreetUI 用 CommonButton 接收确认键”。真正的 A/B/Menu/Enter/Esc 路由在 `UStreetPage::NativeOnPreviewKeyDown`。

---

## 2. 五个技术各做什么、如何协作

### 2.1 UMG：页面外壳、缩放、命中与生命周期桥

**引擎机制**

- `UUserWidget` 是 UObject，通过 `WidgetTree`（根 `RootWidget`）描述 UMG 控件树；`UWidget::TakeWidget()` 把 UMG 控件变成 Slate 的 `SWidget`，`UUserWidget` 外面包一层 `SObjectWidget` 作为 Slate 与 UObject 的桥。
- `UWidget::RebuildWidget()` 在底层 Slate 资源不存在时构造 Slate 控件；`UUserWidget` 的生命周期回调有 `NativeConstruct`、`NativeDestruct`、`NativeOnActivated`、`NativeOnDeactivated` 等，分别由构造/销毁和 CommonUI 激活状态驱动。
- `UUserWidget` 自身不直接画所有内容；它把输入/绘制委托给它构造的 Slate 树和子控件。

**StreetUI 的写法**

`UStreetRoot` 继承 `UUserWidget`，作用是搭根布局并持有页面栈；`UStreetPage` 继承 `UCommonActivatableWidget`，在 `RebuildWidget` 里手工搭出“ScaleBox → SizeBox(1920×1080) → CanvasPanel → UStreetSurface”的页面外壳（[StreetUI.cpp L229-L248](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L229-L248)）：

```cpp
auto* Scale = WidgetTree->ConstructWidget<UScaleBox>();
Scale->SetStretch(EStretch::ScaleToFit);
WidgetTree->RootWidget = Scale;
auto* Size = WidgetTree->ConstructWidget<USizeBox>();
Size->SetWidthOverride(1920);
Size->SetHeightOverride(1080);
Scale->SetContent(Size);
auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
Size->SetContent(Canvas);
Surface = WidgetTree->ConstructWidget<UStreetSurface>();
Surface->Page = this;
Surface->SetVisibility(ESlateVisibility::HitTestInvisible);
Canvas->AddChildToCanvas(Surface)->SetSize({1920,1080});
```

要点：

- **设计坐标系固定为 1920×1080**；`UScaleBox::ScaleToFit` 只做整体等比缩放和留边，不做响应式重排。
- 先放 `Surface`，且 `Surface` 是 `HitTestInvisible`——它不抢命中，鼠标命中靠后加的 UMG 按钮；视觉画面则由 `Surface` 里的 Slate 绘制承担。
- 页面激活时 `BuildControls()` 才把 `UStreetButton` 和活动页的 `UTextBlock Description` 加进同一个 `CanvasPanel`（[StreetUI.cpp L250-L287](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L250-L287)）。所以 `Surface` 在底层画背景/图文，按钮在中间层接鼠标，`Description` 在最上层显示自动换行的说明文字。
- 没有 WBP 资产。工程设置关闭了自动 Widget 变量创建（`bAuthorizeAutomaticWidgetVariableCreation=False`）；控件全部由 `WidgetTree->ConstructWidget<T>()` 创建。

**项目自写 vs 引擎**：`UUserWidget`/`UCanvasPanel`/`UScaleBox`/`UButton` 是引擎；页面树的形状、层级、尺寸、可见性、生命周期覆写都是项目代码。

---

### 2.2 Slate：像素级绘制与 180 ms 动画

**引擎机制**

- Slate 是 UMG 的底层控件/绘制/输入系统。`SLeafWidget` 是没有子 Widget 的叶子节点，必须自己实现 `ComputeDesiredSize` 和 `OnPaint`，用 `FSlateDrawElement` 把元素写到 `FSlateWindowElementList`。
- 通过 `Invalidate(EInvalidateWidgetReason::Paint)` 请求重绘；`RegisterActiveTimer` 注册 Slate 活跃计时器，返回 `EActiveTimerReturnType::Stop` 后停止，不依赖 Tick。
- `FGeometry` 提供布局到绘制的变换；`FSlateBrush` 可绑定 `UTexture2D` 并设置 UV 区域；`FSlateFontInfo` 可引用 `FCompositeFont`；`FSlateApplication::Get()` 提供 Slate 时间和应用级访问。

**StreetUI 的写法**

`UStreetSurface` 是 UMG 包装器，`RebuildWidget` 里 `SAssignNew(View, SStreetSurface).Page(Page)` 创建真正的 Slate 叶子；`ReleaseSlateResources` 里 `View.Reset()`（[StreetSurface.cpp L361-L375](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L361-L375)）。

`SStreetSurface`（[StreetSurface.cpp L305-L359](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L305-L359)）：

- 继承 `SLeafWidget`，构造时 `SetCanTick(false)`，不靠 Tick 驱动。
- `ComputeDesiredSize` 返回 `(1920, 1080)`。
- `OnPaint` 检查 `Page`、`Page->Root`、`Page->Root->Model` 有效后，`PushClip(FSlateClippingZone(Geo))`，构造栈上的 `FCanvasUI`，按 `Page->Screen` 分别调用 `District()`、`Menu()`、`Events()`，最后 `PopClip()` 并返回 `UI.Layer`。
- `FCanvasUI` 是 `StreetSurface.cpp` 内部的“画师”：持有几何、绘制列表、字体、页面、模型和当前缓动值 `Ease`，封装 `Box`/`Fade`/`Draw`/`Art`/`Icon`/`Text`/`Key`/`Arrow`/`Gift`/`Header`，所有视觉坐标在设计分辨率 1920×1080 下直接计算。
- 它直接用 `FSlateDrawElement::MakeBox`、`MakeGradient`、`MakeText`、`MakeLines`；`Draw` 用 `FSlateBrush::SetResourceObject` + `SetUVRegion` 贴图；`Icon` 从 `MainAtlas` 按 512×1024 图集坐标切片；文字用 `FSlateFontInfo`（中文字体 `HYWenHei-85J.ttf`，英文字体 `Mont-Heavy.otf`）。

**动画不是 Tick**：

```cpp
// StreetSurface.cpp L316-L328
void Refresh(bool Animate)
{
    if (Animate)
    {
        StartTime=FSlateApplication::Get().GetCurrentTime();
        if (!bAnimating)
        {
            bAnimating=true;
            RegisterActiveTimer(0,FWidgetActiveTimerDelegate::CreateSP(this,&SStreetSurface::Advance));
        }
    }
    Invalidate(EInvalidateWidgetReason::Paint);
}

// StreetSurface.cpp L346-L353
EActiveTimerReturnType Advance(double Now,float)
{
    const float Alpha=FMath::Clamp(float((Now-StartTime)/.18),0.f,1.f);
    Ease=1.f-FMath::Cube(1.f-Alpha);
    Invalidate(EInvalidateWidgetReason::Paint);
    bAnimating=Alpha<1;
    return bAnimating?EActiveTimerReturnType::Continue:EActiveTimerReturnType::Stop;
}
```

- 动画时长是 **180 ms**（代码里的 `.18`），缓动是三次 ease-out：`Ease = 1 - (1 - Alpha)^3`。
- ActiveTimer 只在 `bAnimating` 为 true 时运行，`Alpha` 到 1 后停止；平时没有每帧 Tick。`Refresh(true)` 会重置 `StartTime` 并请求一次重绘，`Refresh(false)` 只重绘不启动新动画。
- `Ease` 在三个页面的实际用途不同：街区 `District()` 不使用 `Ease`；主菜单用 `Ease` 让代理人图左侧滑入、快捷入口和票券从右滑入；活动页用 `Ease` 让海报淡入、标题从下方滑入。这一点在讲“180 ms 动画”时要按页面区分，不要笼统说所有页面都做位移。

**项目自写 vs 引擎**：`SLeafWidget`、`FSlateDrawElement`、`FGeometry`、ActiveTimer、`FSlateBrush` 是引擎机制；`FCanvasUI` 的每个图案、色彩、布局、缓动曲线、`StreetPaint` 调色板与图标坐标都是项目自写。

---

### 2.3 CommonUI：页面栈、生命周期与输入模式

**引擎机制**

- `UCommonActivatableWidget` 提供 `ActivateWidget()`/`DeactivateWidget()` 与 `NativeOnActivated`/`NativeOnDeactivated`，通过 `IsActivated()` 查询激活状态。激活状态用于输入树、输入模式与可见性管理。
- `UCommonActivatableWidgetStack` 是只显示栈顶的容器：新加的 Widget 压栈；栈顶 Widget 调用 `DeactivateWidget()` 后，容器收到 `OnDeactivated`，自动回退到上层的 Widget，并把退栈的页面回收到 Widget 池（`FUserWidgetPool`）；之后再次 `AddWidget` 可能从池中复用同类旧实例，但**不保证**一定是上次那个实例（池可能已被清空，或存在多个同类实例）。
- `UCommonActivatableWidget` 在激活链路中通过 `GetDesiredInputConfig()` 返回 `FUIInputConfig`；引擎的 CommonUI 输入路由据此决定当前是 `ECommonInputMode::Menu`（仅 UI）还是 `All`（UI + Game），以及鼠标捕获/锁定方式。`UCommonInputSubsystem` 还维护当前输入方式（键鼠/手柄），供 UI 切换提示。
- CommonUI 还提供 `NativeGetDesiredFocusTarget()`，让页面告诉 CommonUI 激活后希望聚焦哪个 `UWidget`；工程可以覆写它。
- `GameViewportClientClassName=/Script/CommonUI.CommonGameViewportClient` 把输入路由接到 CommonUI 的输入系统。

**StreetUI 的写法**

- 根：`UStreetRoot` 在 `RebuildWidget` 中创建 `UCommonActivatableWidgetStack`，`SetTransitionDuration(0.f)` 去掉默认的 0.4 秒页面切换过渡（[StreetUI.cpp L160-L171](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L160-L171)）。
- 页面类型：`UStreetPage` 继承 `UCommonActivatableWidget`；`UStreetMenu` 和 `UStreetEvents` 只是分别把构造函数里的 `Screen` 设为 `Menu`/`Events` 的轻量子类（[StreetUI.h L128-L143](../Portfolio/Source/Portfolio/StreetUI/StreetUI.h#L128-L143)）。**拆子类的意义是让 CommonUI 的 Widget 池按“精确类”复用页面**：`FUserWidgetPool::GetOrCreateInstance` 按 `InactiveWidget->GetClass() == WidgetClass` 找同类实例；街区、主菜单、活动页的控件树不同，不能共用同一个池桶，否则会拿到别的页面的按钮树。即便同为 `UStreetEvents`，按类匹配也**不保证**返回上次那个对象，所以页面代码不能依赖“重入拿回同一实例”的假设。
- 压栈：

```cpp
// UStreetRoot::Push, StreetUI.cpp L184-L190
void UStreetRoot::Push(EStreetScreen Screen)
{
    if (Stack->GetNumWidgets() != static_cast<int32>(Screen)) return;
    UClass* Type = Screen == EStreetScreen::Events ? UStreetEvents::StaticClass()
        : Screen == EStreetScreen::Menu ? UStreetMenu::StaticClass() : UStreetPage::StaticClass();
    Stack->AddWidget<UStreetPage>(Type, [this](UStreetPage& Page){ Page.Root = this; });
}
```

- 枚举 `EStreetScreen` 的值是 `District=0, Menu=1, Events=2`，`Stack->GetNumWidgets()` 当前有 0/1/2 个页面时，才允许压入对应层级的页面。这是项目的**栈深度不变量**：启动时从 0 压 `District`（0），街区压 `Menu`（1），菜单压 `Events`（2）；不能从街区直接 `Push(Events)`，因为 1 != 2。返回则是把栈顶 `DeactivateWidget()`，由 CommonUI 弹栈。
- `UStreetRoot::Top()` 返回 `Cast<UStreetPage>(Stack->GetActiveWidget())`；所有命令入口 `Execute` 先检查 `IsActivated() && Root->Top() == this`。
- 输入模式（[StreetUI.cpp L299-L303](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L299-L303)）：

```cpp
TOptional<FUIInputConfig> UStreetPage::GetDesiredInputConfig() const
{
    return FUIInputConfig(Screen == EStreetScreen::District ? ECommonInputMode::All : ECommonInputMode::Menu,
        EMouseCaptureMode::NoCapture,EMouseLockMode::DoNotLock,false);
}
```

  街区使用 `All`（UI 与游戏输入并存，所以 Enhanced Input 的平移可触发，Slate 的按键也可用）；主菜单和活动页使用 `Menu`（只接收 UI 输入，不再把游戏输入交给 Enhanced Input）。鼠标始终 `NoCapture`/`DoNotLock`，最后一个参数 `false` 表示不隐藏鼠标光标；`AStreetPlayer::BeginPlay` 也设置了 `bShowMouseCursor=true`。项目**没有**直接调用 `SetInputMode` 切换 UIOnly/GameOnly，而是通过这个引擎钩子交给 CommonUI。

**项目自写 vs 引擎**：页面栈、池化、`ActivateWidget`/`DeactivateWidget`、`FUIInputConfig` 的应用、CommonGameViewportClient 是引擎；页面类设计、`Push` 的深度守卫、`GetDesiredInputConfig` 的策略、`Detach` 清理、焦点选择是项目。

---

### 2.4 MVVM FieldNotify：字段通知，而不是全自动绑定

**引擎机制**

- `UMVVMViewModelBase` 实现 `INotifyFieldValueChanged`，内部维护字段通知委托。
- 在 `UPROPERTY` 上标 `FieldNotify`（并声明为 `BlueprintReadOnly` 等）后，UHT 生成字段 ID（本例通过 `UStreetModel::FFieldNotificationClassDescriptor::SelectedId` 等访问），用于向 ViewModel 注册/注销字段变化回调与广播。
- `UE_MVVM_SET_PROPERTY_VALUE(Field, NewValue)` 不是简单赋值：它比较新旧值，**只有不相等时才赋值并广播该字段**（引擎 `MVVMViewModelBase.h` 中的 `SetPropertyValue` 模板）。`AddFieldValueChangedDelegate(FieldId, Delegate)` 注册；`RemoveAllFieldValueChangedDelegates(this)` 按委托的 UserObject 批量移除。
- **因此 FieldNotify 的订阅回调只在字段值真正变化时触发**：`Poster` 原本已是 `nullptr` 再设为 `nullptr`、`bLoading` 原本已是 `true` 再设为 `true`，都不会广播；页面的 lambda 不会被调用，也不会因这次赋值而 `Refresh()`。
- 这套机制可以被 UMG 的 MVVM 绑定系统消费；也可以像 StreetUI 这样只使用 FieldNotify 的“显式订阅” API。

**StreetUI 的写法**

`UStreetModel final : public UMVVMViewModelBase`，只有三个字段带 `FieldNotify`（[StreetModel.h L29-L36](../Portfolio/Source/Portfolio/StreetUI/StreetModel.h#L29-L36)）：

```cpp
UPROPERTY(BlueprintReadOnly, FieldNotify, Category="Street")
FName SelectedId;

UPROPERTY(BlueprintReadOnly, FieldNotify, Category="Street")
TObjectPtr<UTexture2D> Poster;

UPROPERTY(BlueprintReadOnly, FieldNotify, Category="Street")
bool bLoading = false;
```

页面在 `UStreetPage::NativeOnActivated` 里手动订阅这三个字段（[StreetUI.cpp L318-L330](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L318-L330)）：

```cpp
for (auto Field : {Fields::SelectedId,Fields::Poster,Fields::bLoading})
{
    VM->AddFieldValueChangedDelegate(Field, INotifyFieldValueChanged::FFieldValueChangedDelegate::CreateWeakLambda(
        this,[this](UObject*,UE::FieldNotification::FFieldId Changed){
            if (Changed == Fields::SelectedId) UpdateDescription();
            Refresh(Changed == Fields::Poster && Root->Model->Poster != nullptr);
        }));
}
VM->OpenEvents();
UpdateDescription();
```

- 收到 `SelectedId` 变化：更新 UMG `Description` 文本，并请求一次无新动画的重绘。
- 收到任意字段变化都会调用 `Refresh(...)`，但只有“`Poster` 字段变化且新 `Poster != nullptr`”时才传 `Animate=true`，从而启动 180 ms 动画。因此 `bLoading` 变化、`Poster` 被清空都只是重绘，不会启动淡入。
- 页面停用或销毁时，`Detach()` 调用 `Root->Model->RemoveAllFieldValueChangedDelegates(this)`（[StreetUI.cpp L338-L347](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L338-L347)），防止池化复用或异步回调期间重复/悬挂订阅。
- **不是完整 MVVM 视图绑定**：没有 `UMVVMView`、没有 Blueprint 绑定、也没有 Slate MVVM 绑定；`SStreetSurface::OnPaint` 是主动读取 `VM.Index()`、`VM.Events`、`VM.Poster`、`VM.bLoading`、`VM.Pan` 来画。FieldNotify 在这里只承担“变化通知 → 显式刷新”的职责；`Description` 也是手动 `SetText`，不是自动绑定。
- 不是所有状态都走 FieldNotify：`Events`、`Pan`、`Art`、`Generation`、`bOpen`、`Request` 是普通字段；`Pan` 由 `AStreetPlayer::Pan` 直接调 `Refresh()`，`Hovered`/`bGamepad` 由页面直接调用 `Refresh()`。面试时要把这套“混合但清晰”的同步方式讲出来。

**项目自写 vs 引擎**：`UMVVMViewModelBase`、`FieldNotify` 元数据、UHT 字段描述符、比较后广播的 setter、委托注册表是引擎/插件；`UStreetModel` 的字段与加载状态机、页面何时订阅、通知后是刷新文字还是启动动画，是项目。

---

### 2.5 Enhanced Input：只负责街区平移

**引擎机制**

- 默认输入类由 [DefaultInput.ini L79-L80](../Portfolio/Config/DefaultInput.ini#L79-L80) 设为 `EnhancedPlayerInput` 与 `EnhancedInputComponent`。
- `UEnhancedInputLocalPlayerSubsystem` 管理本地玩家的 `UInputMappingContext` 栈；`UInputMappingContext` 把 `UInputAction` 映射到按键；`UInputAction` 描述值类型（如 `Axis1D`）；`UEnhancedInputComponent::BindAction` 把 `ETriggerEvent::Triggered` 绑定到成员函数，回调形参为 `FInputActionValue`。
- 可以引用资产化的 IMC/IA，也可以在运行时 `NewObject` 创建并配置；StreetUI 属于后者，所以仓库里没有输入资产。

**StreetUI 的写法**

[AStreetPlayer::BeginPlay, StreetUI.cpp L115-L140](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L115-L140)：

```cpp
StreetContext = NewObject<UInputMappingContext>(this);
auto* Axis = NewObject<UInputAction>(StreetContext);
Axis->ValueType = EInputActionValueType::Axis1D;
StreetContext->MapKey(Axis,EKeys::D);
StreetContext->MapKey(Axis,EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(StreetContext));
StreetContext->MapKey(Axis,EKeys::Gamepad_LeftX);
Input->BindAction(Axis,ETriggerEvent::Triggered,this,&AStreetPlayer::Pan);
Sub->AddMappingContext(StreetContext,0);
```

- D 给正轴，A 经 `UInputModifierNegate` 取负，左摇杆 X 直接映射正/负轴；触发 `AStreetPlayer::Pan`。
- `Pan`（[StreetUI.cpp L142-L149](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L142-L149)）：

```cpp
void AStreetPlayer::Pan(const FInputActionValue& Value)
{
    if (!Root || !Root->Top() || Root->Top()->Screen != EStreetScreen::District) return;
    float& Offset = Root->Model->Pan;
    const float Prev = Offset;
    Offset = FMath::Clamp(Prev + Value.Get<float>() * GetWorld()->GetDeltaSeconds(),-1.f,1.f);
    if (Offset != Prev) Root->Top()->Refresh();
}
```

- 只有当前栈顶是街区才改 `Model->Pan`；`Pan` 被钳制在 `[-1, 1]`，且只有值真正改变才 `Refresh()`（无动画重绘）。
- **映射上下文在进入主菜单/活动页时没有被移除**；结束游戏时 `AStreetPlayer::EndPlay` 才移除（[StreetUI.cpp L151-L158](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L151-L158)）。进入菜单/活动页后不再平移的原因是两层：① CommonUI 将这些页面的输入模式设为 `Menu`，不向游戏输入分发；② 即使回调被触发，`Pan` 自己也检查 `Screen == District`。所以“只在街区生效”是输入模式 + 显式守卫的结果，而不是动态增删 IMC。
- **不要把 UI 输入都说成 Enhanced Input**。街区平移是 Enhanced Input；页面里的 Esc/Enter/方向键/滚轮是 Slate/UMG 键鼠事件，左摇杆 Y 切换活动是 `UStreetPage::NativeOnAnalogValueChanged` 收到 Slate 模拟轴事件后自己处理的。两套输入路径在本项目里并存。
- 如果 `InputComponent` 不是 `UEnhancedInputComponent`，`Cast` 失败时 `Sub && Input` 条件不成立，设置被静默跳过；没有错误日志或降级提示。这是代码层面的一个健壮性边界。

---

## 3. 架构：对象关系、职责和坐标

### 3.1 类与职责

| 类/结构 | 所属层 | 关键成员/函数 | 由谁创建、归谁所有 | 生命周期 |
| --- | --- | --- | --- | --- |
| `AStreetGameMode` | 启动 | 构造函数设置 `PlayerControllerClass = AStreetPlayer::StaticClass()`、`DefaultPawnClass = nullptr` | 引擎按 `GlobalDefaultGameMode` 创建 | 一局一个；无 Pawn、无 3D 场景 |
| `AStreetPlayer` | 启动/输入 | `BeginPlay`、`Pan`、`EndPlay`；`Root`、`StreetContext` | 引擎按 GameMode 创建 | 本地玩家控制器；`Root` 为 `UPROPERTY(Transient)` |
| `UStreetRoot` | 页面根 | `RebuildWidget`、`NativeConstruct`、`Push`、`Top`；`Model`、`Stack` | 在 `AStreetPlayer::BeginPlay` 里 `CreateWidget<UStreetRoot>(this)`；`AddToViewport` | 通常整个运行期存活；EndPlay 时从视口移除 |
| `UStreetModel` | 数据/ViewModel | `Events`、`Pan`、`Art`、`SelectedId`、`Poster`、`bLoading`、`Generation`、`bOpen`、`Request`；`OpenEvents`/`Select`/`LoadSelection`/`CloseEvents` | `UStreetRoot::RebuildWidget` 里 `NewObject<UStreetModel>(this)` | 跟随 Root；页面返回时不清空 `SelectedId`，只清短暂加载态 |
| `UCommonActivatableWidgetStack` | 页面容器 | CommonUI 栈；`SetTransitionDuration(0.f)` | `UStreetRoot::RebuildWidget` 里 `WidgetTree->ConstructWidget` | 跟随 Root |
| `UStreetPage` / `UStreetMenu` / `UStreetEvents` | 页面 | `BuildControls`、`Execute`、输入覆写、`Detach`、`Refresh` | 由 Stack 的 `AddWidget` 创建或从池中取 | 激活期间显示；返回后槽位回池；`UObject` 可能复用但不保证同一实例，重入时按需重建 Slate |
| `UStreetButton` | 命中层 | 构造函数、`Setup(Page, Action)`、`Click/Enter/Leave` | `UStreetPage::BuildControls` 里 `ConstructWidget`，挂到 `Canvas` | 与页面控件树同寿；被池化页面复用时保留 |
| `UStreetSurface` | UMG 包装 | `Page`、`Refresh`、`RebuildWidget`、`ReleaseSlateResources`；`View` | `UStreetPage::RebuildWidget` 里 `ConstructWidget` | UMG 对象保留在 WidgetTree；`View` 是 Slate 资源，Slate 释放时重置、重建时新建 |
| `SStreetSurface` | Slate 叶子 | `OnPaint`、`Refresh`、`Advance`；`Fonts`、`Page`、`Ease`、`bAnimating` | `UStreetSurface::RebuildWidget` 里 `SAssignNew` | 与 Slate 树同寿 |
| `FStreetLayout` | 共享布局工具 | `Back/Forward/Shortcut/Prompt` 常量、`Bounds(Screen, Action)` | 静态函数 | 无状态；Slate 绘制与 UMG 命中区共用 |

### 3.2 为什么“Slate 画面 + UMG 透明按钮”

- 画面元素很多（背景、面板、图集图标、装饰字、渐变、海报裁切、列表项……）。如果全部做成 UMG 控件，会有大量 UObject/Slate Widget 与布局计算；项目选择用一个 `SLeafWidget` 自绘，只需要一个 Slate 叶子节点，所有视觉内容在 `OnPaint` 里按设计坐标直接下发。**设计目标是以一个绘制叶子替代大量独立控件、减少对象与布局节点**，代价是所有布局/命中/响应式都要自己管理。
- UMG 仍然负责它擅长的事：`ScaleBox` 的屏幕适配、`CanvasPanel` 的层级、`UButton` 的鼠标命中、`UTextBlock` 的字体排版与自动换行、CommonUI 的页面容器。这样 Slate 不需要自己实现完整文本换行与点击命中框架。
- `UStreetButton` 的构造函数把按钮视觉完全清空并禁止聚焦（[StreetUI.cpp L204-L222](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L204-L222)）：

```cpp
UStreetButton::UStreetButton()
{
    InitIsFocusable(false);
    FSlateBrush Empty;
    Empty.DrawAs = ESlateBrushDrawType::NoDrawType;
    SetStyle(FButtonStyle().SetNormal(Empty).SetHovered(Empty).SetPressed(Empty).SetDisabled(Empty));
}
```

  它仍然有 `SButton` 的鼠标命中/点击/悬停事件，但视觉由底层 `SStreetSurface` 根据 `Page.Hovered` 重画；所以鼠标悬停时看到的高亮来自 Slate 的 `Refresh()`，不是 UButton 自己换图。

### 3.3 坐标与命中如何对齐

`FStreetLayout::Bounds`（[StreetUI.cpp L192-L202](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L192-L202)）是唯一集中给出命中矩形的地方：

```cpp
FBox2f FStreetLayout::Bounds(EStreetScreen Screen,int32 Action)
{
    if (Action == Back) return FBox2f({58,44},{220,124});
    if (Action == Prompt) return Screen==EStreetScreen::District ?
        FBox2f({1540,940},{1856,1025}) : FBox2f({1540,940},{1830,1020});
    if (Action == Shortcut) return Screen==EStreetScreen::District ?
        FBox2f({1650,55},{1734,138}) : FBox2f({1024,728},{1773,869});
    if (Action >= 0) return FBox2f({83,212.f+Action*146},{565,342.f+Action*146});
    if (Screen == EStreetScreen::District) return FBox2f({62,48},{183,143});
    return FBox2f({1060,281},{1810,482});
}
```

- 动作常量：`Back=-2`、`Forward=-3`、`Shortcut=-4`、`Prompt=-5`；`Action >= 0` 只用于活动页的 0..4 项。
- `BuildControls` 把同样的 `Bounds` 结果 `SetPosition`/`SetSize` 给 Canvas 上的按钮槽位；活动页列表绘画也读取 `FStreetLayout::Bounds(Page.Screen, i).Min`。因此设计坐标一套，UMG 命中区与 Slate 画面共享。
- `UScaleBox::ScaleToFit` 缩放的是整个 1920×1080 的 UMG 树，指针事件经过 Slate 的几何变换换算回设计坐标。已有 810p 日志里的点击坐标正好是 1080p 设计坐标的 0.75 倍（例如 `(120,96)` 对应 `(90,72)`），可作为这一点的运行日志佐证（见 [Review-810p.log L33](../output/StreetUI-Preview/Review-810p.log) 与 [Review-1080p.log L33](../output/StreetUI-Preview/Review-1080p.log)）。

### 3.4 关键不变量

1. **栈深度不变量**：`Stack->GetNumWidgets()` 必须等于目标 `EStreetScreen` 的整数值；`Push` 才会执行。`District(0) → Menu(1) → Events(2)` 顺序固定，不能跳级。
2. **命令归属**：`UStreetPage::Execute` 只允许 `IsActivated() && Root->Top() == this` 的页面执行命令；即使池中残留旧页面，也不能改当前状态。
3. **选中与加载状态分离**：`SelectedId` 跨返回保留；`Poster` 和 `bLoading` 是活动页打开期间的瞬时状态；主要取消机制是 `InvalidateRequest → CancelHandle`，`Generation`/`Ticket`/`Expected` 只参与防御性校验。
4. **激活订阅、停用退订**：FieldNotify 和输入方式委托只在激活期间存在，`Detach` 在停用与销毁时都可安全重复调用。
5. **画面与命中分层**：`Surface` 与 `Description` 都 `HitTestInvisible`，只有透明 `UStreetButton` 接鼠标；键盘/手柄由聚焦的 `UStreetPage` 处理，按钮不聚焦。

---

## 4. 全流程：从启动到返回

> 下面按“全新启动、首次进入、从活动页第 0 项按一次向下”的主线讲解。若之前已经进入过活动页，`OpenEvents` 会恢复上次 `SelectedId`，此时按向下是“当前索引 + 1”，而不是必然从 0 到 1；这个恢复分支在第 4.5 节说明。

### 4.1 启动到街区

```mermaid
sequenceDiagram
    autonumber
    participant Boot as 引擎启动/配置
    participant GM as AStreetGameMode
    participant PC as AStreetPlayer
    participant Root as UStreetRoot
    participant Stack as CommonUI Stack
    participant Page as UStreetPage · District
    participant Model as UStreetModel
    participant Slate as SStreetSurface
    Boot->>GM: Entry 地图 + GlobalDefaultGameMode
    GM->>PC: PlayerControllerClass = AStreetPlayer
    PC->>PC: BeginPlay / bShowMouseCursor = true
    PC->>Root: CreateWidget(UStreetRoot) + AddToViewport
    Root->>Model: RebuildWidget: NewObject + Initialize
    Model->>Model: 载入 5 项活动数据 + 同步 TryLoad 12 张 UI 贴图
    Root->>Stack: ConstructWidget + SetTransitionDuration(0)
    Root->>Root: NativeConstruct
    Root->>Stack: Push(District): GetNumWidgets()==0
    Stack->>Page: GetOrCreateInstance：创建/复用，先 Build Slate
    Stack->>Page: 初始化 lambda 注入 Root，再注册入栈
    Stack->>Page: ActivateWidget -> NativeOnActivated
    Page->>Page: BuildControls / SetUserFocus / Refresh(true)
    Page->>Slate: Refresh -> Invalidate(Paint)
    PC->>PC: 创建 StreetContext 并 AddMappingContext
    Note over Slate,Model: BeginPlay 返回后的 Slate 绘制阶段
    Slate->>Model: OnPaint 读取 Pan、Events、Art
```

**逐步调用链**

1. **引擎启动**：`DefaultEngine.ini` 指定 `GameDefaultMap=/Engine/Maps/Entry`、`GlobalDefaultGameMode=/Script/Portfolio.StreetGameMode`、`GameViewportClientClassName=/Script/CommonUI.CommonGameViewportClient`（[DefaultEngine.ini L3-L6](../Portfolio/Config/DefaultEngine.ini#L3-L6)、[L90-L91](../Portfolio/Config/DefaultEngine.ini#L90-L91)）。`Entry` 地图没有游戏内容；GameMode 接管玩家控制器。
2. **GameMode 构造**（[StreetUI.cpp L109-L113](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L109-L113)）：`PlayerControllerClass = AStreetPlayer::StaticClass()`，`DefaultPawnClass = nullptr`，所以没有角色、没有摄像机 Pawn。
3. **`AStreetPlayer::BeginPlay`**（[StreetUI.cpp L115-L140](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L115-L140)）：
   - `Super::BeginPlay()`；
   - `if (!IsLocalController()) return;`，UI 只在本地控制器创建；
   - `bShowMouseCursor = true`；
   - `Root = CreateWidget<UStreetRoot>(this); Root->AddToViewport();`
   - 非 Shipping 且命令行带 `-StreetReview` 且 `WorldType == EWorldType::Game` 时，调用 `ReviewStreetUI(Root)`；它先延迟 0.55 秒再开始执行步骤（[StreetUI.cpp L23-L107](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L23-L107)）；
   - 取 `UEnhancedInputLocalPlayerSubsystem` 与 `Cast<UEnhancedInputComponent>(InputComponent)`，创建 `StreetContext` 和轴 Action，绑定 `Pan` 并 `AddMappingContext(StreetContext, 0)`（细节见 2.5）。注意映射上下文的创建在 `Root->AddToViewport()` 之后。
4. **`UStreetRoot::RebuildWidget`**（[StreetUI.cpp L160-L171](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L160-L171)）：`AddToViewport` 触发 UMG 重建 Slate 时调用：
   - `Model = NewObject<UStreetModel>(this); Model->Initialize();`
   - `Stack = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(); Stack->SetTransitionDuration(0.f); WidgetTree->RootWidget = Stack;`
   - `return Super::RebuildWidget();` 让 Stack 构建 Slate 树。
5. **`UStreetModel::Initialize`**（[StreetModel.cpp L15-L33](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L15-L33)）：
   - 写入固定的 5 项活动数据（`FStreetEvent` 的 `Id/Name/Tag/Date/Description/Center`）；
   - 循环 12 个键，调用 `TexturePath(Name).TryLoad()` 同步载入 `T_SixthStreet`、`T_Sunny`、`T_Track`、`T_Clock`、`T_Menu`、`T_MainAtlas`、`T_Wordmark`、`T_Orange`、`T_Agent`、`T_Pattern`、`T_Staff`、`T_Ticket`，存入 `TMap<FName,TObjectPtr<UTexture2D>> Art`；每张缺失时 `ensureMsgf` 报告；
   - 五个海报（Concert/Summer/Pinball/Fireworks/Sunset）不在这里加载，留给活动页异步加载。
6. **`UStreetRoot::NativeConstruct`**（[StreetUI.cpp L173-L177](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L173-L177)）：`if (!Stack->GetNumWidgets()) Push(EStreetScreen::District);`。此时 WidgetList 为空，`Push(District)` 的深度检查 `0 == 0` 通过；`Stack->AddWidget<UStreetPage>(UStreetPage::StaticClass(), [this](UStreetPage& Page){ Page.Root = this; })`。
7. **CommonUI 创建/取用 District 页面**：`AddWidget → GetOrCreateInstance` 先从池取（首次为空）再 `CreateWidget` 生成 `UStreetPage`，并在返回实例前先构建其 Slate（首次调用 `UStreetPage::RebuildWidget` 构造 1920×1080 外壳和 `Surface`，[StreetUI.cpp L229-L248](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L229-L248)）；随后 `AddWidget` 的初始化 lambda 在注册/入栈前把 `Root` 注入；最后 `Stack` 追加槽位并触发显示切换。**这次序正是 `BuildControls` 必须放到激活阶段而不能依赖 `Root` 已存在的原因。**
8. **`UStreetPage::NativeOnActivated`**（[StreetUI.cpp L305-L336](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L305-L336)）：
   - `Super::NativeOnActivated()`；
   - `BuildControls()`：District 不是活动页，且不是主菜单，所以添加 `Prompt`、`Forward`、`Shortcut` 三个按钮（不添加 `Back`，不添加 `Description`）；`Canvas->GetChildrenCount()==1` 确保首次构造只做一次（此时 Canvas 仅有 `Surface`）；
   - `Hovered = INDEX_NONE`；
   - 订阅 `UCommonInputSubsystem::OnInputMethodChangedNative`，记录 `bGamepad`；
   - 因为 `Screen != Events`，不订阅 FieldNotify、不调用 `OpenEvents`；
   - `SetUserFocus(GetOwningPlayer())`；`Refresh(true)` 启动 180 ms 计时器（街区绘制本身不使用 Ease，但统一入口仍会请求重绘）；日志输出 `StreetUI activated 0`（[StreetUI.cpp L335](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L335)）。
9. **CommonUI 输入配置**：激活链路通过 `GetDesiredInputConfig()` 将当前输入模式设为 `All`、`NoCapture`、`DoNotLock`、`HideCursorDuringViewportCapture=false`。
10. **首帧绘制**：`SStreetSurface::OnPaint` → `FCanvasUI(District)`：
    - `const float U = .5f + VM.Pan*.091f;`
    - 用 `T_SixthStreet` 画全屏，UV 是 `{U-.3965, 0}..{U+.3965, 1}`（宽度 0.793）；即背景图横向可视窗口中心随 `Pan` 偏移，Pan=0 时居中，Pan=±1 时窗口中心在 `0.5±0.091`；
    - 画顶部/底部渐变、菜单图标、日期牌、街区漫游提示、右上 5 个图标、标题、金色进度条、底部操作提示等（[StreetSurface.cpp L132-L178](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L132-L178)）。
11. **平移**：按住 D/A 或左摇杆 X 时，Enhanced Input 触发 `AStreetPlayer::Pan`；由于当前 `Screen == District`，`Model->Pan` 变化并 `Refresh()`，重绘街区的 UV 窗口和底部进度条（进度条位置由 `Pan` 线性映射）。松开即停止，没有惯性/阻尼/缓动。
12. **自动走查（可选）**：`ReviewStreetUI` 的步骤 1 在约 0.55 秒后检查 `Top()->Screen==District && IsActivated()`，此时应看到街区。已有 [Review-1080p.log](../output/StreetUI-Preview/Review-1080p.log) 记录 `StreetUI activated 0` 与 `StreetReview 1 PASS`。

### 4.2 街区 → 主菜单

**进入主菜单的源码路径**

- 键盘：`Esc`（`NativeOnPreviewKeyDown` 的 `Escape`，不含 repeat）；`Enter`、`SpaceBar`、手柄 A（`Gamepad_FaceButton_Bottom`，不含 repeat）。街区按 `Execute(Forward)`。
- 鼠标：左上角菜单图标区的透明 `Forward` 按钮（`FStreetLayout::Bounds(District, Forward)` 落在 `{62,48}-{183,143}`）；以及代码额外提供的 `Shortcut` 区 `{1650,55}-{1734,138}`、`Prompt` 区 `{1540,940}-{1856,1025}`，都会在 `Execute` 里被重映射为 `Forward` 或直接 `Forward`。
- 手柄：`Gamepad_Special_Right`（提示文字为 Menu）以及 `Gamepad_FaceButton_Right`（B）在街区也会走 `Escape` 分支，因为代码是 `Execute(Screen == District ? Forward : Back)`；按 [StreetUI.md L7](../Portfolio/StreetUI.md#L5-L10) 的体验路线只承诺“手柄使用左摇杆和 Menu 键”，但从源码看 B 在街区同样会进主菜单——面试指出这一点能体现逐行核对过代码。

**`Execute(Forward)` 的效果**（[StreetUI.cpp L354-L364](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L354-L364)）：

```cpp
void UStreetPage::Execute(int32 Action)
{
    if (!IsActivated() || Root->Top() != this) return;
    if (Action == FStreetLayout::Prompt)
        Action = Screen == EStreetScreen::Events ? FStreetLayout::Back : FStreetLayout::Forward;
    if (Action == FStreetLayout::Shortcut) Action = FStreetLayout::Forward;
    if (Action == FStreetLayout::Back && Screen != EStreetScreen::District) DeactivateWidget();
    else if (Action == FStreetLayout::Forward)
        Root->Push(Screen == EStreetScreen::District ? EStreetScreen::Menu : EStreetScreen::Events);
    else if (Screen == EStreetScreen::Events) Root->Model->Select(Action);
}
```

- `Prompt` 在街区/主菜单被重映射成 `Forward`，在活动页被重映射成 `Back`；`Shortcut` 在所有会构建它的页面（街区/主菜单）都被重映射成 `Forward`；`Back` 只有在非街区才会 `DeactivateWidget()`。
- `Forward` 从街区调用 `Root->Push(Menu)`：当前 `Stack->GetNumWidgets()==1`，等于 `Menu` 的枚举值 1，压栈成功。
- `Stack->SetTransitionDuration(0.f)` 让 CommonUI 不做 0.4 s 的默认切换过渡；但**项目自己的 180 ms 动画**由新页面 `Refresh(true)` 触发。

**压栈时的生命周期**

1. `Stack->AddWidget<UStreetPage>(UStreetMenu::StaticClass(), …)`：池中没有 `UStreetMenu` 时创建；`UStreetMenu` 构造函数把 `Screen` 设为 `Menu`；初始化 lambda 注入 `Root`。
2. Stack 先把旧的 `District` 页面 `DeactivateWidget()`：`UStreetPage::NativeOnDeactivated` → `Detach()`（移除输入方式委托；因为不是 Events，不动 Model）→ `Super::NativeOnDeactivated()`；District 页面留在栈中（低于栈顶），不销毁。
3. Stack 过渡到 `UStreetMenu` 并 `ActivateWidget()`：
   - `BuildControls()`：菜单页构建 `Back`、`Prompt`、`Forward`、`Shortcut` 四个透明按钮（不建 `Description`）；`Forward` 命中区是 `{1060,281}-{1810,482}` 的“活动一览”大卡片，`Shortcut` 是 `{1024,728}-{1773,869}` 的“活动速览”票券。
   - 订阅输入方式；`SetUserFocus`；`Refresh(true)`。
   - `GetDesiredInputConfig` 返回 `Menu` 模式（不再分发游戏输入给 Enhanced Input）；鼠标仍不捕获。
4. **主菜单画面**（[StreetSurface.cpp L180-L232](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L180-L232)）：`Orange` 满屏底图、`Wordmark` 水印、`Agent` 立绘（`x = -268-(1-Ease)*70`，从左侧滑入 70 像素）、黑色/灰色斜切右侧面板、`Pattern` 三块装饰等。`Ease` 从 0 到 1 的 180 ms 内，“活动一览”大卡片、三张快捷入口卡片和“活动速览”票券使用 `Shift=(1-Ease)*46`，从右侧 46 像素处滑到最终位置；底部 `Enter 进入活动` 提示本身不参与这段位移。
5. **可交互范围**：主菜单中“活动一览”大卡片（`Forward`）、底部“活动速览”票券（`Shortcut`→`Forward`）、底部“进入活动”提示区（`Prompt`→`Forward`）、左上返回（`Back`）有透明按钮；代理人、仓库、设置三张卡片只是绘制出来的视觉元素，源码没有为它们创建按钮、动作或页面。
6. **悬停高亮**：`Hot = Page.Hovered == Forward` 控制“活动一览”卡片高亮；`Header()` 里 `Hot = Page.Hovered == Back` 控制返回头部高亮；`Shortcut` 和 `Prompt` 虽然可点击，但画面没有单独的 `Hovered` 高亮分支（这是源码现状，不是漏讲）。
7. **进入活动页**：在主菜单按 `Enter`/`SpaceBar`/手柄 A（非 Events 且非 repeat），或点击上述任意 `Forward` 映射按钮，都会 `Execute(Forward)` → `Root->Push(Events)`。当前 `GetNumWidgets()==2`，等于 `Events` 枚举值 2，压栈成功。

### 4.3 主菜单 → 活动页：首次激活

1. `Stack->AddWidget<UStreetPage>(UStreetEvents::StaticClass(), init)`：主菜单在下面保留，新页面 `UStreetEvents` 的构造函数把 `Screen` 设为 `Events`。主菜单先 `DeactivateWidget`：`Detach()` 移除它的输入方式委托；它没有 FieldNotify 订阅，也没有 `CloseEvents` 要调用。
2. `UStreetEvents::NativeOnActivated`（共用 `UStreetPage::NativeOnActivated`，[StreetUI.cpp L305-L336](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L305-L336)）按顺序：
   - `Super::NativeOnActivated()`；
   - `BuildControls()`：因为 `Screen == Events`，添加 `Back`、`Prompt`、0..4 共五个活动项按钮、以及 `Description` 文本块；没有 `Forward` 和 `Shortcut`；
   - `Hovered = INDEX_NONE`；
   - 订阅 `OnInputMethodChangedNative`，按当前输入设备设置 `bGamepad`；
   - 订阅模型字段 `SelectedId`、`Poster`、`bLoading`；
   - `VM->OpenEvents()`；
   - `UpdateDescription()`；
   - `SetUserFocus(GetOwningPlayer())`；
   - `Refresh(true)`；
   - 输出 `StreetUI activated 2`。
3. **`UStreetModel::OpenEvents`**（[StreetModel.cpp L45-L51](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L45-L51)）：

```cpp
void UStreetModel::OpenEvents()
{
    bOpen = true;
    if (Events.IsEmpty()) { UE_MVVM_SET_PROPERTY_VALUE(SelectedId, NAME_None); return; }
    if (Index() == INDEX_NONE) Select(0);
    else LoadSelection();
}
```

   - 首次打开：`SelectedId` 初始为 `NAME_None`（`FName` 默认值），`Index()` 返回 `INDEX_NONE`，于是 `Select(0)`；
   - `Select(0)`：`bOpen` 为 true、索引 0 有效、Id `"Concert"` 与当前不同 → `SelectedId = Concert`（FieldNotify 广播）→ 页面 lambda 更新 `Description` 并 `Refresh(false)` → `LoadSelection()`。
4. **`LoadSelection()` 开始加载第一张海报**（[StreetModel.cpp L75-L91](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L75-L91)）：
   - `InvalidateRequest()`：`++Generation`（首次变为 1），旧的 `Request` 为空；
   - `Poster = nullptr`（原本就是空，`UE_MVVM_SET_PROPERTY_VALUE` 比较后不广播）；`bLoading = true`（广播，页面 `Refresh(false)`）；
   - `Path = TexturePath("Concert")` → `/Game/StreetUI/T_Concert.T_Concert`；
   - `Ticket = Generation`（1），`Expected = "Concert"`；
   - `Request = UAssetManager::GetStreamableManager().RequestAsyncLoad(Path, FStreamableDelegate::CreateWeakLambda(...))`；
   - 如果 `Request` 为空，直接把 `bLoading` 设回 false（没有海报，界面将显示“暂无活动图片”）。
5. **当帧的画面**：`FCanvasUI::Events` 检查 `VM.Index()` 返回 0，画出“01 / 05”、五项的选中态、右侧详情标题/日期；`VM.Poster` 为空且 `VM.bLoading == true`，所以海报区文字是“加载中…”。
6. **异步完成时**：`T_Concert` 的后续加载完成后，StreamableManager 在游戏线程调用弱引用 lambda；防御性校验 `bOpen && Ticket == Generation && SelectedId == Expected` 都成立后：
   - `Poster = Cast<UTexture2D>(Path.ResolveObject())` → 广播；页面 lambda 发现 `Changed == Poster && Poster != nullptr`，调用 `Refresh(true)` 启动 180 ms 动画；
   - `bLoading = false` → 广播；页面 `Refresh(false)`。
7. **首次打开的动画**：`Refresh(true)` 在 `SStreetSurface` 里设置 `StartTime` 并注册 ActiveTimer；之后的 180 ms 内每帧（由 Slate 活跃计时器驱动）`Advance` 更新 `Ease` 并请求重绘，直到 `Alpha >= 1` 停止。活动页上海报的 alpha 是 `Ease`，标题 y 偏移是 `627+(1-Ease)*17`；所以海报淡入、标题从下方 17 像素滑上来。`Ease` 不改变列表/日期/描述布局。

> 首次进入时，`OpenEvents` 的初次 `Select(0)` 就会启动一次 `T_Concert` 请求。已有自动走查步骤 5 检查 `Events,0`，此时同时校验 `Model->Index()==0` 和 `Poster->GetName()=="T_Concert"`（见 [StreetUI.cpp L45-L54](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L45-L54) 与 [StreetUI.cpp L72-L80](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L72-L80)）。

### 4.4 在活动页按一次“向下”

**先确定输入来源**

在活动页，`NativeOnPreviewKeyDown` 处理（[StreetUI.cpp L378-L393](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L378-L393)）：

- `Down`、`S`、`Gamepad_DPad_Down` → `Step(1)`；
- `Up`、`W`、`Gamepad_DPad_Up` → `Step(-1)`；
- 这些方向键分支**不检查 `Event.IsRepeat()`**，所以按住键盘/十字键会自动重复触发；手柄左摇杆 Y 则在 `NativeOnAnalogValueChanged` 里以 `.35` 回中阈值、`.6` 触发阈值和 `.22` 秒冷却处理（[StreetUI.cpp L395-L409](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L395-L409)）；
- 鼠标滚轮（[StreetUI.cpp L411-L416](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L411-L416)）：活动页里 `GetWheelDelta() > 0 ? -1 : 1`；
- 鼠标左键点第 1..5 项：`UStreetButton` 的 `OnClicked` → `OwnerPage->Execute(i)` → `Select(i)`；
- 这些路径最终都进入 `Step` 或 `Select`，不会绕过 `UStreetModel` 直接改 UI 指针。

> **边界行为**：如果当前已在末项（索引 4）再按 Down，或已在首项（索引 0）再按 Up，按键仍会命中 `NativeOnPreviewKeyDown` 并调用 `Step(1)`/`Step(-1)`；随后 `Select(Index()+Direction)` 因 `Events.IsValidIndex(NewIndex)` 失败，在 [StreetModel.cpp L70](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L70) 直接 return。此时 `SelectedId`、`Poster`、`bLoading` 都不变，不触发 FieldNotify，也不调用 `LoadSelection`/`RequestAsyncLoad`。所以“断在按键或 `Step`”仍会命中，“断在 `LoadSelection` 或回调”不会命中。

**按一次 Down 的异步时序（从第 0 项切到第 1 项）**

```mermaid
sequenceDiagram
    autonumber
    participant Input as 键盘/手柄/滚轮输入
    participant Page as UStreetPage · Events
    participant Model as UStreetModel
    participant Stream as StreamableManager
    participant Surface as SStreetSurface
    Input->>Page: Down / S / DPad Down / 滚轮 / 左摇杆 Y
    Page->>Page: NativeOnPreviewKeyDown → Step(1)
    Page->>Model: Select(Index()+1)（0 → 1）
    Model->>Model: UE_MVVM_SET_PROPERTY_VALUE(SelectedId, Summer)
    Model-->>Page: FieldNotify SelectedId
    Page->>Page: UpdateDescription() / Refresh(false)
    Model->>Model: LoadSelection(): ++Generation
    Model->>Stream: CancelHandle 旧请求（若 Request 存在），随后 Request.Reset()
    Note over Model,Stream: 成功 CancelHandle 阻止旧请求尚未执行的完成回调，即使它已在延迟回调队列；旧 T_Concert 回调通常不会到达
    Model->>Model: 尝试 Poster=null / bLoading=true
    opt 字段值实际变化时
        Model-->>Page: FieldNotify Poster / bLoading
        Page->>Page: Refresh(false)
    end
    Model->>Model: Path=T_Summer / Ticket=Generation / Expected=Summer
    Model->>Stream: RequestAsyncLoad(T_Summer, weak lambda)
    Note over Model: bOpen、Ticket==Generation、SelectedId==Expected 是防御性校验，正常路径应全部通过
    Stream-->>Model: T_Summer 完成回调（游戏线程，正常只有最新请求会到达）
    Model->>Model: 防御性校验通过
    Model->>Model: Poster=T_Summer / bLoading=false
    Model-->>Page: FieldNotify Poster（non-null）
    Page->>Surface: Refresh(true)
    Surface->>Surface: ActiveTimer Advance：180 ms ease-out，结束后 Stop
    Model-->>Page: FieldNotify bLoading(false)
    Page->>Page: Refresh(false)（只重绘，不另起动画）
```

**假设当前是首次打开后的第 0 项**（`SelectedId = Concert`，`Index() == 0`）：

1. 按一下 `Down` → `UStreetPage::NativeOnPreviewKeyDown` 命中 `K == EKeys::Down` → `Step(1)`（[StreetUI.cpp L373-L376](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L373-L376)）。
2. `Step(1)`：`if (Screen == Events) Root->Model->Select(Root->Model->Index()+Direction);` → `Select(1)`。`Step` 只对活动页做任何事；街区/主菜单按键仍被 `Handled`，但无状态变化。
3. `UStreetModel::Select(1)`（[StreetModel.cpp L68-L73](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L68-L73)）：
   - 检查 `bOpen == true`、`Events.IsValidIndex(1)`、`Events[1].Id != SelectedId`；都满足；
   - `UE_MVVM_SET_PROPERTY_VALUE(SelectedId, Events[1].Id)`，即 `SelectedId = "Summer"`（1 号活动“盛夏的约定”，`SUMMER DAYS`，`07/15  -  08/12`），并广播；
   - 页面的 FieldNotify lambda 收到 `SelectedId`：`UpdateDescription()` 立刻把 UMG `Description` 改成“海风吹过度假区的街角。约上伙伴，在晴空下留下一张夏日合影。”；`Refresh(false)` 请求重绘；
   - 然后 `Select` 调用 `LoadSelection()`。
4. `LoadSelection()`：
   - `++Generation`（由 1 变为 2）；
   - `InvalidateRequest()`：如果旧的 `T_Concert` 请求仍在加载，或加载已完成但完成回调尚未执行（包括已在延迟回调队列），`Request->CancelHandle()` 成功取消会阻止该完成回调，随后 `Request.Reset()`；如果完成回调早已执行，则这里没有待取消的旧回调（仍会调用 `CancelHandle()` 并释放项目持有的句柄）。**成功取消会阻止尚未执行的完成回调，即使回调已经进入延迟回调队列**（引擎 `StreamableManager.h` 注释核对见 6.2）；本项目没有绑定取消委托；
   - `Poster = nullptr`：
     - 若 `T_Concert` 已加载完成（原来 `Poster == T_Concert`），值发生变化 → 广播 → 页面 `Refresh(false)`；
     - 若 `T_Concert` 尚未完成（原来已是空），值未变 → `UE_MVVM_SET_PROPERTY_VALUE` 不广播；
   - `bLoading = true`：
     - 若此前已经加载完成（原本 false）→ 广播 → 页面 `Refresh(false)`；
     - 若此前仍在加载（原本已 true）→ 不广播；
   - `Path = TexturePath("Summer")` → `/Game/StreetUI/T_Summer.T_Summer`；`Ticket = 2`，`Expected = "Summer"`；
   - 发起新的 `RequestAsyncLoad` 并存入 `Request`；如果创建失败，把 `bLoading` 置 false。
5. **按完 Down 后的即时画面**：`FCanvasUI::Events` 用 `VM.Index()` 找到 1，列表选中“盛夏的约定”，右侧标题/日期立即变为 `盛夏的约定` / `07/15  -  08/12`，`Description` 已更新；海报区因为 `Poster == nullptr` 且 `bLoading == true`，显示“加载中…”。此时不会出现“标题已经是 Summer、海报仍是 T_Concert”的稳定帧，因为旧 `Poster` 在同一个 `Select → LoadSelection` 调用链里被清空，随后才重绘。
6. **最新海报回调**（可能在下一帧或更晚，取决于流式加载）：
   - 正常情况下只有 `T_Summer`（`Ticket=2`）的完成回调会执行；`T_Concert` 尚未执行的完成回调已被成功取消阻止（即使已进入延迟回调队列），所以**旧回调通常不会到达**，不会出现“旧回调被拒绝”的常规路径。若 `T_Concert` 早已完成且回调已执行，也不会有第二个旧回调；
   - 回调先做防御性校验：`bOpen == true`、`Ticket(2) == Generation(2)`、`SelectedId("Summer") == Expected("Summer")`；正常情况下都成立，若异常进入不满足条件的分支，则直接 return、不覆盖状态。`Ticket` 和 `Expected` 是防御性校验，不是取消机制本身——真正阻止旧回调的是 `InvalidateRequest` 中的 `CancelHandle`；
   - 校验通过后：`Poster = Path.ResolveObject()`（`T_Summer`）→ FieldNotify 广播；页面 lambda 看到 `Changed == Poster && Poster != nullptr`，调用 `Refresh(true)`；随后 `bLoading = false` → 广播，页面 `Refresh(false)`。
7. **新海报动画**：`SStreetSurface::Refresh(true)` 重置 `StartTime`；`Advance` 在 180 ms 内把 `Ease` 从 0 推到 1。`FCanvasUI::Events` 里 `Poster` 存在时按 `Ease` 作为 alpha 画海报；标题 y 从 `627+17` 滑到 `627`。动画结束后 ActiveTimer 返回 Stop，不再有每帧重绘。
8. **自动走查对应**：第 5 步检查 Events 0；第 6 步按 Down；第 7 步检查 Events 1；后续 8→9、10→11、12→13 依次检查索引 2、3、4。日志见 [Review-1080p.log](../output/StreetUI-Preview/Review-1080p.log) 的 `StreetReview 5 PASS` 到 `StreetReview 13 PASS`。

> **海报裁切补充**（[StreetSurface.cpp L274-L286](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L274-L286)）：`FCanvasUI::Events` 根据目标区 `W=1162, H=502` 和贴图原始尺寸算出 `Ratio = (W/H) * TexSizeY / TexSizeX`，`Padded` 只对 `Concert`、`Summer`、`Sunset` 三张宽图成立（源码注释说明 3440 宽源图中间含 2000 宽插画），因此 `Half` 上限是 `.288`，其余源图上限 `.5`；`Center` 由 `E.Center` 经 `Clamp(Center, Half, 1-Half)` 得到（例如 `Fireworks` 用 `.43`），竖直方向 `V = Max(0, .5 - Half/Ratio)`，最终 UV 为 `{Center-Half, V}` 到 `{Center+Half, 1-V}`。这就是“宽图只显示中间插画、同时保持目标卡片比例”的裁切代码。

**状态变化表（从首次打开到按一次 Down）**

| 阶段 | `SelectedId` | `Poster` | `bLoading` | `Generation` | 页面动作/画面 |
| --- | --- | --- | --- | --- | --- |
| Root 初始化后 | `None` | `nullptr` | `false` | 0 | 街区页面，未加载海报 |
| 进入 Events，`OpenEvents → Select(0)` 开始 | `Concert` | `nullptr` | `true` | 1 | 描述为第 0 项；加载中 |
| `T_Concert` 完成（若已完成） | `Concert` | `T_Concert` | `false` | 1 | `Refresh(true)`，海报淡入 |
| 按下 Down，`Select(1)` | `Summer` | 旧值→`nullptr` | 旧值→`true` | 2 | 描述/列表/标题立刻变 Summer；旧请求被取消；`Poster`/`bLoading` 仅在值实际变化时广播 |
| `T_Summer` 完成 | `Summer` | `T_Summer` | `false` | 2 | `Refresh(true)`，新海报淡入 |
| 返回并 `CloseEvents` | `Summer`（保留） | `nullptr` | `false` | 递增（见下） | 页面停用、取消请求 |

> 补充：单次 Down 的 `Generation` 由 1 变 2。`UE_MVVM_SET_PROPERTY_VALUE` **只在值变化时广播**：若 `T_Concert` 已完成，`Poster: T_Concert→null` 与 `bLoading: false→true` 会各触发一次页面 `Refresh(false)`；若 `T_Concert` 仍在加载，`Poster` 原本已空、`bLoading` 原本已 true，这两次赋值都不广播，页面就只收到 `SelectedId` 变化。取消成功后旧 `T_Concert` 完成回调通常不会执行；三种场景（已完成 / 仍在加载 / 连续切两次）的完整预期见 6.3。

### 4.5 返回、销毁与重入恢复

先给出源码层面的结论：**返回活动页时，活动页会停用，其 Slate 槽位被回收；重新进入时可能从池中取到同类旧实例，但不保证拿回同一个 UObject。`NativeDestruct` 只有在 Slate 包装（`SObjectWidget`）的引用归零并被销毁时才会调用，时机取决于 Slate 引用何时释放，不应假定返回后立刻或固定一帧发生；“销毁”也不等于 `UStreetEvents` 立刻被 GC。**

```mermaid
sequenceDiagram
    autonumber
    participant Input as 输入事件
    participant Page as UStreetEvents
    participant Model as UStreetModel
    participant Stack as CommonUI Stack
    participant Menu as UStreetMenu
    participant Pool as FUserWidgetPool
    Input->>Page: Esc / 右键 / B / 左上返回
    Page->>Page: NativeOnPreviewKeyDown / NativeOnMouseButtonDown
    Page->>Page: Execute(Back) -> DeactivateWidget()
    Page->>Page: NativeOnDeactivated -> Detach()
    Page->>Model: RemoveAllFieldValueChangedDelegates(this)
    Page->>Model: CloseEvents(): bOpen=false / ++Generation / CancelHandle / Poster=null / bLoading=false
    Page->>Stack: Super::NativeOnDeactivated() -> OnDeactivated 广播
    Stack->>Stack: 过渡到上一层（Menu），移除 Events 槽位
    Stack->>Pool: Release(Events, bReleaseSlate=true)
    Stack->>Menu: ActivateWidget -> NativeOnActivated -> Refresh(true)
    Note over Pool: 当 Slate 包装引用归零并销毁时触发 NativeDestruct -> Detach() 再清理（幂等）；时机取决于 Slate 引用
    Menu->>Page: 再次进入 Events：可能取回池中同类旧实例，也可能新建（不保证同一对象）
    Page->>Page: NativeOnActivated -> 重新订阅字段委托
    Page->>Model: OpenEvents(): Index 有效 -> LoadSelection()（不 Select(0)）
    Model->>Model: ++Generation / 重新加载 T_Summer
```

**返回的输入路径**

- 键盘/手柄：`Esc`、`Gamepad_FaceButton_Right`（B）、`Gamepad_Special_Right`（Menu）——在非街区，`Execute(Back)`；只有 `!Event.IsRepeat()` 时触发（[StreetUI.cpp L381-L384](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L381-L384)）。
- 鼠标右键：`NativeOnMouseButtonDown` 在 `Screen != District && EffectingButton == RightMouseButton` 时 `Execute(Back)`（[StreetUI.cpp L366-L371](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L366-L371)）。
- 鼠标左键点左上返回区域：`Back` 透明按钮 `{58,44}-{220,124}` → `Execute(Back)`。
- 活动页底部 `Prompt` 热区 `{1540,940}-{1830,1020}`：`Execute` 先把 `Prompt` 重映射成 `Back`，再停用。
- 面板/空白的左键命中不触发返回（没有对应按钮）；左下/中部的提示图标只是绘制。

**`DeactivateWidget` 后的清理顺序**

1. `UStreetPage::Execute(Back)` 调用 `DeactivateWidget()`（[StreetUI.cpp L360](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L360)）。
2. CommonUI 把页面标为未激活，然后调用项目的 `UStreetPage::NativeOnDeactivated`（[StreetUI.cpp L349](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L349)）。
3. `Detach()`（[StreetUI.cpp L338-L347](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L338-L347)）：
   - 从 `UCommonInputSubsystem::OnInputMethodChangedNative` 移除本页面的弱委托（`RemoveAll(this)`）；
   - 如果是 Events：`Root->Model->RemoveAllFieldValueChangedDelegates(this)`，**先退订再关闭**，避免关闭过程广播字段时页面又 `Refresh`；然后 `Root->Model->CloseEvents()`。
4. `CloseEvents()`（[StreetModel.cpp L60-L66](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L60-L66)）：
   - `bOpen = false`；
   - `InvalidateRequest()`：`++Generation`、`Request->CancelHandle()`、`Request.Reset()`。如果请求仍未完成或完成回调尚在延迟队列中，成功取消会阻止该完成回调执行；如果回调已经执行过，则没有待取消的旧回调；
   - `Poster = nullptr`；`bLoading = false`；
   - **`SelectedId` 不清空**，`Events` 数组不清空，`Pan` 不清空。
5. `Super::NativeOnDeactivated()` 广播 `OnDeactivated`；Stack 订阅了该事件，于是回退到 Menu 并移除 Events 槽位。引擎的 `ReleaseWidget` 会清掉池中缓存的 Slate 引用、从 `WidgetList` 移除 Events，并把 Events 放回 `InactiveWidgets`；CommonUI 还会短暂持有一帧已移除的 SWidget 以保护命中测试。**`NativeDestruct` 不是 `DeactivateWidget()` 同步保证会触发的步骤**：只有当 `SObjectWidget`/Slate 包装的引用真正归零、包装销毁时，UMG 才会调用 `UStreetEvents::NativeDestruct()`（项目的覆写再次调用 `Detach()`，随后 `Super::NativeDestruct()`）；若还有其他 Slate 引用，或 CommonUI 的延迟释放尚未结束，时机就会后移，甚至可能等到更晚的池/根 UI 清理。应把 `NativeDestruct → Detach` 视为幂等的兜底清理，而不是返回路径上的固定步骤。
6. Menu 被重新激活：`UStreetMenu::NativeOnActivated` → `BuildControls()`（若 Menu 实例从池中复用，Canvas 已有按钮则跳过；若新建实例则正常构建控件）→ 重新订阅输入方式 → `SetUserFocus` → `Refresh(true)`，菜单的滑入/卡片从右侧重新播放 180 ms；`GetDesiredInputConfig` 切回 `Menu` 模式。
7. 日志输出 `StreetUI activated 1`；已有走查步骤 17 验证返回主菜单；再次按 Esc/B/返回键则停用 Menu，露出下面的 District，日志 `StreetUI activated 0`（走查步骤 20–22、32–35）。

**“销毁了什么、保留了什么”**

| 对象/资源 | 返回时的变化 | 说明 |
| --- | --- | --- |
| 页面激活态 | `bIsActive=false` | 立即由 `DeactivateWidget` 触发 `NativeOnDeactivated` |
| FieldNotify 订阅 | 移除（`RemoveAllFieldValueChangedDelegates(this)`） | 先退订，关闭/清空引起的广播不会触发页面；配合旧请求取消，旧完成回调通常也不会执行 |
| 输入方式委托 | 移除（`RemoveAll(this)`） | 避免池化复用后重复回调 |
| 异步请求 | `CancelHandle` + `Reset` + `Generation` 增加 | 成功取消会阻止尚未执行的完成回调（包括已在延迟回调队列的回调）；`Ticket`/`Expected` 仅作防御性校验，旧回调通常不会到达 |
| `Poster` / `bLoading` | 清空 / false，并广播（已无页面订阅） | 页面关闭期间不保留海报引用 |
| `SelectedId` | **保留** | 重入恢复选择的依据 |
| UStreetEvents 的 Slate 树 | 先从 CommonUI 槽位/池缓存移除引用，最终在 Slate 包装引用归零并被销毁时释放 | `SStreetSurface`、按钮的 Slate 表现等随树销毁而释放；`UStreetSurface::ReleaseSlateResources` 会重置 `View`；释放时机取决于 Slate 引用 |
| UStreetEvents UObject | 进入 `FUserWidgetPool` 的 Inactive 列表；重入时可能复用，但不保证拿回同一实例 | `NativeDestruct` 仅在 Slate 包装销毁时调用，时机取决于 Slate 引用；也不代表 UObject 立即 GC |
| UMG WidgetTree 中的控件 | 若该 UObject 仍在池中并被复用，控件仍在其 `WidgetTree` 上；若新建实例则重新构建 | 复用实例由 `BuildControls` 的 `Canvas->GetChildrenCount()==1` 守卫避免重复添加 |
| UStreetModel | 保留，`SelectedId=Summer`、`Events`、`Pan`、12 张 `Art` 不动 | 只有短暂加载态被清 |
| Root/Stack | 保留 | 整局只在 `AStreetPlayer::EndPlay` 时移除 |

**重入恢复**

- 再按 Enter/A/点击活动入口 → `Root->Push(Events)`：此时 `Stack->GetNumWidgets()` 为 2（District + Menu），深度检查通过；CommonUI 按精确类向池请求 `UStreetEvents`：**可能取回上次释放的同类实例，也可能因池已清空/引用情况而新建，不保证是同一个 UObject**。若复用旧实例，Slate 会被重建，`BuildControls` 因 Canvas 已有控件而跳过；若新建实例，`BuildControls` 会重新创建控件。
- 源码注释“A pooled page gets its Slate tree before the CommonUI instance initializer. Defer model-dependent controls until activation.”（[StreetUI.cpp L250-L254](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L250-L254)）解释了为什么 `BuildControls` 不放在 `RebuildWidget`/`NativeConstruct`：池化页面在 CommonUI 的初始化 lambda 注入 `Root` 之前就已经拿到 Slate 树，此时 `Root` 可能还不可依赖；而 `NativeOnActivated` 时 `Root` 一定已经由 `Push` 注入。
- `NativeOnActivated` 重新注册三个字段委托；`OpenEvents()` 此时 `SelectedId` 仍是 `Summer`，`Index()` 返回 1（不是 `INDEX_NONE`），所以走 **`LoadSelection()` 而不是 `Select(0)`**：`Generation` 再递增，重新异步加载 `T_Summer`；`Poster` 从空变为 `T_Summer` 后再次触发淡入。
- 已有走查步骤 16–19 验证“Esc 回菜单 → Enter 回活动页”后索引仍为 1；步骤 28–29 验证鼠标返回主菜单后按手柄 A 仍恢复索引 3；步骤 30–31 再按十字键下到 4。这里只读日志与源码，未自行重跑。

### 4.6 状态机与合法转移

```mermaid
stateDiagram-v2
    [*] --> District
    District --> Menu: Forward / Esc / Enter / A / 左上点击 / Prompt / Shortcut
    Menu --> Events: Forward / Enter / A / 活动一览 / 活动速览 / Prompt
    Menu --> District: Back / Esc / B / 右键 / 左上点击
    Events --> Menu: Back / Esc / B / 右键 / 左上点击 / Prompt
    note right of Events
      Events 里的 Enter/Space/A 被消费但不前进
      Down/Up/滚轮/摇杆 Y 改变 SelectedId
    end note
```

| 状态 | `Stack->GetNumWidgets()` | 输入模式 | 活动页模型订阅 | Enhanced Input 平移 | 说明 |
| --- | --- | --- | --- | --- | --- |
| District（0） | 1（District） | `All` | 无 | 有效（Screen 守卫通过） | 启动默认；Pan 修改 `Model->Pan` |
| Menu（1） | 2（District + Menu） | `Menu` | 无 | 不生效（输入模式阻止分发 + Pan 守卫） | Menu 控件树随实例回池；重入不保证同一实例；Agent/仓库/设置仅展示 |
| Events（2） | 3（District + Menu + Events） | `Menu` | `SelectedId`/`Poster`/`bLoading` | 不生效 | 首次进入 `Select(0)`，恢复进入 `LoadSelection()` |
| 返回后 Menu | 2 | `Menu` | 已退订 | 不生效 | Events 回池；`SelectedId` 保留 |
| 返回后 District | 1 | `All` | 无 | 再次有效 | Menu 回池；`Pan` 保留 |

> 源码没有提供 District 与 Events 的直接跳转，也没有循环列表：活动页在索引 0 按 Up、索引 4 按 Down，按键与 `Step` 仍会被调用，随后 `Select(Index()+Direction)` 的 `Events.IsValidIndex` 失败并直接 return（不修改状态、不广播、不调用 `LoadSelection`），不环绕。`Events` 的空列表分支只把 `SelectedId` 设为 `None`，当前 5 项硬编码数据不会走到。

---

## 5. 生命周期与输入焦点专章

### 5.1 生命周期钩子表

| 阶段/钩子 | 谁调用 | 发生什么 | 注意点 |
| --- | --- | --- | --- |
| `AStreetGameMode::AStreetGameMode` | 引擎 | 设 `AStreetPlayer` 为控制器类、无 Pawn | 无 3D 世界负担 |
| `AStreetPlayer::BeginPlay` | 引擎 | 创建 Root、AddToViewport、可选启动走查、配置 Enhanced Input | 仅 `IsLocalController()` 执行 |
| `UStreetRoot::RebuildWidget` | UMG 首次取 Slate 时 | 创建 Model、Initialize、创建 Stack、设 RootWidget | `Model` 和 `Stack` 在 `Super::RebuildWidget` 前就绪 |
| `UStreetRoot::NativeConstruct` | UMG 构造时 | 空栈则 `Push(District)` | Root 不池化，通常只一次 |
| `UStreetPage::RebuildWidget` | UMG/池重建页面 Slate 时 | 首次创建 ScaleBox/SizeBox/Canvas/Surface | 池化页面重建 Slate 时 `Surface` 仍非空，跳过建树 |
| `UStreetPage::NativeOnActivated` | CommonUI `ActivateWidget` | BuildControls（复用实例跳过、新建实例构建）、输入方式订阅、事件页字段订阅/`OpenEvents`、`SetUserFocus`、`Refresh(true)` | `Root` 已由 `Push` 的初始化 lambda 注入 |
| `UStreetPage::NativeOnDeactivated` | CommonUI `DeactivateWidget` / 压栈替换 | `Detach()` → `Super`（广播 `OnDeactivated`，触发 Stack 弹栈逻辑） | 先清理再调 Super 是本项目写法的关键 |
| `UStreetPage::NativeDestruct` | Slate 包装（`SObjectWidget`）引用归零并销毁时 | `Detach()` → `Super::NativeDestruct()` | 时机取决于 Slate 引用，可能延后到后续清理；与停用可能重复；`Detach` 必须幂等 |
| `UStreetPage::NativeGetDesiredFocusTarget` | CommonUI 焦点逻辑 | 返回 `this` | 让页面本身作为期望焦点目标 |
| `UStreetPage::NativeOnPreviewKeyDown` | Slate 输入路由 | 先于子控件拦截 Esc/Enter/方向/WASD/手柄键 | 返回 `Handled` 阻止默认导航 |
| `UStreetPage::NativeOnAnalogValueChanged` | Slate 模拟轴输入 | 活动页读取 `Gamepad_LeftY` 做步进 | 只处理 Events；其他情况调 `Super` |
| `UStreetPage::NativeOnMouseWheel` | Slate 滚轮 | 活动页步进 | 其他页调 `Super` |
| `UStreetPage::NativeOnMouseButtonDown` | 鼠标按下（未被按钮消费的部分，如右键） | 非街区右键返回 | 返回 `Handled` |
| `UStreetButton` 委托 | Slate SButton | `OnClicked`→`Execute`，`OnHovered`→`Hover`，`OnUnhovered`→取消对应 Hover | 依赖 `OwnerPage` 弱指针；随页面控件树存续 |
| `UStreetModel::OpenEvents` | 活动页激活 | 设置 `bOpen`；首次 `Select(0)`，恢复选择则 `LoadSelection()` | 空数组防御分支 |
| `UStreetModel::CloseEvents` | 活动页停用（`Detach`） | 取消请求、清空海报与加载态，保留 `SelectedId` | 由页面先退订字段再调用 |
| `AStreetPlayer::EndPlay` | 控制器结束 | 移除 `StreetContext`、`Root->RemoveFromParent()` | 整个 UI 从视口移除；UObject 随后由 GC 处理 |

**Pool 语义的两个关键点**

1. **何时真正 `NativeDestruct`**：CommonUI 在返回/移除槽位时先把页面放回 `FUserWidgetPool`、清掉池缓存的 Slate 引用；CommonUI 的容器为了命中测试还会短暂保留已移除 SWidget 一帧。但 `NativeDestruct` 的触发点是 **Slate 包装（`SObjectWidget`）的引用归零并被销毁**，不是 `DeactivateWidget()` 的同步步骤。实际时机取决于 Slate 引用何时释放：CommonUI 的短暂持有、其他 Slate 引用都可能推迟它；它可能很快发生，也可能延后到更晚的清理/根 UI 释放。返回路径中能确定同步发生的是 `NativeOnDeactivated`；`NativeDestruct` 不应被假定为“返回后固定一帧”或“必定在重入前发生”。**源码同时覆写两者并都调用 `Detach()`**，就是为了不依赖精确时序。
2. **UObject 回池不是内存归零，也不保证重入拿回同一实例**：池中 Inactive 实例会保留其 UObject 与 WidgetTree 中的 UMG 子控件（按钮、Description、Surface 的 UMG 包装）。下次进入相同类页面时，`GetOrCreateInstance` 按精确类查找 Inactive 实例：找到时取用其中一个（**不保证是上次那个**；`TakeDerivedWidget` 重新构建 Slate），找不到则新建；`SStreetSurface` 若复用旧 UObject，因 `UStreetSurface::ReleaseSlateResources` 已 `View.Reset()`，会在重建时通过 `UStreetSurface::RebuildWidget` 新建。`BuildControls` 的 `GetChildrenCount()==1` 守卫防止复用实例重复加按钮；新实例则正常创建控件。若要做“彻底销毁/释放资源”的验证，应断在 `NativeDestruct` 与池回收处，而不是只断在 `DeactivateWidget`。

**`Detach` 的幂等性**

```cpp
void UStreetPage::Detach()
{
    if (auto* Input = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
        Input->OnInputMethodChangedNative.RemoveAll(this);
    if (Root && Screen == EStreetScreen::Events)
    {
        Root->Model->RemoveAllFieldValueChangedDelegates(this);
        Root->Model->CloseEvents();
    }
}
```

- 第二次调用 `RemoveAll`/`RemoveAllFieldValueChangedDelegates` 是无操作；`CloseEvents` 再次 `++Generation` 并清空已空的值（`UE_MVVM_SET_PROPERTY_VALUE` 对空→空/未变不广播）。因此它安全地同时挂了 `NativeOnDeactivated` 和 `NativeDestruct`。
- 注意 `Generation` 的绝对值会随清理调用次数增加；它只用于相等性校验，不是界面可见计数。面试中不要背“返回后 Generation 一定是 3”，应回答“单调递增，每次取消/重开都会增加”。

### 5.2 输入与焦点全路径

**焦点策略**

- `UStreetPage` 构造函数 `SetIsFocusable(true)`（[StreetUI.cpp L224-L227](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L224-L227)）。
- `UStreetPage::NativeGetDesiredFocusTarget()` 返回 `this`（[StreetUI.cpp L297](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L297)）；激活时显式 `SetUserFocus(GetOwningPlayer())`（[StreetUI.cpp L333](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L333)）。
- `UStreetButton` 构造函数 `InitIsFocusable(false)`：按钮不参与 Tab/方向键焦点与 CommonUI 自动导航。所有键盘/手柄确认由页面级 `NativeOnPreviewKeyDown` 处理；鼠标点击仍由 SButton 命中。
- 因页面被聚焦且覆写的是 `NativeOnPreviewKeyDown`，按键在“预览”阶段就先被页面拦截；返回 `Handled` 后不会继续冒泡去触发按钮/默认导航。事件未被页面匹配时（如 `Events` 上的未处理键）才走 `Super`。
- 页面激活还会查询 `UCommonInputSubsystem::GetCurrentInputType()`，并在 `OnInputMethodChangedNative` 变化时更新 `bGamepad` 后 `Refresh()`，所以绘制的按键提示会在 `Esc`/`B`、`Enter`/`A`、`A / D`/`LS`、`W / S`/`LS` 等文案间切换。

**输入路线对比**

| 输入 | 引擎路径 | StreetUI 落点 | 结果 |
| --- | --- | --- | --- |
| 街区 A/D 或左摇杆 X | Enhanced Input Subsystem 的 `StreetContext` → `BindAction(Triggered)` | `AStreetPlayer::Pan` | 仅 District 修改 `Pan`，Clamp 后重绘；菜单/活动页被输入模式与守卫挡住 |
| 键盘 Esc/Enter/Space/W/S/方向 | Slate 键盘事件 → 焦点页面 | `NativeOnPreviewKeyDown` | 页面级命令/步进；不是 Enhanced Input |
| 手柄 Menu/B/A/十字键 | Slate 键盘事件（手柄按键以 `FKey` 走键事件） | `NativeOnPreviewKeyDown` | 同上；B 在街区是 Forward，在菜单/活动页是 Back |
| 手柄左摇杆 Y | Slate 模拟轴事件 | `NativeOnAnalogValueChanged` | 仅活动页步进；`.35` 回中、`.6` 触发、`.22 s` 冷却 |
| 鼠标左键 | Slate HitTest → `SButton` | `UStreetButton::Click` → `UStreetPage::Execute` | 透明按钮按设计坐标命中；点击后按 `Action` 分发 |
| 鼠标悬停 | Slate Hover → `SButton` | `UStreetButton::Enter/Leave` → `UStreetPage::Hover` | 设置 `Hovered` 并 `Refresh()`；画面高亮由 Slate 绘制 |
| 鼠标右键 | Slate PointerDown（未被按钮消费时到页面） | `NativeOnMouseButtonDown` | 非街区 `Execute(Back)`；街区无动作 |
| 鼠标滚轮 | Slate Wheel | `NativeOnMouseWheel` | 活动页步进；其他页 `Super` |
| 手柄虚拟鼠标确认 | CommonUI 可选功能 | `CommonUI.ShouldVirtualAcceptSimulateMouseButton=0` 关闭 | 避免与页面按键确认重复；StreetUI 没有模拟鼠标路径 |

**键盘/手柄按键总表（严格按源码条件）**

| 输入键 | 街区 District | 主菜单 Menu | 活动页 Events |
| --- | --- | --- | --- |
| `Escape`（非 repeat） | `Execute(Forward)` → 进主菜单 | `Execute(Back)` → 回街区 | `Execute(Back)` → 回主菜单 |
| `Gamepad_FaceButton_Right`（B，非 repeat） | 同上（进主菜单） | Back | Back |
| `Gamepad_Special_Right`（Menu 提示键，非 repeat） | 同上（进主菜单） | Back | Back |
| `Enter` / `SpaceBar` / `Gamepad_FaceButton_Bottom`（A，非 repeat） | `Forward` → 主菜单 | `Forward` → 活动页 | 进入分支但 `Screen != Events` 为假，**已消费、无动作** |
| `Up` / `W` / `Gamepad_DPad_Up` | `Step(-1)`（非活动页无效果） | `Step(-1)`（无效果） | 上一个活动；首项仍命中按键/`Step`，`Select` 越界提前返回，不环绕 |
| `Down` / `S` / `Gamepad_DPad_Down` | `Step(1)`（无效果） | `Step(1)`（无效果） | 下一个活动；末项仍命中按键/`Step`，`Select` 越界提前返回，不环绕；不检查 `IsRepeat` |
| 左摇杆 Y | 未在页面处理（`Super`） | 未在页面处理（`Super`） | 超过 `.6` 且冷却结束才步进；`V>0` 上一步，`V<0` 下一步 |
| 鼠标滚轮 | `Super` | `Super` | 上滚 `-1`，下滚 `+1` |
| 右键 | 无动作 | 返回街区 | 返回主菜单 |

> `Gamepad_Special_Right` 对应 [StreetUI.md](../Portfolio/StreetUI.md#L7-L10) 中“手柄 Menu 键”的提示文字（`Page.bGamepad ? TEXT("Menu") : TEXT("Esc")`，见 [StreetSurface.cpp L116-L126](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L116-L126) 和 [StreetUI.cpp L381](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L381)）。`NativeOnPreviewKeyDown` 对 Esc/B/Menu 分支检查 `IsRepeat()`，对方向键不检查。

**鼠标命中矩形表（设计坐标，左上为原点）**

| 页面 | Action/按钮 | 矩形 | `Execute` 结果 |
| --- | --- | --- | --- |
| District | `Forward`（左上菜单图标） | `{62,48}-{183,143}` | 进主菜单 |
| District | `Prompt`（底部操作提示） | `{1540,940}-{1856,1025}` | 重映射 Forward → 进主菜单 |
| District | `Shortcut`（右上图标区） | `{1650,55}-{1734,138}` | 重映射 Forward → 进主菜单 |
| Menu | `Back` | `{58,44}-{220,124}` | `DeactivateWidget()` → 回街区 |
| Menu | `Forward`（“活动一览”大卡片） | `{1060,281}-{1810,482}` | 进活动页 |
| Menu | `Shortcut`（“活动速览”票券） | `{1024,728}-{1773,869}` | 重映射 Forward → 进活动页 |
| Menu | `Prompt`（底部提示） | `{1540,940}-{1830,1020}` | 重映射 Forward → 进活动页 |
| Events | `Back` | `{58,44}-{220,124}` | `DeactivateWidget()` → 回主菜单 |
| Events | `Prompt` | `{1540,940}-{1830,1020}` | 重映射 Back → 回主菜单 |
| Events | 第 `i` 项，`i=0..4` | `{83, 212+146i}-{565, 342+146i}` | `Select(i)` |

- 坐标与画面多数对齐，但有两个可见的细微不齐：活动页选中项的绘画坐标 `X = P.X + 12`，而按钮槽位仍在 `P.X`，即选中项的高亮框向右偏 12 像素而命中区不偏；主菜单的 `Ease` 动画期间，使用 `Shift` 的卡片从右侧 46 像素处滑到最终位置，而按钮槽位固定。这是“自绘坐标 + 固定 UMG 命中槽”架构的已知代价，面试里可以作为“如何进一步统一”的讨论点。
- 透明按钮的悬停/点击依赖 `SButton` 的默认可见性；`Surface` 被设为 `HitTestInvisible`，避免 Slate 绘画层抢走鼠标。`Description` 也是 `HitTestInvisible`，不会挡住活动项按钮。

**输入模式与焦点相关配置的关系**

- `GetDesiredInputConfig` 是项目覆写；CommonUI 按它把当前页面的输入配置应用到游戏视口。街区 `All` 时 Enhanced Input 和 Slate 都能收到输入；菜单/活动页 `Menu` 时只保留 UI 输入。`ReviewStreetUI` 用 `FSlateApplication::ProcessKeyDownEvent/ProcessKeyUpEvent` 和 `GetHittestGrid().GetBubblePath` 直接走 Slate 路径，所以自动走查能覆盖键盘与命中测试，但**不能替代真实手柄设备验证**（[StreetUI.md L25-L27](../Portfolio/StreetUI.md#L23-L27) 也明确了这一点）。
- `DefaultGame.ini` 的三个 CVar（`CheckKeyboardFocusAndParentage=1`、`DisallowUserFocusedWidgetForPendingFocusRecipient=1`、`FallbackToDesiredOnAutoRestoreFailure=1`）是 CommonUI 焦点归属/恢复相关检查的开关，配合页面显式 `SetUserFocus` 与 `NativeGetDesiredFocusTarget` 使用。项目不依赖焦点自动在五个按钮间移动。

---

## 6. 异步加载与状态一致性

### 6.1 请求生命周期

| 阶段 | 代码 | 说明 |
| --- | --- | --- |
| 发起 | `UStreetModel::LoadSelection`（[StreetModel.cpp L75-L91](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L75-L91)） | `InvalidateRequest()` 后清空 `Poster`、置 `bLoading=true`，再 `RequestAsyncLoad(Path, WeakLambda)` |
| 取消 | `UStreetModel::InvalidateRequest`（[StreetModel.cpp L53-L58](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L53-L58)） | `++Generation`；若有 `Request`，先 `CancelHandle()` 再 `Reset()`。成功取消会阻止该请求尚未执行的完成回调（包括已在延迟回调队列中的情况）；项目未绑定取消委托 |
| 正常完成 | 最新请求的回调 lambda | 防御性校验通过后 `Poster = Cast<UTexture2D>(Path.ResolveObject())`、`bLoading = false` |
| 防御分支 | 回调 lambda（正常路径不应命中） | 若回调仍被调用且 `bOpen`/`Ticket`/`Expected` 条件不满足，则直接 return、不修改字段；正常情况下旧完成回调已被 `CancelHandle` 阻止 |
| 创建失败/解析为空 | `LoadSelection` 末尾 + 成功回调解引用 | `Request` 为空则 `bLoading=false`；`Poster` 保持空，界面显示“暂无活动图片” |

### 6.2 取消机制与防御性校验

**引擎依据（本机 UE 5.8.4）**：`D:/UE_5.8/Engine/Source/Runtime/Engine/Classes/Engine/StreamableManager.h` 的 `FStreamableHandle::CancelHandle()` 注释（第 322-326 行）写明：

```cpp
/**
 * Cancel a request, callable from within the manager or externally
 * This will immediately release the handle even if it is still in progress, and call the cancel callback if bound
 * This stops the completion callback from happening, even if it is in the delayed callback queue
 */
```

项目在 `InvalidateRequest` 中调用 `CancelHandle()`，随后 `Request.Reset()`（[StreetModel.cpp L53-L58](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L53-L58)）。据此：

- **成功取消会阻止该请求尚未执行的完成回调，即使它已经进入延迟回调队列。** 如果完成回调早已执行过，自然没有第二个旧回调；如果加载已完成但回调仍在延迟队列，`CancelHandle` 仍会阻止它。
- 因此正常切换后**旧请求的完成回调通常不会到达**，`Ticket`/`Expected` 校验的拒绝分支通常不会命中。真正防止旧海报覆盖新状态的主要机制是 `InvalidateRequest → CancelHandle`，而不是等到回调里再比较序号。
- `Ticket == Generation`、`SelectedId == Expected`、`bOpen` 和弱引用是**防御性校验/保护**：成本低，能在取消未覆盖的异常路径、未来代码改动或生命周期边界下避免错误写入；不能把“旧回调被拒绝”讲成正常流程的固定步骤。

回调（[StreetModel.cpp L83-L89](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L83-L89)）：

```cpp
Request = UAssetManager::GetStreamableManager().RequestAsyncLoad(Path,
    FStreamableDelegate::CreateWeakLambda(this,[this,Ticket,Expected,Path]()
    {
        if (!bOpen || Ticket != Generation || SelectedId != Expected) return;
        UE_MVVM_SET_PROPERTY_VALUE(Poster, TObjectPtr<UTexture2D>(Cast<UTexture2D>(Path.ResolveObject())));
        UE_MVVM_SET_PROPERTY_VALUE(bLoading, false);
    }));
if (!Request) { UE_MVVM_SET_PROPERTY_VALUE(bLoading, false); }
```

| 机制 | 角色 | 说明 |
| --- | --- | --- |
| `InvalidateRequest → CancelHandle → Request.Reset` | **主要机制** | 取消旧请求，阻止其尚未执行的完成回调（含延迟回调队列）；`Reset` 释放项目持有的句柄引用。旧回调通常不会到达 |
| `Ticket == Generation` | 防御性校验 | 如果回调仍以旧序号进入，拒绝写入；正常取消路径不会命中该拒绝分支，用于兜底异常/未来改动 |
| `SelectedId == Expected` | 防御性校验 | 再核对活动 ID，防止旧 ID 的结果写入新选择；正常情况下与 `Ticket` 一起成立 |
| `bOpen` | 状态守卫 | 页面已关闭时拒绝写回；正常关闭时 `CloseEvents` 已先取消请求，通常没有回调可到达 |
| 弱引用 `CreateWeakLambda(this, ...)` | 生命周期保护 | Model/Root 先销毁时，回调不访问悬空指针 |

- **标题/描述/海报一致性**：`Select` 先改 `SelectedId`（视图立刻显示新标题/描述），紧接着 `LoadSelection` 清 `Poster` 并置 `bLoading=true`；同一个调用栈内不会插入一帧“新标题 + 旧海报”的稳定画面。新海报只在最新请求的回调通过防御性校验后写入，所以列表/标题/海报一致。（注意 `FieldNotify` 回调是同步的，`Refresh()` 只是标脏，真正 `OnPaint` 在帧末/下一帧统一进行。）
- **失败表现**：如果贴图对象解析为空，`Poster` 被设回空、`bLoading=false`，画面进入 `else` 分支显示“暂无活动图片”。没有重试、超时提示、错误码或占位图之外的日志（失败路径没有 `UE_LOG`）。这与 [StreetUI.md L31](../Portfolio/StreetUI.md#L29-L32) 中“无联网、领奖和存档”的范围声明一致——本地演示数据也不提供远程错误恢复。
- **线程模型**：`RequestAsyncLoad` 的 `FStreamableDelegate` 在游戏线程回调（这是 UE StreamableManager 的常规语义）；项目没有跨线程共享状态的锁，所有字段修改都在游戏线程串行发生。`FieldNotify` 广播也是同步的，页面 lambda 中调用的 `Refresh` 只是标脏，真正 `OnPaint` 在帧末/下一帧统一进行。

### 6.3 三种典型场景与预期

以下场景都从首次进入活动页后的状态开始：`SelectedId=Concert`、`Index()==0`、`Generation=1`。字段值未变化时不会广播（见 2.4 与 6.4）。

**场景 A：初始海报 `T_Concert` 已完成，完成回调已执行**

- 切换前：`Poster=T_Concert`、`bLoading=false`、`Request` 是已完成句柄。
- 按一次 Down：`Select(1)` 把 `SelectedId` 改为 `Summer` 并广播；`LoadSelection` 把 `Generation` 增为 2，`CancelHandle()` 清理已完成句柄（完成回调已执行，没有待取消的旧回调）后 `Reset()`；`Poster: T_Concert→null` 广播；`bLoading: false→true` 广播；随后 `RequestAsyncLoad(T_Summer)`，`Ticket=2`、`Expected=Summer`。
- 页面 FieldNotify lambda 依次命中 5 次：`SelectedId` → `Poster(null)` → `bLoading(true)` →（最新 `T_Summer` 回调）`Poster(T_Summer)` → `bLoading(false)`。前三次都是 `Refresh(false)`；`Poster(T_Summer)` 时 `Refresh(true)` 启动淡入；`bLoading(false)` 时 `Refresh(false)`。
- 旧回调与断点：`T_Concert` 不会再有完成回调；应断在 `InvalidateRequest` 观察取消，并断在 `T_Summer` 的最新回调观察成功，**不要等待“旧回调被 Ticket 拒绝”**。

**场景 B：初始海报 `T_Concert` 仍在加载，完成回调尚未执行（包括已在延迟回调队列）**

- 切换前：`Poster=nullptr`、`bLoading=true`，`T_Concert` 请求进行中或其完成回调已排入延迟队列。
- 按一次 Down：`Select(1)` 广播 `SelectedId=Summer`；`LoadSelection` 把 `Generation` 增为 2，`CancelHandle()` 成功取消会阻止 `T_Concert` 尚未执行的完成回调（即使已在延迟队列），随后 `Reset()`；`Poster` 仍为 `nullptr`、`bLoading` 仍为 `true`，两次赋值值未变，**不广播**；发起 `T_Summer`（`Ticket=2`）。
- 页面 FieldNotify lambda 依次命中 3 次：`SelectedId` →（最新 `T_Summer` 回调）`Poster(T_Summer)` → `bLoading(false)`；`Poster(T_Summer)` 时 `Refresh(true)`，`bLoading(false)` 时 `Refresh(false)`。
- 旧回调与断点：`T_Concert` 完成回调不应执行；断在 `InvalidateRequest` 与 `T_Summer` 最新回调。若旧回调断点真的命中，属于与预期不符，应先检查取消是否在此之前已被执行/绕过，或切换发生时 `T_Concert` 回调是否早已执行（那就落入场景 A 的切换前状态）。

**场景 C：连续切两次（在 `T_Summer` 尚未完成时再按一次 Down）**

- 以 `Concert(0) → Summer(1) → Pinball(2)` 为例：第二次 Down 前 `SelectedId=Summer`、`Generation=2`，`Poster` 通常为 `nullptr`、`bLoading` 通常为 `true`（`T_Summer` 未完成）。
- 第二次 Down：`Select(2)` 把 `SelectedId` 改为 `Pinball` 并广播；`LoadSelection` 把 `Generation` 增为 3，`CancelHandle()` 取消 `T_Summer`（成功取消阻止其尚未执行的完成回调），`Reset()` 后发起 `T_Pinball`（`Ticket=3`）；此时 `Poster`/`bLoading` 与切换前相同，不因这两次赋值广播。
- 页面 FieldNotify lambda 的命中：最少包含 `SelectedId(Summer)`、`SelectedId(Pinball)`、最新 `Poster(T_Pinball)`、`bLoading(false)` 4 次；若第一次 Down 前 `T_Concert` 已完成，第一次 Down 还会先产生 `Poster(null)`、`bLoading(true)` 两次广播，总数变为 6 次（前提是 `T_Summer` 一直未完成）。关键是：**中间 `T_Concert`、`T_Summer` 的完成回调都不应执行，只有最新 `T_Pinball` 回调会到达并写入**。
- 若 `T_Summer` 在第二次 Down 前已经完成，则第二次 Down 的切换前状态是 `Poster=T_Summer`、`bLoading=false`，按场景 A 的规律会多出 `Poster(T_Summer→null)`、`bLoading(false→true)` 两次广播；不要在未确认前一请求是否完成时把 lambda 次数写死。
- 旧回调与断点：两次 `InvalidateRequest` 都应命中并分别取消 `T_Concert`、`T_Summer`；断在最新 `T_Pinball` 回调；`Ticket/SelectedId` 不匹配的拒绝分支在正常路径不应命中。

> 不管哪种场景，**成功标准都是“旧完成回调不出现、最新回调通过校验并写入正确 Poster”**，而不是“观察到旧回调被 Ticket 拒绝”。调试时应把断点放在 `UStreetModel::InvalidateRequest`（确认取消）和最新请求的完成回调（确认结果）。

### 6.4 字段通知与视图响应对照

**前提：FieldNotify 只在字段值真正变化时触发。** `UE_MVVM_SET_PROPERTY_VALUE` 先比较新旧值，相等时不赋值也不广播；因此三个字段共用一个页面 lambda，但每次只有实际变化的字段会进入它。

| 字段变化 | 触发位置 | 页面 lambda 反应 | 画面/UI 结果 |
| --- | --- | --- | --- |
| `SelectedId: None→Concert`（首次） | `OpenEvents → Select(0)` | `UpdateDescription()`；`Refresh(false)` | 标题/列表/日期随 `VM.Index()` 变；描述变；海报区暂时加载中 |
| `Poster: null→T_Concert` | 加载回调 | `Refresh(true)` | 海报开始淡入、标题位移动画 |
| `bLoading: true→false` | 加载回调 | `Refresh(false)` | 停止显示“加载中…”（Poster 已先写入） |
| `SelectedId: Concert→Summer` | `Select(1)` | `UpdateDescription()`；`Refresh(false)` | 列表/标题/日期/描述马上变；随后 `Poster` 被清空/`bLoading` 变 true |
| `Poster: T_Concert→null`（仅当原值非空） | `LoadSelection` | `Refresh(false)` | 若此前有旧海报，立即消失并显示加载中；原本已空则不触发 |
| `bLoading: false→true`（仅当原值为 false） | `LoadSelection` | `Refresh(false)` | 原本已 true 则不触发 |
| `Poster: null→T_Summer` | 新回调 | `Refresh(true)` | 新海报淡入 |
| `bLoading: true→false` | 新回调 | `Refresh(false)` | 仅重绘，不再启动新动画 |
| `CloseEvents` 清空 `Poster/bLoading` | `NativeOnDeactivated → Detach` | 页面已先退订，不会回调 | 页面已停用 |

未变化时不触发页面 lambda：例如场景 B 中 `Poster: null→null`、`bLoading: true→true` 都不会进入 lambda；`CloseEvents` 因为先调用 `RemoveAllFieldValueChangedDelegates(this)` 再清字段，页面也不会收到回调。不要用固定“每次三条通知”记这段流程。

**为什么 `SelectedId` 的变更用 `UpdateDescription` 更新 UMG 文本，而列表标题却不需要 UMG 刷新？** 因为 `Description` 是独立于 Slate 的 `UTextBlock`，Slate 的 `FCanvasUI` 不会画它；`UpdateDescription` 直接读 `VM->Events[VM->Index()].Description` 并 `SetText`。列表、标题、日期、海报都是 Slate 在 `OnPaint` 时从 `VM` 现读的，FieldNotify 只负责请求 `Refresh`（标脏），不负责传数据。

---

## 7. 性能、工程取舍与局限

### 7.1 已经落实到代码里的性能设计

1. **一个 Slate 叶子替代大量视觉 UMG 控件**：`SStreetSurface` 在 `OnPaint` 中一次画完静态布局；UMG 只保留少量不可见按钮和活动页的一个 `Description`。这减少了 UObject、Slate 布局节点与控件导航成本（[StreetSurface.cpp L305-L359](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L305-L359)）。
2. **不靠 Tick**：`SStreetSurface::Construct` 里 `SetCanTick(false)`；平时没有逐帧 Tick；只有 180 ms `Refresh(true)` 动画期间由 Slate ActiveTimer 驱动重绘，`Advance` 在 `Alpha<1` 时返回 Continue，结束后返回 Stop。
3. **失效驱动而非持续绘制**：悬停、平移、字段变化才 `Invalidate(Paint)`；`Pan` 只在 `Offset != Prev` 时刷新；没有每帧无条件重绘。
4. **按需异步加载海报**：启动时只同步载入 12 张高频 UI 贴图，五张海报分别在活动页选中时通过 `RequestAsyncLoad` 加载；快速切换时取消旧请求，成功取消会阻止尚未执行的完成回调（包括延迟队列）；序号/ID 作为防御性校验，正常路径通常不触发拒绝分支。
5. **池化复用页面**：页面栈按精确类从池中复用 UObject（**不保证每次同一实例**），在复用时避免重复创建 UObject/UMG 控件树；复用实例的 `BuildControls` 通过 `Canvas->GetChildrenCount()==1` 只建一次，新建实例则正常构建。
6. **不捕获鼠标**：`NoCapture`/`DoNotLock`/光标可见，输入模式 `All` 只用于街区，减少菜单/活动页误触游戏输入。
7. **资源导入设置**：17 张贴图由 [ImportStreetUI.py](../Portfolio/Tools/ImportStreetUI.py#L29-L36) 设为 UI 纹理组、`TC_EDITOR_ICON`、不生成 Mipmap、`never_stream=true`、sRGB；字体作为 UFS 资源按需懒加载（`EFontLoadingPolicy::LazyLoad`）。

### 7.2 成本与风险（从代码直接可见）

| 点 | 现状 | 影响/边界 |
| --- | --- | --- |
| 全量自绘 | 每次 `OnPaint` 都按当前屏重新提交所有绘制元素（背景、24 块 `Pattern`、文字、渐变、线条、海报），没有 `RetainerBox`/离屏缓存 | 对这个固定 5 项、1920×1080 的 UI 足够；若列表变长或高频重绘，提交量和文本测量成本线性上升 |
| 文本测量 | `FCanvasUI::Text` 在 `CenterWidth>0` 时每次绘制都调用 `GetFontMeasureService()->Measure`；一些文本每帧 `FString::Printf`；`Index()` 每次 `IndexOfByPredicate` 线性扫描 | 当前数据量小；扩展为大量条目时应缓存测量结果/索引或把列表文本交给控件布局 |
| 绘制资源构造 | 每次 `Box` 构造 `FSlateRoundedBoxBrush`，每次 `Draw` 构造 `FSlateBrush`，`Fade`/`Arrow` 构造临时数组 | 简化了代码，但增加每帧临时对象分配；可改为成员缓存（非现状） |
| 同步启动加载 | `Initialize` 同步 `TryLoad` 12 张贴图 | 若贴图缺失会有 `ensureMsgf`，启动时可能有同步 IO/解码开销；不走异步预加载 |
| 贴图常驻 | `Model->Art` 持 12 张；异步海报由 `Request`/`Poster` 引用；`CloseEvents` 释放引用并取消请求 | 取消句柄和清空 `Poster` 不等于引擎立刻从物理内存卸载所有已加载包；释放时机还受 StreamableManager/GC 管理。池中尚未释放的 Inactive UObject 也会保留其 UMG 控件；重入也不保证取回同一实例 |
| 命中区固定 | `FStreetLayout` 是常量；Menu 动画期间按钮不随 `Shift` 偏移；Events 选中项绘制 `X+12` 而命中槽不偏移 | 视觉与点击在边界处有几像素/几十毫秒的不同步；应作为优化点而不是“全部完美对齐” |
| 输入阈值 | 键盘/手柄方向键不查 `IsRepeat()`，左摇杆自定义 `.22 s` 冷却，滚轮用正负号一次一项 | 键盘长按会按系统键重复速度频繁切换；不同设备手感需单独调参 |
| 字体 | 直接使用 `Content/StreetFonts` 原始字体并 `MakeShared<FCompositeFont>`；Description 用独立 CompositeFont | 缺字/缺文件没有回退或本地化方案；新增语言需自行处理 |

### 7.3 功能范围与明确未实现项

以下边界有 [StreetUI.md L29-L33](../Portfolio/StreetUI.md#L29-L32) 和源码共同支持：

- 只有 5 个写死在 `UStreetModel::Initialize` 的本地活动；无网络请求、无领奖、无存档、无登录/账号系统。
- 主菜单的“代理人”“仓库”“设置”只画出来，不创建按钮/动作/子页面；不能点击进入。
- 没有 3D 场景、角色、音频或物理；街景只是 556×248 的 `T_SixthStreet` 背景图横向平移（`FCanvasUI::District`），不是开放世界或相机控制。
- 没有联网/多语言/移动端/触屏分支；大部分文本是硬编码中文，`Text()` 用中英文字体切换，但没有多语言表。
- 活动页固定 5 项；虽然 `FCanvasUI::Events` 循环 `VM.Events.Num()`，但选中项坐标公式、底部 5 个指示条、左右面板尺寸和布局常量都是围绕这组数据设计的，不能直接当作任意长度的通用列表。
- 自动走查通过 Slate 注入按键与命中测试，**没有验证实体手柄**；文档明确“实机手柄仍需单独验证”（[StreetUI.md L25-L27](../Portfolio/StreetUI.md#L23-L27)）。
- 异步失败没有重试/错误提示页；空活动列表只设置 `SelectedId=None` 并在 Slate 画“暂无活动”，不是完整的空状态/异常状态流程。
- `AStreetPlayer` 对 `Cast<UEnhancedInputComponent>` 失败是静默跳过；没有保证在改默认输入类后仍能工作的启动诊断。

### 7.4 如果面试官问“怎么改进”（以下不是现状）

- 将 `FStreetLayout` 与绘制坐标进一步统一成同一份布局数据；动画期间同步移动命中区，或让命中区由绘制数据派生。
- 将高频文本测量、`FString::Printf` 和临时 Brush 缓存在 `FCanvasUI`/`SStreetSurface` 成员中；必要时使用 `RetainerBox` 或把静态背景画到缓存层。
- 预加载/缓存五张海报（在内存与首开时延间权衡），并保留当前的取消 + 双重校验；为失败增加可恢复占位与日志。
- 输入层做成数据驱动（按键映射、长按/重复节奏、手柄协议可配置），并接入 CommonUI 的 UI Action 绑定或 `EnhancedInput` 的 UI 映射；保留当前页面焦点策略时，应明确键盘重复节流。
- 页面状态/数据扩展到数据驱动列表时，采用本地化文本表、`UListView`/Slate 虚拟化或分页，而不是继续硬编码 5 项坐标。
- 将“返回清理”抽出统一的 `CloseEvents`/订阅管理约定，继续保证 `Detach` 幂等；为池化复用增加自动化断言（例如 `BuildControls` 不重复添加子项）。

---

## 8. Visual Studio 断点实验

> 前提：本讲义不要求你改工程或重新编译；以下实验需要本地已有 Development 符号（按 [StreetUI.md L35-L36](../Portfolio/StreetUI.md#L35-L36) 的 `Build.bat PortfolioEditor Win64 Development ...` 可重建）。先用 [RunStreetUI.cmd](../Portfolio/RunStreetUI.cmd#L10-L16) 的独立窗口模式，**不要用 PIE 验证 Esc**，因为 PIE 把 Esc 用作停止键。调试方式二选一：在 VS 里以 `UnrealEditor.exe` 启动 `Portfolio.uproject`，沿用脚本里的 `-game -windowed -ResX=1440 -ResY=810 ... -DisablePlugins=ModelContextProtocol,MCPClientToolset,ToolsetRegistry` 参数；或先运行独立窗口，再用 VS 的“附加到进程（Attach to Process）”附加 `UnrealEditor.exe`（选本机、本机代码）。要抓启动阶段断点，用“启动时附加/在 VS 中启动”而不是等启动完再附加。
>
> **PIE 实验提示**：如果只能在 PIE 里做返回实验，用**鼠标右键**返回（非街区右键触发 `NativeOnMouseButtonDown → Execute(Back)`），或点击左上返回按钮；不要在 PIE 中按 Esc 验证返回，因为 Esc 会停止 PIE。完整的 Esc/键盘/手柄路径仍应在独立 `-game` 窗口验证。
>
> **断点策略**：异步部分主要断在 `InvalidateRequest`（观察取消）和**最新请求**的完成回调（观察成功）；成功取消会阻止旧请求尚未执行的完成回调（含延迟队列），所以不要把“旧回调被 `Ticket`/`Expected` 拒绝”当成常规命中或成功标准。`FieldNotify` 只在值变化时命中；末项按方向键仍会命中按键与 `Step`，但 `Select` 会提前返回。

### 8.1 推荐断点表

| # | 断点位置 | 操作 | 预期观察 |
| --- | --- | --- | --- |
| 1 | `AStreetPlayer::BeginPlay`（[StreetUI.cpp L115-L140](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L115-L140)） | 启动；在 L117 / L120 / L121 后单步 | `IsLocalController()` 为 true；`bShowMouseCursor` 变 true；`CreateWidget` 后 `Root` 非空；`AddToViewport` 触发 Root 重建 |
| 2 | `UStreetRoot::NativeConstruct`（[StreetUI.cpp L173-L177](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L173-L177)） | 启动 | `Stack->GetNumWidgets()` 为 0，单步进入 `Push(District)`；查看 `Model` 是否已在 `RebuildWidget` 中初始化（`Events.Num()==5`、`Art.Num()==12`） |
| 3 | `UStreetRoot::Push`（[StreetUI.cpp L184-L190](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L184-L190)） | 启动、进入菜单、进入活动页、返回 | 每次 `GetNumWidgets() == (int32)Screen` 才压栈；依次看到 count=0/1/2；返回后 count 递减；尝试直接跳级时会在第 186 行提前 return |
| 4 | `UStreetPage::NativeOnActivated`（[StreetUI.cpp L305-L336](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L305-L336)） | 各页面切换 | `Screen` 为 0/1/2；`Root` 已在激活前注入；Events 分支会执行字段订阅、`OpenEvents()`、`SetUserFocus`、`Refresh(true)`；日志 `StreetUI activated N` |
| 5 | `UStreetPage::NativeOnPreviewKeyDown`（[StreetUI.cpp L378-L393](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L378-L393)） | 活动页按一次 Down | 断在 `K == EKeys::Down`，单步进 `Step(1)`；`Event.IsRepeat()` 在此分支未被使用。**即使已在末项（索引 4）再按 Down，本断点与 `Step` 仍会命中**；只是随后 `Select(5)` 在 `Events.IsValidIndex` 处提前 return |
| 6 | `UStreetModel::Select`（[StreetModel.cpp L68-L73](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L68-L73)）与 `LoadSelection`（[L75-L91](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L75-L91)） | 活动页从 0 按 Down | `NewIndex==1`；`SelectedId` 由 `Concert` 变 `Summer`；`Generation` 由 1 变 2；call stack 回到 `Step → NativeOnPreviewKeyDown`。`LoadSelection` 内 `Poster`/`bLoading` 是否触发 FieldNotify 取决于旧值是否变化（见 6.3 场景 A/B） |
| 7 | 活动页 FieldNotify lambda（[StreetUI.cpp L324-L328](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L324-L328)） | 上下切换、海报完成 | **只在字段值变化时命中**，不是每次赋值都进入。场景 A：`SelectedId → Poster(null) → bLoading(true) → Poster(T_Summer) → bLoading(false)`；场景 B：`SelectedId → Poster(T_Summer) → bLoading(false)`；连续切两次见 6.3 场景 C。`Changed==Poster && Poster!=nullptr` 时 `Refresh(true)`；`UpdateDescription` 只在 `SelectedId` 分支执行 |
| 8 | 取消与最新回调：`UStreetModel::InvalidateRequest`（[StreetModel.cpp L53-L58](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L53-L58)）与完成回调（[L83-L89](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L83-L89)） | 初始海报已完成/仍在加载时按 Down；或连续按 Down 2~3 次；或在加载中返回 | `InvalidateRequest` 每次切换命中，`Generation` 递增；旧请求仍有未执行完成回调时，成功 `CancelHandle` 会阻止它（即使已进入延迟回调队列）。正常**只命中最新请求的回调**（如 `T_Summer`/`T_Pinball`），其中 `bOpen`、`Ticket==Generation`、`SelectedId==Expected` 均成立。`Ticket/Expected` 不匹配分支正常不命中；不要等旧回调断点 |
| 9 | `SStreetSurface::Refresh` / `Advance`（[StreetSurface.cpp L316-L353](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L316-L353)） | 进入菜单/活动页，等待海报完成 | `Refresh(true)` 设置新的 `StartTime` 并注册 ActiveTimer；`Advance` 中 `Alpha` 从 0 到 1，`Ease=1-(1-Alpha)^3`；最后 `Stop`；之后不会继续命中（除非新的 Refresh） |
| 10 | `UStreetPage::NativeOnDeactivated` / `Detach`（[StreetUI.cpp L338-L350](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L338-L350)）与 `CloseEvents`（[StreetModel.cpp L60-L66](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L60-L66)） | 活动页按 Esc/点返回；**PIE 中改用鼠标右键返回**（不要用 Esc） | 先 `Detach`：移除输入方式委托、移除字段委托、`CloseEvents`（取消在途请求，成功取消会阻止其未执行完成回调）；再 `Super::NativeOnDeactivated`；日志 `StreetUI activated 1`；`SelectedId` 仍为 `Summer`，`Poster` 为空，`bLoading=false`；`Generation` 增加。字段是在退订后才清空，因此页面 FieldNotify lambda 不会因关闭再命中 |
| 11 | `UStreetPage::NativeDestruct`（[StreetUI.cpp L350](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L350)） | 返回后继续运行；可配合“回池后重入” | 只有 Slate 包装（`SObjectWidget`）引用归零并销毁时才命中，**时机取决于 Slate 引用**（CommonUI 短暂持有、其他 Slate 引用等都可能推迟），不保证返回后立刻或固定帧数发生，可能更晚才命中。命中时再次 `NativeDestruct → Detach → CloseEvents`（幂等）；重入活动页**不保证 `this` 与上次相同**（可能复用池中旧实例，也可能新建） |
| 12 | `AStreetPlayer::EndPlay`（[StreetUI.cpp L151-L158](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L151-L158)） | 关闭独立游戏窗口/退出 | 若 `StreetContext` 有效则 `RemoveMappingContext`；`Root->RemoveFromParent()`；随后 `Super::EndPlay` |
| 13 | 末项/首项边界：`UStreetPage::Step`（[StreetUI.cpp L373-L376](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L373-L376)）与 `UStreetModel::Select`（[StreetModel.cpp L68-L73](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L68-L73)） | 活动页已在索引 4（末项）再按 Down；或已在索引 0 再按 Up | 按键断点与 `Step` 仍命中；`Select(5)`（或 Up 的 `-1`）进入函数后在第 70 行 `!Events.IsValidIndex(NewIndex)` 提前 return；`SelectedId` 未变，不触发 FieldNotify，不调用 `LoadSelection`、不发新请求，画面保持末项/首项。**不要期待“越界不进入 Step 或 Select”** |

### 8.2 VS 观察项与预期调用栈

- **Watch 建议**：`Root->Top()->Screen`、`Root->Top()->Hovered`、`Root->Top()->bGamepad`、`Root->Model->SelectedId`、`Root->Model->Poster`、`Root->Model->bLoading`、`Root->Model->Pan`、`Root->Model->Index()`。`Generation`、`bOpen`、`Request`、`Stack` 是私有成员；最稳妥的方式是在对应的 `Select`/`LoadSelection`/`Push` 成员函数断点里看 `this`/局部变量，或展开 VS 的 `Locals/Autos`，而不要依赖所有调用点都能在 Watch 直接访问私有字段。验证取消时，在 `InvalidateRequest` 断点里观察 `Request` 是否存在、`Generation` 是否递增；步过 `CancelHandle()` 后可在 `Request.Reset()` 之前看 `Request->WasCanceled()`。
- **按一次 Down 的预期调用栈（从页内向外）**：
  `UStreetModel::LoadSelection` ← `UStreetModel::Select` ← `UStreetPage::Step` ← `UStreetPage::NativeOnPreviewKeyDown` ← Slate/UMG 输入分发。
- **末项/首项按键的调用栈**：在活动页索引 4 按 Down（或索引 0 按 Up），仍会依次命中 `NativeOnPreviewKeyDown`、`Step` 并进入 `Select`；但 `Select` 在 `Events.IsValidIndex(NewIndex)` 处直接返回，不会继续到 `LoadSelection`。因此按键与 `Step` 断点命中是正常的，别把它误判成“没有越界保护”。
- **异步回调的调用栈**不再是输入链：它从 StreamableManager 的完成/回调路径进入 `UStreetModel::LoadSelection` 的 lambda。正常情况下只会看到**最新请求**的完成回调（如 `T_Summer`/`T_Pinball`）；旧请求的完成回调已由 `CancelHandle` 阻止，通常不会命中。单步时应确认 `Ticket == Generation`、`SelectedId == Expected`、`bOpen == true` 后才赋值；`Ticket/Expected` 不匹配是防御分支，正常不命中。之后 FieldNotify 同步回调进入 `UStreetPage` 的 lambda，最终到 `SStreetSurface::Refresh`。
- **返回的调用栈**：`UStreetPage::Execute`（Back）→ `UCommonActivatableWidget::DeactivateWidget` → `UStreetPage::NativeOnDeactivated` → `UStreetPage::Detach` → `UStreetModel::CloseEvents` → `Super::NativeOnDeactivated`。`CloseEvents` 中的 `InvalidateRequest` 会取消在途请求；如果完成回调尚未执行（包括已在延迟队列），它不会在返回后到达。`NativeDestruct` 是另一条只在 Slate 包装引用归零并销毁时才出现的栈，可能晚于返回、也可能更晚才发生，不要误以为它在 `Execute` 返回前或固定一帧后必然已执行。
- **条件断点**：`SStreetSurface::OnPaint` 在动画期间每帧都可能命中。可加条件，例如 `Page.IsValid() && Page->Screen == EStreetScreen::Events && Page->Root && Page->Root->Model && Page->Root->Model->Poster` 来只在海报出现后停下；或断在 `FCanvasUI::Events`（[StreetSurface.cpp L234-L303](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L234-L303)）而不是 `OnPaint`。不要在 `Advance` 每帧无条件停下，否则断点期间进程暂停、恢复后 `Now - StartTime` 可能突然变大，动画可能直接跳到末态，影响你观察 `Ease` 的中间过程。
- **取消与快速切换实验**：把主断点放在 `UStreetModel::InvalidateRequest`（[StreetModel.cpp L53-L58](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L53-L58)）和**最新请求**的完成回调（[L83-L89](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L83-L89)），配合 `LoadSelection` 与页面 FieldNotify lambda；分别按 6.3 的三个场景验证：
  - **A（初始 `T_Concert` 已完成）**：切到 Summer 时 `InvalidateRequest` 命中、`Generation` 递增；旧 `T_Concert` 不会有完成回调；只等 `T_Summer` 最新回调；页面 lambda 命中 5 次（`SelectedId`、`Poster(null)`、`bLoading(true)`、`Poster(T_Summer)`、`bLoading(false)`）。
  - **B（初始仍在加载）**：`InvalidateRequest` 命中，成功 `CancelHandle` 阻止 `T_Concert` 未执行的完成回调（包括已在延迟队列的回调）；旧 `T_Concert` 回调断点不应命中；只等 `T_Summer` 最新回调；页面 lambda 命中 3 次（`SelectedId`、`Poster(T_Summer)`、`bLoading(false)`），因为 `Poster`/`bLoading` 在 `LoadSelection` 里的赋值值未变、不广播。
  - **C（连续切两次且前一个仍在加载）**：两次 `InvalidateRequest` 分别取消前一个请求（`Generation` 递增两次）；中间请求（如 `T_Concert`、`T_Summer`）的完成回调不应命中；只等最新请求（如 `T_Pinball`）的回调。页面 lambda 至少命中两个 `SelectedId`（如 `Summer`、`Pinball`）以及最新回调的 `Poster`、`bLoading(false)`；若第一次 Down 前旧海报已完成，还会多出第一次 Down 的 `Poster(null)`、`bLoading(true)` 两次。
  - 若你在“旧回调”断点处真的停下，应检查是否切换发生在该回调已执行之后，或取消路径是否被绕过；不要把“旧回调被 `Ticket/SelectedId` 拒绝”当成正常流程的必现步骤。最终 `Poster->GetName()` 应等于 `T_` 加当前 `SelectedId`（如 `T_Summer`），这正对应已有走查步骤 14 的快速上下切换。
- **重入实验**：断在 `NativeOnActivated`，记录当前 `this`，但**不要断言重入后 `this` 相同**：池可能复用旧实例，也可能新建。无论是否复用，`SelectedId` 都保存在 `UStreetModel` 中，重入时 `NativeOnActivated` 重新订阅字段，`OpenEvents` 发现 `Index()` 有效并走 `LoadSelection()`（不是 `Select(0)`），从而恢复选择并重新加载海报；`BuildControls` 在复用实例上跳过、在新建实例上重新构建。`NativeDestruct` 仅在其 Slate 包装引用归零时命中，可能晚于返回或延后到根 UI 清理，不能作为“返回后下一帧必然发生”的观察点。
- **PIE 返回实验**：若在 PIE 里调试返回，请用鼠标右键（非街区 `NativeOnMouseButtonDown → Execute(Back)`）或点击左上返回按钮；不要按 Esc（会停止 PIE）。Esc 路径的完整验证放在独立 `-game` 窗口。
- **自动走查调试**：带 `-StreetReview` 启动时，`ReviewStreetUI` 会按 0.55 秒节奏推进 35 步并保存截图；可配合断点验证确定性步骤（首次进入活动页、向下、快速切项、返回恢复、鼠标命中、手柄按键）。它只能覆盖 Slate 注入路径，且 `ReviewStreetUI` 被 `#if !UE_BUILD_SHIPPING` 包裹；Shipping 中不存在（[StreetUI.cpp L23-L25](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L23-L25)）。

---

## 9. 面试问答

### Q1. 为什么不全部用 UMG 控件，而要自写一个 `SLeafWidget`？

**答**：StreetUI 的画面以静态块面、图集图标、渐变和大量固定坐标文字为主，全部做成 UMG 控件会产生大量 UObject/Slate 节点与布局计算。项目选择用一个 `SLeafWidget` 在 `OnPaint` 里直接画，UMG 只承担缩放、透明鼠标命中、一个自动换行的 `UTextBlock` 和 CommonUI 页面容器。代价是布局、命中与响应式要自己维护，这也是本项目的取舍。

### Q2. 这个项目到底用了 UMG 的什么？用了 Slate 的什么？

**答**：UMG 负责 `UStreetRoot`/`UStreetPage` 页面壳、`ScaleBox→SizeBox→CanvasPanel` 的 1920×1080 缩放、`UStreetButton` 的鼠标命中、活动页 `Description` 的 `UTextBlock` 排版，以及 UMG 生命周期和 CommonUI 的 Slate 桥。Slate 负责 `SStreetSurface` 的 `OnPaint` 绘制、贴图/图集/渐变/文字/线条、`FGeometry` 坐标、ActiveTimer 180 ms 动画与失效重绘。两者通过 `UStreetSurface::RebuildWidget`（`SAssignNew`）和 `SObjectWidget` 连接。

### Q3. CommonUI 在这个项目里解决了什么？没有 CommonUI 会怎样？

**答**：CommonUI 提供 `UCommonActivatableWidgetStack` 的页面栈、池化、激活/停用回调、`GetDesiredInputConfig` 输入模式、`NativeGetDesiredFocusTarget` 焦点目标，以及 `CommonGameViewportClient` 的输入路由。没有它，项目需要自己写页面栈、返回键分发、输入模式切换、焦点恢复和页面对象池；CommonUI 把这些统一成引擎生命周期钩子。项目自己写的是 `Push` 的深度守卫、不同页面的精确类、`GetDesiredInputConfig` 的策略和清理逻辑。

### Q4. 为什么 `UStreetMenu`、`UStreetEvents` 要单独建两个空子类？

**答**：CommonUI 的 `FUserWidgetPool` 按“精确类”复用页面。三个页面的控件树不同：街区和主菜单的按钮组合不同，活动页还有五个活动项按钮和 `Description`。如果都用 `UStreetPage` 作为同一个池类，池里取出的旧实例可能带着上一页面的按钮树；拆成 `UStreetPage`（街区）、`UStreetMenu`、`UStreetEvents` 后，每个类只复用与自身布局匹配的实例，同时 `Screen` 也在各自构造函数里固定。这是源码注释“Distinct classes keep pooled widget trees specific to each screen”的含义（[StreetUI.h L128-L143](../Portfolio/Source/Portfolio/StreetUI/StreetUI.h#L128-L143)）。注意即便同属 `UStreetEvents`，按类匹配也**不保证**重入拿回上次那个实例；复用时由 `BuildControls` 的 `Canvas->GetChildrenCount()==1` 守卫跳过重复建控件，新建实例则正常构建。

### Q5. FieldNotify 和普通委托/事件有什么区别？你们是不是用了 MVVM 自动绑定？

**答**：FieldNotify 是 MVVM 插件提供的一套字段级通知机制：字段标 `FieldNotify` 后 UHT 生成字段 ID，Model 通过 `UE_MVVM_SET_PROPERTY_VALUE` 在**值真正变化时**才广播（重复赋相同值不会通知），订阅方按字段 ID 注册/移除回调。StreetUI **只用了它的显式订阅半边**：三个字段 `SelectedId`/`Poster`/`bLoading` 驱动页面 `UpdateDescription`/`Refresh`，Slate 仍然直接读 Model，`Description` 也是手动 `SetText`；没有 `UMVVMView`、没有 Blueprint 绑定，也没有 Slate MVVM 绑定。它比在页面里监听一堆业务事件更集中，但并不是“自动双向绑定”。

### Q6. 为什么在 `NativeOnActivated` 里加委托、在 `Detach` 里移除？`NativeOnDeactivated` 和 `NativeDestruct` 都调用 `Detach` 会不会重复？

**答**：页面停用后可能回池、之后可能复用（不保证同一实例）；如果不在激活时注册、停用时注销，会留下重复订阅（每次激活都多一份 lambda）或让输入方式事件/字段广播刷新一个已停用页面。`NativeOnDeactivated` 在 `DeactivateWidget()` 时同步触发；`NativeDestruct` 要等 Slate 包装（`SObjectWidget`）引用归零并销毁时才触发，时机取决于 Slate 引用（可能晚于返回，甚至延后到更晚清理），两者时序不保证只发生一个。项目让 `Detach` 幂等：`RemoveAll`/`RemoveAllFieldValueChangedDelegates` 重复调用无副作用，`CloseEvents` 重复调用也只是再次递增 `Generation` 并清空已经为空的状态（值未变还不广播）。这是有意的防御。

### Q7. 怎么防止快速切活动时旧海报覆盖新海报？

**答**：主要机制是取消，不是事后比较。`LoadSelection` 每次先 `InvalidateRequest`：`Generation` 递增，若旧 `Request` 存在则 `CancelHandle()` 再 `Reset()`。按引擎 `StreamableManager.h` 中 `CancelHandle` 的注释，成功取消会阻止该请求尚未执行的完成回调，**即使它已经在延迟回调队列中**；因此正常切换后旧请求的完成回调通常不会到达，`T_Concert` 不会覆盖 `Summer`。`Ticket==Generation` 和 `SelectedId==Expected` 是低成本的**防御性校验**（连同 `bOpen`、弱引用），用于兜底取消未覆盖的异常或未来改动路径；它们的拒绝分支通常不命中，不能把“旧回调被拒绝”当成常规步骤。若初始海报已完成，`LoadSelection` 还会因 `Poster`/`bLoading` 值变化额外广播；若仍在加载，这两次赋值值未变、不广播，因为 FieldNotify 只在值变化时触发。另外 `Select` 只接受 `bOpen` 且索引有效且 Id 不同的项；末项仍会命中按键和 `Step`，但 `Select` 会在越界检查处提前返回。

### Q8. 返回活动页时，到底“销毁”了什么？

**答**：从生命周期看，`DeactivateWidget` 同步触发 `NativeOnDeactivated`，项目在这里退订字段/输入方式委托并调用 `CloseEvents`：先取消未完成的请求（成功 `CancelHandle` 会阻止其尚未执行的完成回调，包括已在延迟队列的），再清空 `Poster`/`bLoading`，但保留 `SelectedId`。CommonUI Stack 把活动页回收到 `FUserWidgetPool` 并释放它的 Slate 槽位；`NativeDestruct` 只在 Slate 包装引用归零并销毁时才会调用，时机取决于 Slate 引用，可能晚于返回，不能假定固定帧数。`UStreetEvents` UObject 可能留在池中、下次重入时被复用，但**不保证拿回同一实例**，也可能新建；复用旧实例时它的 UMG `WidgetTree` 控件仍在，`BuildControls` 通过 `Canvas->GetChildrenCount()==1` 跳过重复创建，新建实例则重新构建。准确说法是“停用 + 取消请求 + 释放 Slate 槽位/最终析构 Slate + UObject 可能回池（不保证复用）”，不是“UObject 立即被 GC”。重入时选择恢复依赖 `UStreetModel::SelectedId`，`OpenEvents` 发现 `Index()` 有效便走 `LoadSelection` 重新加载海报。

### Q9. 键鼠和手柄的确认/返回是怎么路由的？为什么按钮不聚焦？

**答**：页面 `UStreetPage` 设 `SetIsFocusable(true)`，`NativeGetDesiredFocusTarget` 返回自身，激活时 `SetUserFocus(GetOwningPlayer())`；透明 `UStreetButton` 设 `InitIsFocusable(false)`。所以键盘/手柄按键先到页面的 `NativeOnPreviewKeyDown`：Esc/B/Menu 在街区进菜单、在其他页返回；Enter/Space/A 在街区/主菜单前进、在活动页被消费但不动作；方向键/WASD/十字键调用 `Step`；滚轮和左摇杆 Y 在活动页步进。鼠标左键由 SButton 命中后 `OnClicked → Execute → Select/Push/Deactivate`，悬停由 `OnHovered/OnUnhovered` 更新 `Hovered` 并让 Slate 重画。CommonUI 的模拟鼠标确认被配置关闭，确认键由页面自己处理。按钮不聚焦意味着不需要 UMG/CommonUI 的按钮导航，也避免焦点在不可见按钮之间乱跳，但所有键盘行为都得手动实现。

### Q10. Enhanced Input 在菜单里为什么不生效？映射上下文是动态移除的吗？

**答**：不是动态移除。`StreetContext` 在 `BeginPlay` 加入后只在 `EndPlay` 移除；进入主菜单/活动页时 CommonUI 通过 `GetDesiredInputConfig` 把模式切到 `Menu`（只给 UI 输入），游戏输入不再分发。即使回调发生，`AStreetPlayer::Pan` 还有 `Root->Top()->Screen != District` 就直接 return 的守卫；同时 `Pan` 自身 `Clamp(-1,1)`，只在值变化时重绘。街区使用 `All` 模式，允许 Enhanced Input 与 Slate 共用输入。另注意手柄左摇杆 Y 切换活动走的是 Slate 模拟轴 `NativeOnAnalogValueChanged`，不是 Enhanced Input 的另一个 Action。

### Q11. 为什么不用 `Tick` 或 World Timer 做 180 ms 动画？

**答**：这是 UI 表现，应该跟 Slate 的 UI 时钟/活跃计时器走。`SStreetSurface` 设置 `SetCanTick(false)`，平时不 Tick；`Refresh(true)` 时用 `FSlateApplication::Get().GetCurrentTime()` 记录 `StartTime`，用 `RegisterActiveTimer` 在动画期间推进 `Ease` 并重绘，`Alpha>=1` 返回 `Stop`。这样它不依赖 World 的 Tick，非动画期间也没有每帧开销。动画本身是三次 ease-out 180 ms，只在菜单滑入和活动页海报/标题上消费。

### Q12. 1920×1080 缩放怎么保证不同窗口大小下点击仍然正确？

**答**：整个页面 UMG 树由 `UScaleBox`（`ScaleToFit`）包住固定 1920×1080 的 `USizeBox`；`Surface` 与 `CanvasPanel` 都在设计坐标下绘制/布局，`FStreetLayout` 给按钮槽位和 Slate 列表同时提供设计坐标矩形。Slate 的 `FGeometry` 会把窗口绝对坐标换算回设计坐标命中，所以 810p/1080p 等 16:9 分辨率下点击区等比例缩放。已有 810p 日志中点击坐标正好是 1080p 的 0.75 倍，佐证了这一点。局限是没有非 16:9 响应式重排、没有安全区适配；`ScaleToFit` 只会整体缩放/留边。

### Q13. 活动页选中项和鼠标悬停是什么关系？

**答**：两者是独立状态。选中项由 `Model->SelectedId`（通过 `Index()` 得到）决定；悬停由 `Page.Hovered` 决定，只有 SButton 的 `OnHovered/OnUnhovered` 会改它，键盘/手柄步进不改 `Hovered`。Slate 在 `FCanvasUI::Events` 里同时计算 `Active = i == Current` 和 `Hot = Page.Hovered == i`；选中项有独立亮色样式并右移 12 像素，非选中项悬停时也会高亮。因为键盘选择不会清掉旧的鼠标 Hover，鼠标停在某一项上时再用键盘切换，可能会看到“悬停高亮”和“选中高亮”同时存在，直到鼠标移出。这不是状态错误，而是两个状态源的分离。

### Q14. 这个项目的性能亮点和瓶颈分别是什么？

**答**：亮点：单个 Slate 叶子承担主要绘制、UMG 控件数量少、无 Tick、失效重绘、ActiveTimer 180 ms 后停止、按需异步加载海报、取消旧请求、页面按类池化、启动只同步加载 12 张公共贴图。瓶颈/代价：每次重绘重新提交全部绘制元素并构造临时 Brush/字符串，居中文本每次 `Measure`，列表 `Index()` 线性查找；`ScaleToFit` 固定设计分辨率；命中区与自绘坐标在动画/选中偏移时有小偏差；同步启动加载和常驻贴图/池保留 UObject 有内存成本；没有预加载/错误重试/本地化/无障碍等生产级设施。这些要按实际规模判断，不应把“固定 5 项能跑”说成通用高性能框架。

### Q15. 如果让你加第 6 个活动或改成联网数据，你会先改哪里、注意什么？

**答**：先从数据边界改：`FStreetEvent`/`Initialize` 当前写死 5 项，`OpenEvents`/`Select` 以 `Events` 数组和 `SelectedId` 为准，理论上可扩展数组；但 `BuildControls` 循环建按钮、`FStreetLayout::Bounds` 的 `212+146*i` 公式、`FCanvasUI::Events` 的右侧面板/底部 5 个指示条/固定标题尺寸/海报裁切规则都与当前 5 项和 3 张宽图源有关，简单加数据可能溢出或视觉错位，应改成数据驱动布局/滚动或分页。联网时，`Initialize` 的同步 `TryLoad`、固定本地海报 ID、只有请求竞态校验而缺少超时/重试/错误页这几项都不够：需要可取消请求、超时/重试、错误占位、缓存策略和线程安全的数据更新，同时保留 `CancelHandle` 取消主机制与 `Generation/Ticket`、`SelectedId/Expected` 防御校验模型。最后补齐本地化文本表、输入重映射和真实手柄/不同分辨率验证。

### Q16. 为什么街区的默认地图是引擎 `Entry`，GameMode 也不生成 Pawn，这算“取巧”吗？

**答**：不算取巧，而是作品范围决定的极简承载：这是一个纯 UI 交互作品，`Entry` 没有关卡资产负担，`AStreetPlayer` 直接创建并挂载 UMG 根布局，街景是贴图加横向平移。它验证的是 UI 框架、CommonUI、Slate、MVVM 通知和输入协作，不宣称实现了 3D 场景。面试时应主动说明边界：没有 3D 角色、网络、存档或奖励；自动走查只验证 Slate 注入路径，实体手柄仍需单独验证。这样比把展示项说成完整游戏系统更可信。

---

## 10. 核对依据与结论

### 10.1 本文引用的实际文件

- **项目源码**：`StreetUI.h`、`StreetUI.cpp`、`StreetModel.h`、`StreetModel.cpp`、`StreetSurface.cpp`（[源码目录](../Portfolio/Source/Portfolio/StreetUI) 下全部 5 个文件）；逐项核对了类名、成员、函数名、行号、条件分支与宏调用。
- **构建与插件**：[Portfolio.Build.cs](../Portfolio/Source/Portfolio/Portfolio.Build.cs)、[Portfolio.uproject](../Portfolio/Portfolio.uproject)。
- **配置**：[DefaultEngine.ini](../Portfolio/Config/DefaultEngine.ini)、[DefaultGame.ini](../Portfolio/Config/DefaultGame.ini)、[DefaultInput.ini](../Portfolio/Config/DefaultInput.ini)。
- **说明与工具**：[StreetUI.md](../Portfolio/StreetUI.md)、[RunStreetUI.cmd](../Portfolio/RunStreetUI.cmd)、[ImportStreetUI.py](../Portfolio/Tools/ImportStreetUI.py)。
- **已有运行证据（只读，未重新运行）**：[Review-1080p.log](../output/StreetUI-Preview/Review-1080p.log)、[Review-810p.log](../output/StreetUI-Preview/Review-810p.log)、[Overview.png](../output/StreetUI-Preview/Overview.png)。日志显示 17 个断言检查点全部 `PASS`，包括激活序列 `0→1→2→1→2→1→0→1→2→1→2→1→0`、鼠标路径命中 `SButton`、810p 下点击坐标按 0.75 缩放；[StreetUI.md L23-L27](../Portfolio/StreetUI.md#L23-L27) 说明复验走查是 Slate 注入路径，实体手柄仍需单独验证。
- **UE 5.8.4 引擎机制核对（仅用于区分引擎职责）**：本机 `D:\UE_5.8\Engine` 的 `CommonActivatableWidgetContainer.{h,cpp}`、`CommonActivatableWidget.{h,cpp}`、`UserWidgetPool.{h,cpp}`、`MVVMViewModelBase.h`、`SObjectWidget.cpp` 等，用于确认栈的池化/回退、`NativeOnDeactivated`/`NativeDestruct` 的触发关系、FieldNotify setter 的比较后广播语义。**本次修订另外核对了** `D:/UE_5.8/Engine/Source/Runtime/Engine/Classes/Engine/StreamableManager.h` 第 322-326 行 `FStreamableHandle::CancelHandle()` 的注释与实现：成功取消会立即释放句柄，并阻止完成回调发生，**即使该回调已在延迟回调队列中**；因此 `Ticket`/`Expected` 在正常切换路径中属于防御性校验。这些是引擎行为说明，不改变本文对项目源码的引用依据。

### 10.2 关键数字/事实核对清单

| 事实 | 源码依据 |
| --- | --- |
| 设计坐标 1920×1080，`ScaleToFit` | [StreetUI.cpp L233-L245](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L233-L245)、[StreetSurface.cpp L329](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L329) |
| 启动同步加载 12 张贴图；5 张海报异步 | [StreetModel.cpp L15-L33](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L15-L33)、[L75-L91](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L75-L91) |
| 固定 5 项活动；零网络/存档/奖励 | [StreetModel.cpp L18-L24](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L18-L24)、[StreetUI.md L29-L32](../Portfolio/StreetUI.md#L29-L32) |
| 页面栈深度守卫 `GetNumWidgets() == (int32)Screen` | [StreetUI.h L15](../Portfolio/Source/Portfolio/StreetUI/StreetUI.h#L15)、[StreetUI.cpp L184-L190](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L184-L190) |
| 街区 `All`，菜单/活动页 `Menu`；不捕获鼠标 | [StreetUI.cpp L299-L303](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L299-L303) |
| 180 ms、cubic ease-out、ActiveTimer 停止 | [StreetSurface.cpp L316-L353](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L316-L353) |
| 活动页动画作用于海报 alpha 与标题 y 偏移 | [StreetSurface.cpp L274-L291](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L274-L291)；主菜单 [L180-L232](../Portfolio/Source/Portfolio/StreetUI/StreetSurface.cpp#L180-L232) |
| 取消会阻止旧请求未执行的完成回调（含延迟队列）；`Ticket/Generation` 与 `SelectedId/Expected` 是防御性校验 | [StreetModel.cpp L53-L58](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L53-L58)、[L83-L89](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L83-L89)；引擎 `StreamableManager.h` L322-L326 |
| FieldNotify 只在字段值变化时广播 | [StreetModel.cpp L45-L91](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L45-L91) 的 `UE_MVVM_SET_PROPERTY_VALUE`、[StreetUI.cpp L324-L328](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L324-L328) 的页面 lambda |
| 活动页停用回调与 `NativeDestruct` 回调均调用幂等 `Detach` | [StreetUI.cpp L338-L350](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L338-L350) |
| 回池不保证拿回同一实例；`NativeDestruct` 取决于 Slate 包装引用何时释放 | [StreetUI.cpp L338-L350](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L338-L350)、[L250-L254](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L250-L254) |
| 末项按 Down 仍命中按键与 `Step`，`Select` 在越界检查处提前返回 | [StreetUI.cpp L373-L393](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L373-L393)、[StreetModel.cpp L68-L73](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L68-L73) |
| 返回保留 `SelectedId`，重入 `LoadSelection` | [StreetModel.cpp L45-L51](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L45-L51)、[L60-L66](../Portfolio/Source/Portfolio/StreetUI/StreetModel.cpp#L60-L66) |
| 按钮不可聚焦且全透明；Surface/Description `HitTestInvisible` | [StreetUI.cpp L204-L222](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L204-L222)、[L244](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L244)、[L277](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L277) |
| CommonUI 模拟鼠标确认关闭、游戏视口由 `CommonGameViewportClient` 接管 | [DefaultEngine.ini L8-L9](../Portfolio/Config/DefaultEngine.ini#L8-L9)、[L90-L91](../Portfolio/Config/DefaultEngine.ini#L90-L91)、[StreetUI.md L32](../Portfolio/StreetUI.md#L29-L32) |
| 自动走查 17 个断言、35 步、非 Shipping/独立游戏 | [StreetUI.cpp L23-L107](../Portfolio/Source/Portfolio/StreetUI/StreetUI.cpp#L23-L107)、[StreetUI.md L23-L27](../Portfolio/StreetUI.md#L23-L27) |

### 10.3 一句话复述核心调用链

**启动**：配置指定 `AStreetGameMode` 与 `CommonGameViewportClient` → `AStreetPlayer::BeginPlay` 创建 `UStreetRoot` 并 `AddToViewport` → `UStreetRoot::RebuildWidget` 创建 `UStreetModel::Initialize` 与 `UCommonActivatableWidgetStack` → `NativeConstruct → Push(District)` → CommonUI 激活 `UStreetPage` → `NativeOnActivated → BuildControls / SetUserFocus / Refresh` → `SStreetSurface::OnPaint` 画街区。

**进入活动页**：按键/鼠标 → `UStreetPage::Execute(Forward)` → `UStreetRoot::Push(Events)`（栈深度 2）→ `UStreetEvents::NativeOnActivated`（`BuildControls`、订阅 `SelectedId/Poster/bLoading`、`OpenEvents` → 首次 `Select(0)` / 恢复时 `LoadSelection`）→ `RequestAsyncLoad(T_Concert/T_Summer)` → 回调校验（`bOpen`、`Ticket/Generation`、`SelectedId/Expected`）→ FieldNotify → 页面 `Refresh(true)` → `SStreetSurface::Advance` 的 180 ms 淡入。

**按一次 Down**：`NativeOnPreviewKeyDown(Down) → Step(1) → UStreetModel::Select(1)`（`SelectedId=Summer`，值变化通知更新 `Description`）→ `LoadSelection`（`++Generation`、`CancelHandle` 取消旧 `T_Concert` 并阻止其未执行完成回调（含延迟队列）、清 `Poster`、`bLoading=true`，后两者仅值变化时通知）→ `RequestAsyncLoad(T_Summer)` → 仅最新 `T_Summer` 回调到达并通过防御性校验（`bOpen`、`Ticket==Generation`、`SelectedId==Expected`；旧回调通常不出现）→ `Poster=T_Summer` 通知 → `Refresh(true)` → 180 ms 动画后停止。若已在末项再按 Down，按键与 `Step` 仍命中，但 `Select` 越界提前返回，不进入 `LoadSelection`。

**返回**：Esc/右键/B/返回按钮/Prompt → `Execute(Back) → DeactivateWidget` → `NativeOnDeactivated → Detach`（退订、`CloseEvents`：`CancelHandle` 取消请求并阻止其未执行完成回调、清 `Poster`/`bLoading`、保留 `SelectedId`）→ `Super` 广播 `OnDeactivated` → Stack 弹栈并把页面槽位回收到池；`NativeDestruct` 仅在 Slate 包装引用归零并销毁时再 `Detach`（幂等，时机取决于 Slate 引用，可能晚于返回）→ 重入时按精确类从池取用或新建实例（**不保证同一 UObject**），`SelectedId` 保存在 `UStreetModel`，`OpenEvents` 发现 `Index()` 有效后走 `LoadSelection` 重新加载海报并恢复选择。

—— 完 ——
