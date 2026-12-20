#pragma once
#include "CoreMinimal.h"
#include "Layout/Geometry.h"

class FSlateWindowElementList;
class UTexture2D;

namespace StreetDraw
{
using Color = FLinearColor;

Color RGB(uint32 Hex, float Alpha = 1.f);

void Box(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo,
    const FVector2f& Pos, const FVector2f& Size, Color C, float Radius = 0, float Skew = 0);
void Gradient(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo,
    const FVector2f& Pos, const FVector2f& Size, Color A, Color B);
void Image(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo,
    UTexture2D* Texture, const FVector2f& Pos, const FVector2f& Size, Color C,
    const FBox2f& UV, float Skew = 0);
void Text(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo,
    const FString& Str, const FVector2f& Pos, float Pixels, Color C,
    bool bLatin = false, float Slant = 0, float CenterWidth = 0);
void Arrow(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geo,
    const FVector2f& Center, float Size, Color C, bool bLeft = false);
}
