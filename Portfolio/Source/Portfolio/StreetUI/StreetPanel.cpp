#include "StreetPanel.h"
#include "StreetDraw.h"

UStreetPanel::UStreetPanel()
{
    Color = StreetDraw::RGB(0xf7f7f6);
}

int32 UStreetPanel::PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
    int32 Layer, const FWidgetStyle&) const
{
    StreetDraw::Box(Out, Layer, Geo, FVector2f(0, 0), FVector2f(Geo.GetLocalSize()), Color, Radius, Skew);
    return Layer;
}
