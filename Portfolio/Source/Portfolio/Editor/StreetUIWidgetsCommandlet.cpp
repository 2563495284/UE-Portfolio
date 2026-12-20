#include "StreetUIWidgetsCommandlet.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Editor.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Kismet2/CompilerResultsLog.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ObjectTools.h"
#include "Subsystems/EditorAssetSubsystem.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintOperationUtils.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "StreetArrow.h"
#include "StreetButton.h"
#include "StreetConfirm.h"
#include "StreetDistrict.h"
#include "StreetDraw.h"
#include "StreetEvents.h"
#include "StreetGradient.h"
#include "StreetImage.h"
#include "StreetLabel.h"
#include "StreetLayout.h"
#include "StreetMenu.h"
#include "StreetPanel.h"
#include "StreetRoot.h"
#include "StreetSettings.h"
#include "StreetStepDots.h"
#include "StreetWidgetBuilder.h"

namespace
{
const TCHAR* StreetFolder = TEXT("/Game/StreetUI");

const FLinearColor Black = StreetDraw::RGB(0x09090b);
const FLinearColor White = StreetDraw::RGB(0xf7f7f6);
const FLinearColor Lime = StreetDraw::RGB(0xd8ff00);
const FLinearColor Gray = StreetDraw::RGB(0xb2b3b6);
const FLinearColor Dark = StreetDraw::RGB(0x202124);
const FLinearColor Gold = StreetDraw::RGB(0xffae00);
const FLinearColor Dim = StreetDraw::RGB(0x6e7076);

struct FPageRoot
{
    UScaleBox* Scale;
    USizeBox* DesignRoot;
    UCanvasPanel* Canvas;
};

void DeleteExistingAsset(const FString& PackageName)
{
    if (!FPackageName::DoesPackageExist(PackageName)) return;

    if (GEditor)
    {
        if (UEditorAssetSubsystem* Assets = GEditor->GetEditorSubsystem<UEditorAssetSubsystem>())
        {
            if (Assets->DeleteAsset(PackageName)) return;
        }
    }

    const FString ObjectPath = PackageName + TEXT(".") + FPaths::GetBaseFilename(PackageName);
    if (UObject* Existing = LoadObject<UObject>(nullptr, *ObjectPath))
        ObjectTools::DeleteSingleObject(Existing, false);
}

bool SaveAsset(UObject* Asset)
{
    if (!Asset) return false;
    UPackage* Package = Asset->GetOutermost();
    Package->MarkPackageDirty();
    FAssetRegistryModule::AssetCreated(Asset);

    const FString Filename = FPackageName::LongPackageNameToFilename(
        Package->GetName(), FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    Args.SaveFlags = SAVE_NoError;
    Args.Error = GError;
    const bool bSaved = UPackage::SavePackage(Package, Asset, *Filename, Args);
    if (!bSaved) UE_LOG(LogTemp, Error, TEXT("StreetUI: failed to save %s"), *Asset->GetName());
    return bSaved;
}

UFont* EnsureFont(const TCHAR* AssetName, const TCHAR* FaceObjectPath)
{
    const FString PackageName = FString(TEXT("/Game/StreetFonts/")) + AssetName;
    const FString FontObjectPath = PackageName + TEXT(".") + AssetName;
    if (UFont* Existing = LoadObject<UFont>(nullptr, *FontObjectPath)) return Existing;

    UFontFace* Face = LoadObject<UFontFace>(nullptr, FaceObjectPath);
    if (!Face)
    {
        UE_LOG(LogTemp, Error, TEXT("StreetUI: missing font face %s"), FaceObjectPath);
        return nullptr;
    }

    UPackage* Package = CreatePackage(*PackageName);
    Package->FullyLoad();
    UFont* Font = NewObject<UFont>(Package, FName(AssetName), RF_Public | RF_Standalone);
    Font->FontCacheType = EFontCacheType::Runtime;
    FTypefaceEntry Entry;
    Entry.Name = FName(TEXT("Regular"));
    Entry.Font = FFontData(Face);
    Font->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.Add(Entry);
    SaveAsset(Font);
    return Font;
}

template <typename T>
T* NewWidget(UWidgetBlueprint* BP, FName Name)
{
    T* Widget = BP->WidgetTree->ConstructWidget<T>(T::StaticClass(), Name);
    BP->OnVariableAdded(Widget->GetFName());
    return Widget;
}

template <typename T>
T* AddRootWidget(UWidgetBlueprint* BP, FName Name)
{
    T* Widget = NewWidget<T>(BP, Name);
    BP->WidgetTree->RootWidget = Widget;
    return Widget;
}

UWidgetBlueprint* NewWidgetBlueprint(const FString& AssetName, UClass* ParentClass)
{
    const FString PackageName = FString(StreetFolder) + TEXT("/") + AssetName;
    DeleteExistingAsset(PackageName);
    UPackage* Package = CreatePackage(*PackageName);
    Package->FullyLoad();
    UWidgetBlueprint* BP = FWidgetBlueprintOperationUtils::CreateWidgetBlueprint(
        Package, FName(*AssetName), BPTYPE_Normal, ParentClass, nullptr, NAME_None, false);
    if (!BP) UE_LOG(LogTemp, Error, TEXT("StreetUI: failed to create Widget Blueprint %s"), *AssetName);
    return BP;
}

bool FinishWidgetBlueprint(UWidgetBlueprint* BP)
{
    if (!BP) return false;
    FCompilerResultsLog Results;
    Results.bSilentMode = true;
    FKismetEditorUtilities::CompileBlueprint(BP, EBlueprintCompileOptions::None, &Results);
    if (Results.NumErrors > 0)
    {
        UE_LOG(LogTemp, Error, TEXT("StreetUI: %s failed to compile (%d errors)"), *BP->GetName(), Results.NumErrors);
        return false;
    }
    return SaveAsset(BP);
}

FPageRoot CreatePageRoot(UWidgetBlueprint* BP)
{
    UScaleBox* Scale = AddRootWidget<UScaleBox>(BP, TEXT("ScaleRoot"));
    Scale->SetStretch(EStretch::ScaleToFit);

    USizeBox* Size = NewWidget<USizeBox>(BP, TEXT("DesignRoot"));
    Size->SetWidthOverride(1920.f);
    Size->SetHeightOverride(1080.f);
    Scale->SetContent(Size);

    UCanvasPanel* Canvas = NewWidget<UCanvasPanel>(BP, TEXT("Canvas"));
    Size->SetContent(Canvas);
    return {Scale, Size, Canvas};
}

void BuildDistrictPage(UWidgetBlueprint* BP, const FPageRoot& Root)
{
    FStreetWidgetBuilder B(BP, Root.Canvas, EStreetScreen::District);

    UStreetImage* Background = B.Image(TEXT("Background"), TEXT("SixthStreet"), 0, 0, 1920, 1080, White);
    Background->UVMin = FVector2D(.5f - .3965f, 0);
    Background->UVMax = FVector2D(.5f + .3965f, 1);
    B.Gradient(TEXT("TopFade"), 0, 0, 1920, 245, StreetDraw::RGB(0x090912, .72f), FLinearColor::Transparent);
    B.Gradient(TEXT("BottomFade"), 0, 797, 1920, 283, FLinearColor::Transparent, StreetDraw::RGB(0x090912, .82f));

    B.BeginButton(TEXT("MenuButton"), FStreetLayout::Forward, 57, 45, 128, 108);
    B.Panel(TEXT("MenuButtonOuter"), 0, 0, 128, 101, Black, 31, -.12f);
    B.Panel(TEXT("MenuButtonInner"), 8, 8, 112, 85, Dark, 23, -.12f);
    B.Image(TEXT("MenuButtonIcon"), TEXT("Menu"), 32, 25, 61, 45, White);
    B.Panel(TEXT("MenuKeyBg"), 33, 83, 67, 30, Black, 10);
    B.Label(TEXT("MenuKeyLabel"), TEXT("Esc"), 33, 86, 18, White, true, 0, 67);
    B.EndButton();

    B.Panel(TEXT("ClockPanel"), 209, 52, 265, 83, Black, 42);
    B.Image(TEXT("SunnyIcon"), TEXT("Sunny"), 224, 64, 58, 58, White);
    B.Label(TEXT("DayLabel"), TEXT("星期六"), 294, 57, 29, White, false, .1f);
    B.Label(TEXT("TimeLabel"), TEXT("下午"), 296, 95, 23, Gold);
    B.Label(TEXT("SatLabel"), TEXT("SAT"), 389, 78, 23, White, true, .2f);

    B.Panel(TEXT("InfoPanel"), 64, 224, 431, 105, StreetDraw::RGB(0x0a0a0c, .86f), 18, -.1f);
    B.Panel(TEXT("InfoAccent"), 64, 232, 7, 88, Gold, 3, -.1f);
    B.Image(TEXT("TrackIcon"), TEXT("Track"), 90, 254, 46, 46, Gold);
    B.Label(TEXT("InfoTitle"), TEXT("街区漫游"), 154, 231, 33, Gold);
    B.Label(TEXT("InfoSubtitle"), TEXT("在六分街自由探索"), 154, 278, 26, White);

    B.Panel(TEXT("TrayPanel"), 1337, 55, 513, 83, StreetDraw::RGB(0x0b0b0e, .86f), 45);
    for (int32 i = 0; i < 5; ++i)
        if (i != 3) B.Panel(FName(*FString::Printf(TEXT("TraySlot%d"), i)), 1351 + i * 101, 62, 70, 70, Dark, 36);
    B.Atlas(TEXT("TrayIcon0"), 1361, 72, 50, 97, 349, 98, 78, White);
    B.Atlas(TEXT("TrayIcon1"), 1462, 72, 50, 279, 161, 66, 73, White);
    B.Atlas(TEXT("TrayIcon2"), 1563, 72, 50, 0, 200, 95, 69, White);
    B.Atlas(TEXT("TrayIcon4"), 1765, 72, 50, 111, 432, 81, 80, White);

    B.BeginButton(TEXT("ShortcutButton"), FStreetLayout::Shortcut, 1654, 62, 70, 70);
    B.Panel(TEXT("TraySlot3"), 0, 0, 70, 70, Dark, 36);
    B.Gift(TEXT("TrayGift"), 10, 10, 50, White, Dark);
    B.Panel(TEXT("TrayDot"), 47, 1, 15, 15, StreetDraw::RGB(0xff6827), 8);
    B.EndButton();

    B.Label(TEXT("StreetLatin"), TEXT("SIXTH STREET"), 76, 905, 25, Gold, true, .16f);
    B.Label(TEXT("StreetTitle"), TEXT("六分街"), 71, 929, 64, White, false, .15f);
    B.Panel(TEXT("ProgressTrack"), 78, 1016, 232, 6, White, 3, -.3f);
    B.Panel(TEXT("PanThumb"), 78, 1012, 57, 14, Gold, 4, -.3f);

    B.BeginButton(TEXT("PromptButton"), FStreetLayout::Prompt, 1247, 937, 609, 88);
    B.Panel(TEXT("HintBar"), 0, 0, 609, 88, StreetDraw::RGB(0x09090b, .9f), 50);
    B.Key(TEXT("MoveKeyLabel"), TEXT("A / D"), 27, 24, 88);
    B.Label(TEXT("MoveHint"), TEXT("移动视角"), 133, 23, 29, White);
    B.Panel(TEXT("HintDivider"), 281, 25, 3, 39, Dim);
    B.Key(TEXT("MainMenuKeyLabel"), TEXT("Esc"), 320, 24, 88);
    B.Label(TEXT("MainMenuHint"), TEXT("主菜单"), 428, 21, 31, Lime);
    B.Arrow(TEXT("HintArrow"), 565, 43, 21, Lime);
    B.EndButton();
}

void BuildMenuPage(UWidgetBlueprint* BP, const FPageRoot& Root)
{
    FStreetWidgetBuilder B(BP, Root.Canvas, EStreetScreen::Menu);
    const float X = 1060.f;

    B.Blocker(TEXT("PageInputBlocker"), 0, 0, 1920, 1080);
    B.Image(TEXT("OrangeBackground"), TEXT("Orange"), 0, 0, 1920, 1080, White);
    B.Image(TEXT("WordmarkWatermark"), TEXT("Wordmark"), -155, 254, 1944, 340, StreetDraw::RGB(0x171719, .27f));
    B.Image(TEXT("AgentPortrait"), TEXT("Agent"), -268, 65, 1490, 1023, White);
    B.Panel(TEXT("PanelBorder"), 987, -76, 1210, 1250, Black, 18, -.13f);
    B.Panel(TEXT("PanelFill"), 1002, -76, 1200, 1250, StreetDraw::RGB(0x18191b), 16, -.13f);
    for (int32 i = 0; i < 3; ++i)
        B.Image(FName(*FString::Printf(TEXT("PanelPattern%d"), i)), TEXT("Pattern"), 1090 + i * 326, 0, 326, 562,
            StreetDraw::RGB(0xffffff, .16f));
    B.Panel(TEXT("TopBar"), 0, 0, 1920, 165, StreetDraw::RGB(0x080809, .92f));

    B.BeginButton(TEXT("BackButton"), FStreetLayout::Back, 52, 39, 174, 89);
    B.HeaderBack(TEXT("Header"), TEXT("HeaderBackPanel"), TEXT("HeaderBackArrow"), TEXT("BackKeyLabel"));
    B.EndButton();
    B.HeaderTitle(TEXT("Header"), TEXT("主菜单"), TEXT("MENU"));

    B.Label(TEXT("InterKnotLabel"), TEXT("INTER-KNOT"), 1270, 64, 25, Gray, true, .12f);
    B.Panel(TEXT("LevelPill"), 1465, 53, 369, 65, Black, 33);
    B.Atlas(TEXT("LevelIcon"), 1484, 62, 47, 111, 432, 81, 80, Gold);
    B.Label(TEXT("LevelLabel"), TEXT("Lv.  42"), 1542, 66, 31, Gold, true, .12f);
    B.Panel(TEXT("LevelDivider"), 1681, 70, 2, 31, Dim);
    B.Label(TEXT("PlayerRole"), TEXT("绳匠"), 1717, 63, 33, White);
    B.Panel(TEXT("PlayerCard"), 66, 843, 622, 143, Black, 29, -.15f);
    B.Panel(TEXT("PlayerBadge"), 80, 858, 80, 110, Lime, 15, -.15f);
    B.Label(TEXT("PlayerInitial"), TEXT("P"), 78, 872, 66, Black, true, .18f, 80);
    B.Label(TEXT("PlayerName"), TEXT("法厄同"), 190, 847, 58, White, false, .12f);
    B.Label(TEXT("PlayerUid"), TEXT("PHAETHON    /    UID 10000042"), 191, 931, 23, Gray, true);
    B.Image(TEXT("StaffArt"), TEXT("Staff"), 596, 864, 305, 179, White);

    UCanvasPanel* Quick = B.AddCanvasPanel(TEXT("QuickAccessRoot"), 0, 0, 1920, 1080);
    B.UseCanvas(Quick);
    B.Label(TEXT("QuickAccessTitle"), TEXT("快捷入口"), 1074, 205, 39, White, false, .14f);
    B.Label(TEXT("QuickAccessLatin"), TEXT("QUICK ACCESS"), 1280, 225, 18, Gray, true, .1f);

    B.BeginButton(TEXT("ForwardButton"), FStreetLayout::Forward, X - 7, 274, 764, 215);
    B.Panel(TEXT("EventCardOuter"), 0, 0, 764, 215, Lime, 36, -.09f);
    B.Panel(TEXT("EventCardMid"), 7, 7, 750, 201, Black, 30, -.09f);
    B.Panel(TEXT("EventCardInner"), 15, 15, 734, 185, Lime, 23, -.09f);
    B.Gift(TEXT("EventGift"), 55, 55, 103, Black, Lime, TEXT("GiftCutV"), TEXT("GiftCutH"));
    B.Label(TEXT("EventCardTitle"), TEXT("活动一览"), 192, 41, 63, Black, false, .12f);
    B.Label(TEXT("EventCardLatin"), TEXT("EVENTS"), 201, 127, 29, Black, true, .16f);
    B.Panel(TEXT("EventCardArrowBg"), 631, 66, 81, 81, Black, 41);
    B.Arrow(TEXT("EventCardArrow"), 674, 107, 30, Lime);
    B.EndButton();

    for (int32 i = 0; i < 2; ++i)
    {
        const float TX = 1040 + i * 255;
        B.Panel(FName(*FString::Printf(TEXT("EntryCard%d_Border"), i)), TX, 520, 237, 167, Black, 25, -.09f);
        B.Panel(FName(*FString::Printf(TEXT("EntryCard%d_Fill"), i)), TX + 5, 525, 227, 157,
            StreetDraw::RGB(0x292a2c), 21, -.09f);
        if (i == 0) B.Atlas(TEXT("EntryIcon0"), TX + 82, 545, 73, 0, 200, 96, 69, Gray);
        else B.Atlas(TEXT("EntryIcon1"), TX + 82, 545, 73, 279, 161, 66, 73, Gray);
        B.Label(FName(*FString::Printf(TEXT("EntryLabel%d"), i)),
            i == 0 ? TEXT("代理人") : TEXT("仓库"), TX, 625, 30, Gray, false, 0, 237);
    }

    B.BeginButton(TEXT("SettingsButton"), FStreetLayout::Settings, 1550, 520, 237, 167);
    B.Panel(TEXT("EntryCard2_Border"), 0, 0, 237, 167, Black, 25, -.09f);
    B.Panel(TEXT("EntryCard2_Fill"), 5, 5, 227, 157, StreetDraw::RGB(0x292a2c), 21, -.09f);
    B.Atlas(TEXT("EntryIcon2"), 82, 25, 73, 111, 432, 81, 80, Gray);
    B.Label(TEXT("EntryLabel2"), TEXT("设置"), 0, 105, 30, Gray, false, 0, 237);
    B.EndButton();

    B.BeginButton(TEXT("ShortcutButton"), FStreetLayout::Shortcut, 1024, 728, 749, 141);
    B.Image(TEXT("TicketArt"), TEXT("Ticket"), 0, 0, 749, 141, White);
    B.Panel(TEXT("TicketBadge"), 463, 23, 266, 94, StreetDraw::RGB(0x100f18, .91f), 16, -.11f);
    B.Label(TEXT("TicketLabel"), TEXT("活动速览"), 496, 44, 37, White, false, .13f);
    B.Arrow(TEXT("TicketArrow"), 691, 72, 22, Lime);
    B.EndButton();

    B.UseCanvas(Root.Canvas);
    B.BeginButton(TEXT("PromptButton"), FStreetLayout::Prompt, 1540, 940, 300, 86);
    B.Key(TEXT("EnterKeyLabel"), TEXT("Enter"), 15, 12, 100);
    B.Label(TEXT("EnterHint"), TEXT("进入活动"), 134, 9, 31, White);
    B.EndButton();
}

void BuildEventsPage(UWidgetBlueprint* BP, const FPageRoot& Root)
{
    FStreetWidgetBuilder B(BP, Root.Canvas, EStreetScreen::Events);

    B.Blocker(TEXT("PageInputBlocker"), 0, 0, 1920, 1080);
    B.Panel(TEXT("PageBackground"), 0, 0, 1920, 1080, StreetDraw::RGB(0x18191b));
    UStreetImage* Pattern = B.RawImage(TEXT("PatternBackground"), B.Texture(TEXT("Pattern")),
        0, 0, 1920, 1080, StreetDraw::RGB(0xffffff, .26f));
    Pattern->TileSize = FVector2D(272, 470);
    B.Image(TEXT("Wordmark"), TEXT("Wordmark"), -45, 730, 2030, 355, StreetDraw::RGB(0xffffff, .048f));
    B.Panel(TEXT("TopBar"), 0, 0, 1920, 164, Black);
    B.Panel(TEXT("TopBarAccent"), 0, 158, 1920, 6, StreetDraw::RGB(0x303033));

    B.BeginButton(TEXT("BackButton"), FStreetLayout::Back, 52, 39, 174, 89);
    B.HeaderBack(TEXT("Header"), TEXT("HeaderBackPanel"), TEXT("HeaderBackArrow"), TEXT("BackKeyLabel"));
    B.EndButton();
    B.HeaderTitle(TEXT("Header"), TEXT("活动一览"), TEXT("EVENTS"));

    B.Label(TEXT("NewsLabel"), TEXT("NEW ERIDU   /   EVENTS"), 1364, 69, 24, Dim, true, .14f);
    B.Label(TEXT("CounterLabel"), TEXT("01"), 1698, 45, 55, Lime, true, .12f);
    B.Label(TEXT("TotalLabel"), TEXT("/  05"), 1784, 71, 24, White, true, .12f);
    UStreetLabel* Empty = B.Label(TEXT("EmptyLabel"), TEXT("暂无活动"), 0, 490, 51, Gray, false, 0, 1920);
    Empty->SetVisibility(ESlateVisibility::Collapsed);

    B.VerticalBox(TEXT("EventList"), 79, 208, 492, 730);

    B.Panel(TEXT("PosterFrameOuter"), 618, 199, 1220, 727, Black, 34);
    B.Panel(TEXT("PosterFrameMid"), 625, 206, 1206, 713, StreetDraw::RGB(0x38393b), 29);
    B.Panel(TEXT("PosterFrameInner"), 629, 210, 1198, 705, Black, 24);
    B.Panel(TEXT("PosterBackground"), 647, 228, 1162, 502, StreetDraw::RGB(0x23252a));
    UStreetImage* Poster = B.RawImage(TEXT("Poster"), B.Texture(TEXT("Concert")), 647, 228, 1162, 502, White);
    if (UTexture2D* Concert = B.Texture(TEXT("Concert")))
    {
        const float Ratio = (1162.f / 502.f) * float(Concert->GetSizeY()) / float(Concert->GetSizeX());
        const float Half = FMath::Min(.288f, Ratio * .5f);
        const float V = FMath::Max(0.f, .5f - Half / Ratio);
        Poster->UVMin = FVector2D(.5f - Half, V);
        Poster->UVMax = FVector2D(.5f + Half, 1.f - V);
    }
    B.Gradient(TEXT("PosterFade"), 647, 555, 1162, 175, FLinearColor::Transparent, StreetDraw::RGB(0x030305, .91f));
    UStreetLabel* PosterEmpty = B.Label(TEXT("PosterEmptyLabel"), TEXT("加载中…"), 647, 445, 36, Gray, false, 0, 1162);
    PosterEmpty->SetVisibility(ESlateVisibility::Collapsed);
    B.Panel(TEXT("EventBadge"), 669, 248, 165, 51, Lime, 8, -.12f);
    B.Label(TEXT("EventBadgeLabel"), TEXT("限时活动"), 669, 255, 28, Black, false, .13f, 165);
    B.Label(TEXT("PosterTitle"), TEXT("闪耀的此刻"), 677, 627, 68, White, false, .13f);
    B.Panel(TEXT("InfoDivider"), 653, 747, 1153, 3, StreetDraw::RGB(0x393a3b));
    B.Image(TEXT("ClockIcon"), TEXT("Clock"), 684, 775, 35, 35, Gold);
    B.Label(TEXT("TimeTitle"), TEXT("活动时间"), 733, 771, 31, Gold);
    B.Label(TEXT("EventDate"), TEXT("07/12  -  08/04"), 893, 774, 29, White, true, .07f);
    B.Panel(TEXT("BottomBar"), 0, 961, 1920, 119, StreetDraw::RGB(0x09090a, .96f));
    B.Key(TEXT("MoveKeyLabel"), TEXT("W / S"), 80, 999, 102);
    B.Label(TEXT("MoveHint"), TEXT("切换活动"), 205, 997, 31, White);
    UStreetStepDots* Dots = B.Dots(TEXT("StepDots"), 861, 1010, 5);
    Dots->Active = 0;

    B.BeginButton(TEXT("PromptButton"), FStreetLayout::Prompt, 1620, 980, 204, 75);
    B.Key(TEXT("FooterBackKeyLabel"), TEXT("Esc"), 17, 19, 87);
    B.Label(TEXT("BackHint"), TEXT("返回"), 131, 16, 32, White);
    B.EndButton();

    UTextBlock* Description = NewWidget<UTextBlock>(BP, TEXT("Description"));
    UCanvasPanelSlot* DescriptionSlot = Root.Canvas->AddChildToCanvas(Description);
    DescriptionSlot->SetPosition(FVector2D(685, 832));
    DescriptionSlot->SetSize(FVector2D(1090, 76));
    Description->SetVisibility(ESlateVisibility::HitTestInvisible);
    Description->SetAutoWrapText(true);
    Description->SetColorAndOpacity(FSlateColor(White));
    if (UFont* Font = LoadObject<UFont>(nullptr, TEXT("/Game/StreetFonts/F_HYWenHei.F_HYWenHei")))
        Description->SetFont(FSlateFontInfo(Font, 21.f));
}

void BuildSettingsPage(UWidgetBlueprint* BP, const FPageRoot& Root)
{
    FStreetWidgetBuilder B(BP, Root.Canvas, EStreetScreen::Settings);

    B.Blocker(TEXT("PageInputBlocker"), 0, 0, 1920, 1080);
    B.Panel(TEXT("PageBackground"), 0, 0, 1920, 1080, StreetDraw::RGB(0x18191b));
    UStreetImage* Pattern = B.RawImage(TEXT("PatternBackground"), B.Texture(TEXT("Pattern")),
        0, 0, 1920, 1080, StreetDraw::RGB(0xffffff, .18f));
    Pattern->TileSize = FVector2D(272, 470);
    B.Image(TEXT("Wordmark"), TEXT("Wordmark"), -45, 760, 2030, 355, StreetDraw::RGB(0xffffff, .04f));
    B.Panel(TEXT("TopBar"), 0, 0, 1920, 164, Black);
    B.Panel(TEXT("TopBarAccent"), 0, 158, 1920, 6, StreetDraw::RGB(0x303033));

    B.BeginButton(TEXT("BackButton"), FStreetLayout::Back, 52, 39, 174, 89);
    B.HeaderBack(TEXT("Header"), TEXT("HeaderBackPanel"), TEXT("HeaderBackArrow"), TEXT("BackKeyLabel"));
    B.EndButton();
    B.HeaderTitle(TEXT("Header"), TEXT("设置"), TEXT("SETTINGS"));
    B.Label(TEXT("NewsLabel"), TEXT("SYSTEM   /   SETTINGS"), 1364, 69, 24, Dim, true, .14f);

    B.Panel(TEXT("ContentPanel"), 240, 180, 1440, 800, StreetDraw::RGB(0x101113), 24, -.03f);
    B.Panel(TEXT("ContentBorder"), 246, 186, 1428, 788, StreetDraw::RGB(0x1b1d21), 20, -.03f);
    B.Panel(TEXT("ContentInner"), 252, 192, 1416, 776, StreetDraw::RGB(0x121417), 16, -.03f);
    B.Panel(TEXT("ContentAccent"), 280, 214, 6, 76, Lime, 3, -.1f);
    B.Label(TEXT("ContentTitle"), TEXT("系统设置"), 308, 210, 40, White, false, .1f);
    B.Label(TEXT("ContentTag"), TEXT("SYSTEM SETTINGS"), 310, 262, 18, Gray, true, .12f);
    B.Label(TEXT("ContentHint"), TEXT("A / D 调整   ·   Enter 确认"), 1180, 224, 20, Dim, true, .06f);
    B.VerticalBox(TEXT("SettingList"), 280, 286, 1320, 680);

    B.Panel(TEXT("FooterBar"), 0, 1000, 1920, 80, StreetDraw::RGB(0x09090a, .96f));
    B.Key(TEXT("FooterSelectKey"), TEXT("W / S"), 80, 1022, 102);
    B.Label(TEXT("FooterSelectHint"), TEXT("选择"), 205, 1020, 28, White);
    B.Key(TEXT("FooterAdjustKey"), TEXT("A / D"), 360, 1022, 102);
    B.Label(TEXT("FooterAdjustHint"), TEXT("调整"), 485, 1020, 28, White);
    B.Key(TEXT("FooterConfirmKey"), TEXT("Enter"), 640, 1022, 100);
    B.Label(TEXT("FooterConfirmHint"), TEXT("确认"), 765, 1020, 28, White);
    B.Key(TEXT("FooterBackKey"), TEXT("Esc"), 920, 1022, 87);
    B.Label(TEXT("FooterBackHint"), TEXT("返回"), 1035, 1020, 28, White);
}

void BuildConfirmPage(UWidgetBlueprint* BP, const FPageRoot& Root)
{
    FStreetWidgetBuilder B(BP, Root.Canvas, EStreetScreen::Confirm);

    B.Blocker(TEXT("ModalScrim"), 0, 0, 1920, 1080, StreetDraw::RGB(0x050506, .72f));
    B.Panel(TEXT("DialogShadow"), 500, 292, 920, 500, StreetDraw::RGB(0x000000, .6f), 28, -.03f);
    B.Panel(TEXT("DialogPanel"), 520, 300, 880, 480, StreetDraw::RGB(0x141619), 24, -.04f);
    B.Panel(TEXT("DialogBorder"), 528, 308, 864, 464, StreetDraw::RGB(0x1f2227), 18, -.04f);
    B.Panel(TEXT("DialogAccent"), 560, 330, 6, 70, Lime, 3, -.1f);
    B.Label(TEXT("TitleText"), TEXT("恢复默认设置"), 594, 326, 42, White, false, .1f);
    B.Label(TEXT("MessageText"), TEXT("将画质、音频、语言与输入选项恢复为初始值。"), 596, 404, 24, Gray, false, .05f);
    B.Panel(TEXT("DialogDivider"), 588, 470, 744, 2, StreetDraw::RGB(0x34373d));
    B.Label(TEXT("DialogTag"), TEXT("CONFIRM"), 596, 498, 18, Dim, true, .14f);

    B.BeginButton(TEXT("YesButton"), FStreetLayout::Yes, 590, 620, 340, 86);
    B.Panel(TEXT("YesBg"), 0, 0, 340, 86, Lime, 24, -.06f);
    B.Key(TEXT("YesKeyLabel"), TEXT("Enter"), 18, 25, 86);
    B.Label(TEXT("YesLabel"), TEXT("确认"), 0, 24, 32, Black, false, .1f, 340);
    B.EndButton();

    B.BeginButton(TEXT("NoButton"), FStreetLayout::No, 990, 620, 340, 86);
    B.Panel(TEXT("NoBg"), 0, 0, 340, 86, Dark, 24, -.06f);
    B.Key(TEXT("NoKeyLabel"), TEXT("Esc"), 18, 25, 86);
    B.Label(TEXT("NoLabel"), TEXT("取消"), 0, 24, 32, White, false, .1f, 340);
    B.EndButton();
}

UWidgetBlueprint* BuildRoot()
{
    UWidgetBlueprint* BP = NewWidgetBlueprint(TEXT("WBP_StreetRoot"), UStreetRoot::StaticClass());
    if (!BP) return nullptr;

    UOverlay* LayerRoot = AddRootWidget<UOverlay>(BP, TEXT("LayerRoot"));
    auto AddLayer = [LayerRoot](UWidget* Widget)
    {
        UOverlaySlot* Slot = LayerRoot->AddChildToOverlay(Widget);
        Slot->SetHorizontalAlignment(HAlign_Fill);
        Slot->SetVerticalAlignment(VAlign_Fill);
    };

    AddLayer(NewWidget<UCommonActivatableWidgetStack>(BP, TEXT("HudStack")));
    AddLayer(NewWidget<UCommonActivatableWidgetStack>(BP, TEXT("PageStack")));
    AddLayer(NewWidget<UCommonActivatableWidgetStack>(BP, TEXT("ModalStack")));
    UCanvasPanel* OverlayRoot = NewWidget<UCanvasPanel>(BP, TEXT("OverlayRoot"));
    OverlayRoot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    AddLayer(OverlayRoot);
    return BP;
}

UWidgetBlueprint* BuildPage(const TCHAR* Name, UClass* Parent, const TFunctionRef<void(UWidgetBlueprint*, const FPageRoot&)> Build)
{
    UWidgetBlueprint* BP = NewWidgetBlueprint(Name, Parent);
    if (!BP) return nullptr;
    FPageRoot Root = CreatePageRoot(BP);
    Build(BP, Root);
    if (!FinishWidgetBlueprint(BP)) return nullptr;
    return BP;
}

bool GenerateAll()
{
    EnsureFont(TEXT("F_HYWenHei"), TEXT("/Game/StreetFonts/HYWenHei-85J.HYWenHei-85J"));
    EnsureFont(TEXT("F_MontHeavy"), TEXT("/Game/StreetFonts/Mont-Heavy.Mont-Heavy"));

    UWidgetBlueprint* District = BuildPage(TEXT("WBP_StreetDistrict"), UStreetDistrict::StaticClass(), BuildDistrictPage);
    if (!District) return false;
    UWidgetBlueprint* Menu = BuildPage(TEXT("WBP_StreetMenu"), UStreetMenu::StaticClass(), BuildMenuPage);
    if (!Menu) return false;
    UWidgetBlueprint* Events = BuildPage(TEXT("WBP_StreetEvents"), UStreetEvents::StaticClass(), BuildEventsPage);
    if (!Events) return false;
    UWidgetBlueprint* Settings = BuildPage(TEXT("WBP_StreetSettings"), UStreetSettings::StaticClass(), BuildSettingsPage);
    if (!Settings) return false;
    UWidgetBlueprint* Confirm = BuildPage(TEXT("WBP_StreetConfirm"), UStreetConfirm::StaticClass(), BuildConfirmPage);
    if (!Confirm) return false;

    UWidgetBlueprint* Root = BuildRoot();
    if (!Root) return false;
    if (!FinishWidgetBlueprint(Root)) return false;

    if (UStreetRoot* CDO = Cast<UStreetRoot>(Root->GeneratedClass->GetDefaultObject()))
    {
        CDO->DistrictClass = LoadClass<UStreetPage>(nullptr, TEXT("/Game/StreetUI/WBP_StreetDistrict.WBP_StreetDistrict_C"));
        CDO->MenuClass = LoadClass<UStreetPage>(nullptr, TEXT("/Game/StreetUI/WBP_StreetMenu.WBP_StreetMenu_C"));
        CDO->EventsClass = LoadClass<UStreetPage>(nullptr, TEXT("/Game/StreetUI/WBP_StreetEvents.WBP_StreetEvents_C"));
        CDO->SettingsClass = LoadClass<UStreetPage>(nullptr, TEXT("/Game/StreetUI/WBP_StreetSettings.WBP_StreetSettings_C"));
        CDO->ConfirmClass = LoadClass<UStreetPage>(nullptr, TEXT("/Game/StreetUI/WBP_StreetConfirm.WBP_StreetConfirm_C"));
        if (!SaveAsset(Root)) return false;
    }

    UE_LOG(LogTemp, Display, TEXT("StreetUI: generated layered root, pages and dynamic row Widget Blueprints"));
    return true;
}
} // namespace
#endif

UStreetUIWidgetsCommandlet::UStreetUIWidgetsCommandlet()
{
    IsClient = false;
    IsEditor = true;
    IsServer = false;
    LogToConsole = true;
}

int32 UStreetUIWidgetsCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
    return GenerateAll() ? 0 : 1;
#else
    return 0;
#endif
}
