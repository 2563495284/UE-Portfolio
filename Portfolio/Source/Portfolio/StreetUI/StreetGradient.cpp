#include "StreetGradient.h"
#include "StreetDraw.h"

UStreetGradient::UStreetGradient()
{
    ColorA = FLinearColor::White;
    ColorB = FLinearColor::Transparent;
}

int32 UStreetGradient::PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
    int32 Layer, const FWidgetStyle&) const
{
    StreetDraw::Gradient(Out, Layer, Geo, FVector2f(0, 0), FVector2f(Geo.GetLocalSize()), ColorA, ColorB);
    return Layer;
}
