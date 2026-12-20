#include "StreetWidgetBuilder.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Engine/Texture2D.h"
#include "WidgetBlueprint.h"
#include "StreetArrow.h"
#include "StreetButton.h"
#include "StreetDraw.h"
#include "StreetEventRow.h"
#include "StreetGradient.h"
#include "StreetHitBlocker.h"
#include "StreetImage.h"
#include "StreetLabel.h"
#include "StreetLayout.h"
#include "StreetPanel.h"
#include "StreetStepDots.h"

template <typename T>
T* FStreetWidgetBuilder::AddToCanvas(FName Name, float X, float Y, float W, float H)
{
    T* Widget = Blueprint->WidgetTree->ConstructWidget<T>(T::StaticClass(), Name);
    Blueprint->OnVariableAdded(Widget->GetFName());
    UCanvasPanelSlot* Slot = ActiveCanvas->AddChildToCanvas(Widget);
    Slot->SetPosition(FVector2D(X, Y));
    Slot->SetSize(FVector2D(W, H));
    return Widget;
}

FStreetWidgetBuilder::FStreetWidgetBuilder(UWidgetBlueprint* InBlueprint, UCanvasPanel* InCanvas, EStreetScreen InScreen)
    : Blueprint(InBlueprint), ActiveCanvas(InCanvas), Screen(InScreen)
{
}

UCanvasPanel* FStreetWidgetBuilder::AddCanvasPanel(FName Name, float X, float Y, float W, float H)
{
    UCanvasPanel* Panel = AddToCanvas<UCanvasPanel>(Name, X, Y, W, H);
    Panel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    return Panel;
}

UStreetButton* FStreetWidgetBuilder::BeginButton(FName Name, int32 Action, float X, float Y, float W, float H)
{
    UStreetButton* Button = AddToCanvas<UStreetButton>(Name, X, Y, W, H);
    Button->Command = Action;

    const FName ContentName(*(Name.ToString() + TEXT("_Content")));
    UCanvasPanel* Content = Blueprint->WidgetTree->ConstructWidget<UCanvasPanel>(
        UCanvasPanel::StaticClass(), ContentName);
    Blueprint->OnVariableAdded(Content->GetFName());
    Content->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Button->SetContent(Content);
    if (UButtonSlot* Slot = Cast<UButtonSlot>(Button->GetContentSlot()))
    {
        Slot->SetPadding(FMargin(0));
        Slot->SetHorizontalAlignment(HAlign_Fill);
        Slot->SetVerticalAlignment(VAlign_Fill);
    }

    CanvasStack.Add(ActiveCanvas);
    ActiveCanvas = Content;
    return Button;
}

void FStreetWidgetBuilder::EndButton()
{
    if (CanvasStack.Num() > 0) ActiveCanvas = CanvasStack.Pop();
}

UStreetHitBlocker* FStreetWidgetBuilder::Blocker(FName Name, float X, float Y, float W, float H,
    const FLinearColor& Color)
{
    UStreetHitBlocker* Widget = AddToCanvas<UStreetHitBlocker>(Name, X, Y, W, H);
    Widget->Color = Color;
    return Widget;
}

UVerticalBox* FStreetWidgetBuilder::VerticalBox(FName Name, float X, float Y, float W, float H)
{
    UVerticalBox* Widget = AddToCanvas<UVerticalBox>(Name, X, Y, W, H);
    Widget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    return Widget;
}

UTexture2D* FStreetWidgetBuilder::Texture(FName Key)
{
    if (TObjectPtr<UTexture2D>* Found = TextureCache.Find(Key))
        return Found->Get();
    const FString AssetName = FString(TEXT("T_")) + Key.ToString();
    UTexture2D* Loaded = TextureByAsset(*AssetName);
    TextureCache.Add(Key, Loaded);
    return Loaded;
}

UTexture2D* FStreetWidgetBuilder::TextureByAsset(const TCHAR* AssetName)
{
    const FString Path = FString::Printf(TEXT("/Game/StreetUI/%s.%s"), AssetName, AssetName);
    return LoadObject<UTexture2D>(nullptr, *Path);
}

UStreetPanel* FStreetWidgetBuilder::Panel(FName Name, float X, float Y, float W, float H,
    const FLinearColor& Color, float Radius, float Skew)
{
    UStreetPanel* Widget = AddToCanvas<UStreetPanel>(Name, X, Y, W, H);
    Widget->Color = Color;
    Widget->Radius = Radius;
    Widget->Skew = Skew;
    return Widget;
}

UStreetImage* FStreetWidgetBuilder::Image(FName Name, FName ArtKey, float X, float Y, float W, float H,
    const FLinearColor& Tint, float Skew)
{
    return RawImage(Name, Texture(ArtKey), X, Y, W, H, Tint, FVector2D(0, 0), FVector2D(1, 1), Skew);
}

UStreetImage* FStreetWidgetBuilder::RawImage(FName Name, UTexture2D* Texture, float X, float Y,
    float W, float H, const FLinearColor& Tint, const FVector2D& UVMin, const FVector2D& UVMax, float Skew)
{
    UStreetImage* Widget = AddToCanvas<UStreetImage>(Name, X, Y, W, H);
    Widget->Texture = Texture;
    Widget->Tint = Tint;
    Widget->UVMin = UVMin;
    Widget->UVMax = UVMax;
    Widget->Skew = Skew;
    return Widget;
}

UStreetImage* FStreetWidgetBuilder::Atlas(FName Name, float X, float Y, float D, int32 U, int32 V,
    int32 W, int32 H, const FLinearColor& Tint)
{
    const float AH = 1024.f;
    const float S = D / FMath::Max(W, H);
    const float RX = X + (D - W * S) / 2.f;
    const float RY = Y + (D - H * S) / 2.f;
    return RawImage(Name, Texture(TEXT("MainAtlas")), RX, RY, W * S, H * S, Tint,
        FVector2D(U / 512.f, V / AH), FVector2D((U + W) / 512.f, (V + H) / AH));
}

UStreetLabel* FStreetWidgetBuilder::Label(FName Name, const FString& Text, float X, float Y,
    float Pixels, const FLinearColor& Color, bool bLatin, float Slant, float CenterWidth)
{
    const float Width = CenterWidth > 0 ? CenterWidth : FMath::Max(100.f, Text.Len() * Pixels * .8f);
    UStreetLabel* Widget = AddToCanvas<UStreetLabel>(Name, X, Y, Width, Pixels * 1.5f);
    Widget->Text = Text;
    Widget->Pixels = Pixels;
    Widget->Color = Color;
    Widget->bLatin = bLatin;
    Widget->Slant = Slant;
    Widget->CenterWidth = CenterWidth;
    return Widget;
}

UStreetGradient* FStreetWidgetBuilder::Gradient(FName Name, float X, float Y, float W, float H,
    const FLinearColor& A, const FLinearColor& B)
{
    UStreetGradient* Widget = AddToCanvas<UStreetGradient>(Name, X, Y, W, H);
    Widget->ColorA = A;
    Widget->ColorB = B;
    return Widget;
}

UStreetArrow* FStreetWidgetBuilder::Arrow(FName Name, float CenterX, float CenterY, float Size,
    const FLinearColor& Color, bool bLeft)
{
    const float Extent = Size * 1.2f;
    UStreetArrow* Widget = AddToCanvas<UStreetArrow>(Name, CenterX - Extent * .5f, CenterY - Extent * .5f,
        Extent, Extent);
    Widget->Size = Size;
    Widget->Color = Color;
    Widget->bLeft = bLeft;
    return Widget;
}

UStreetEventRow* FStreetWidgetBuilder::EventRow(FName Name, float PX, float PY)
{
    return AddToCanvas<UStreetEventRow>(Name, PX - 4.f, PY - 4.f, 492.f, 138.f);
}

UStreetStepDots* FStreetWidgetBuilder::Dots(FName Name, float X, float Y, int32 Count)
{
    return AddToCanvas<UStreetStepDots>(Name, X, Y, Count * 42.f, 14.f);
}

UStreetLabel* FStreetWidgetBuilder::Key(FName LabelName, const FString& Text, float X, float Y, float Width)
{
    Panel(FName(*(LabelName.ToString() + TEXT("_Shadow"))), X, Y + 3, Width, 37, StreetDraw::RGB(0x6e7076), 8);
    Panel(FName(*(LabelName.ToString() + TEXT("_Cap"))), X, Y, Width, 35, StreetDraw::RGB(0xf7f7f6), 8);
    return Label(LabelName, Text, X, Y + 4, 21, StreetDraw::RGB(0x09090b), true, 0, Width);
}

void FStreetWidgetBuilder::Gift(const FString& Prefix, float X, float Y, float D,
    const FLinearColor& Ink, const FLinearColor& Cut, FName CutVName, FName CutHName)
{
    if (D <= 0) return;
    Atlas(FName(*(Prefix + TEXT("Icon"))), X, Y, D, 365, 573, 98, 90, Ink);
    Panel(CutVName.IsNone() ? FName(*(Prefix + TEXT("CutV"))) : CutVName,
        X + .44f * D, Y + .18f * D, D * .12f, D * .79f, Cut);
    Panel(CutHName.IsNone() ? FName(*(Prefix + TEXT("CutH"))) : CutHName,
        X, Y + .45f * D, D, D * .08f, Cut);
}

void FStreetWidgetBuilder::HeaderBack(const FString& Prefix, FName BackPanelName, FName BackArrowName,
    FName KeyLabelName)
{
    Panel(FName(*(Prefix + TEXT("BackOuter"))), 0, 0, 174, 89, StreetDraw::RGB(0x09090b), 48);
    Panel(BackPanelName, 7, 7, 160, 75, StreetDraw::RGB(0x202124), 40);
    Arrow(BackArrowName, 40, 44, 29, StreetDraw::RGB(0xf7f7f6), true);
    Key(KeyLabelName, TEXT("Esc"), 71, 24, 72);
}

void FStreetWidgetBuilder::HeaderTitle(const FString& Prefix, const FString& Name, const FString& Tag)
{
    Label(FName(*(Prefix + TEXT("Title"))), Name, 251, 48, 54, StreetDraw::RGB(0xf7f7f6), false, .14f);
    Panel(FName(*(Prefix + TEXT("Divider"))), 488, 64, 5, 42, StreetDraw::RGB(0xb2b3b6), 1, -.18f);
    Label(FName(*(Prefix + TEXT("Tag"))), Tag, 515, 71, 24, StreetDraw::RGB(0xb2b3b6), true, .15f);
}
