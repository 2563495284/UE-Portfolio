#pragma once
#include "CoreMinimal.h"
#include "Layout/Geometry.h"
#include "StreetTypes.h"

class UCanvasPanel;
class UStreetArrow;
class UStreetButton;
class UStreetEventRow;
class UStreetGradient;
class UStreetHitBlocker;
class UStreetImage;
class UStreetLabel;
class UStreetPanel;
class UStreetStepDots;
class UTexture2D;
class UWidget;
class UWidgetBlueprint;
class UVerticalBox;

/** Low-level helper that populates a Widget Blueprint tree with StreetUI components. */
class FStreetWidgetBuilder
{
public:
    FStreetWidgetBuilder(UWidgetBlueprint* InBlueprint, UCanvasPanel* InCanvas, EStreetScreen InScreen);

    UCanvasPanel* AddCanvasPanel(FName Name, float X, float Y, float W, float H);
    void UseCanvas(UCanvasPanel* InCanvas) { ActiveCanvas = InCanvas; }

    /** Creates a composite button and redirects subsequent element calls into its content canvas. */
    UStreetButton* BeginButton(FName Name, int32 Action, float X, float Y, float W, float H);
    void EndButton();

    UStreetHitBlocker* Blocker(FName Name, float X, float Y, float W, float H,
        const FLinearColor& Color = FLinearColor::Transparent);
    UVerticalBox* VerticalBox(FName Name, float X, float Y, float W, float H);

    UStreetPanel* Panel(FName Name, float X, float Y, float W, float H,
        const FLinearColor& Color, float Radius = 0, float Skew = 0);
    UStreetImage* Image(FName Name, FName ArtKey, float X, float Y, float W, float H,
        const FLinearColor& Tint, float Skew = 0);
    UStreetImage* RawImage(FName Name, UTexture2D* Texture, float X, float Y, float W, float H,
        const FLinearColor& Tint, const FVector2D& UVMin = FVector2D(0, 0),
        const FVector2D& UVMax = FVector2D(1, 1), float Skew = 0);
    UStreetImage* Atlas(FName Name, float X, float Y, float D, int32 U, int32 V,
        int32 W, int32 H, const FLinearColor& Tint);
    UStreetLabel* Label(FName Name, const FString& Text, float X, float Y, float Pixels,
        const FLinearColor& Color, bool bLatin = false, float Slant = 0, float CenterWidth = 0);
    UStreetGradient* Gradient(FName Name, float X, float Y, float W, float H,
        const FLinearColor& A, const FLinearColor& B);
    UStreetArrow* Arrow(FName Name, float CenterX, float CenterY, float Size,
        const FLinearColor& Color, bool bLeft = false);
    UStreetEventRow* EventRow(FName Name, float X, float Y);
    UStreetStepDots* Dots(FName Name, float X, float Y, int32 Count);

    UStreetLabel* Key(FName LabelName, const FString& Text, float X, float Y, float Width = 60);
    void Gift(const FString& Prefix, float X, float Y, float D, const FLinearColor& Ink,
        const FLinearColor& Cut, FName CutVName = NAME_None, FName CutHName = NAME_None);
    void HeaderBack(const FString& Prefix, FName BackPanelName, FName BackArrowName, FName KeyLabelName);
    void HeaderTitle(const FString& Prefix, const FString& Name, const FString& Tag);

    UTexture2D* Texture(FName Key);
    UTexture2D* TextureByAsset(const TCHAR* AssetName);

private:
    template <typename T>
    T* AddToCanvas(FName Name, float X, float Y, float W, float H);

    UWidgetBlueprint* Blueprint;
    UCanvasPanel* ActiveCanvas;
    EStreetScreen Screen;
    TMap<FName, TObjectPtr<UTexture2D>> TextureCache;
    TArray<TObjectPtr<UCanvasPanel>> CanvasStack;
};
