#include "StreetDraw.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "UObject/StrongObjectPtr.h"

namespace StreetDraw
{
namespace
{
FPaintGeometry Rect(const FGeometry& Geo, float X, float Y, float W, float H, float Skew = 0)
{
    return Geo.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y)),
        FSlateRenderTransform(FShear2D(Skew, 0)));
}

UFont* GetFont(bool bLatin)
{
    static TStrongObjectPtr<UFont> Chinese;
    static TStrongObjectPtr<UFont> Latin;
    TStrongObjectPtr<UFont>& Slot = bLatin ? Latin : Chinese;
    if (!Slot.IsValid())
    {
        Slot.Reset(LoadObject<UFont>(nullptr, bLatin
            ? TEXT("/Game/StreetFonts/F_MontHeavy.F_MontHeavy")
            : TEXT("/Game/StreetFonts/F_HYWenHei.F_HYWenHei")));
    }
    return Slot.Get();
}
}

Color RGB(uint32 Hex, float Alpha)
{
    Color C = Color::FromSRGBColor(FColor(Hex >> 16, (Hex >> 8) & 255, Hex & 255, 255));
    C.A = Alpha;
    return C;
}

void Box(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo,
    const FVector2f& Pos, const FVector2f& Size, Color C, float Radius, float Skew)
{
    FSlateRoundedBoxBrush Brush(Color::White, Radius);
    FSlateDrawElement::MakeBox(Out, Layer, Rect(Geo, Pos.X, Pos.Y, Size.X, Size.Y, Skew),
        &Brush, ESlateDrawEffect::None, C);
}

void Gradient(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo,
    const FVector2f& Pos, const FVector2f& Size, Color A, Color B)
{
    TArray<FSlateGradientStop> Stops;
    Stops.Emplace(FVector2f(0, 0), A);
    Stops.Emplace(FVector2f(Size.X, Size.Y), B);
    FSlateDrawElement::MakeGradient(Out, ++Layer,
        Rect(Geo, Pos.X, Pos.Y, Size.X, Size.Y), MoveTemp(Stops), Orient_Horizontal);
}

void Image(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo,
    UTexture2D* Texture, const FVector2f& Pos, const FVector2f& Size, Color C,
    const FBox2f& UV, float Skew)
{
    if (!Texture) return;
    FSlateBrush Brush;
    Brush.DrawAs = ESlateBrushDrawType::Image;
    Brush.SetResourceObject(Texture);
    Brush.SetUVRegion(UV);
    Brush.SetImageSize(Size);
    FSlateDrawElement::MakeBox(Out, ++Layer, Rect(Geo, Pos.X, Pos.Y, Size.X, Size.Y, Skew),
        &Brush, ESlateDrawEffect::None, C);
}

void Text(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo,
    const FString& Str, const FVector2f& Pos, float Pixels, Color C,
    bool bLatin, float Slant, float CenterWidth)
{
    if (!GetFont(bLatin)) return;
    FSlateFontInfo Font(GetFont(bLatin), Pixels * .75f);
    Font.SkewAmount = Slant;
    float X = Pos.X;
    if (CenterWidth > 0)
    {
        const FVector2D TextSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Str, Font);
        X += (CenterWidth - TextSize.X) * .5f;
    }
    const float W = FMath::Max(CenterWidth, Geo.GetLocalSize().X);
    FSlateDrawElement::MakeText(Out, Layer, Rect(Geo, X, Pos.Y, W, Pixels * 1.5f),
        Str, Font, ESlateDrawEffect::None, C);
}

void Arrow(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo,
    const FVector2f& Center, float Size, Color C, bool bLeft)
{
    const float Sign = bLeft ? -1.f : 1.f;
    TArray<FVector2f> Points = {
        {Center.X - Sign * Size * .36f, Center.Y - Size * .55f},
        {Center.X + Sign * Size * .25f, Center.Y},
        {Center.X - Sign * Size * .36f, Center.Y + Size * .55f}
    };
    FSlateDrawElement::MakeLines(Out, Layer,
        Geo.ToPaintGeometry(FVector2f(Geo.GetLocalSize()), FSlateLayoutTransform()),
        Points, ESlateDrawEffect::None, C, true, Size * .29f);
}
}
