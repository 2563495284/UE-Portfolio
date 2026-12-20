#include "StreetArrow.h"
#include "StreetDraw.h"

UStreetArrow::UStreetArrow()
{
    Color = FLinearColor::White;
}

int32 UStreetArrow::PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
    int32 Layer, const FWidgetStyle&) const
{
    const FVector2f Center = FVector2f(Geo.GetLocalSize()) * .5f;
    StreetDraw::Arrow(Out, Layer, Geo, Center, Size, Color, bLeft);
    return Layer;
}
