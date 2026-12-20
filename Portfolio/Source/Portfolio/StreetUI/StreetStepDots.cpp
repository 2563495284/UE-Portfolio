#include "StreetStepDots.h"
#include "StreetDraw.h"

UStreetStepDots::UStreetStepDots()
{
    ActiveColor = StreetDraw::RGB(0xd8ff00);
    InactiveColor = StreetDraw::RGB(0x6e7076);
}

int32 UStreetStepDots::PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
    int32 Layer, const FWidgetStyle&) const
{
    for (int32 i = 0; i < Count; ++i)
    {
        StreetDraw::Box(Out, Layer, Geo, FVector2f(i * 42.f, 0.f), FVector2f(30, 14),
            i == Active ? ActiveColor : InactiveColor, 3, -.29f);
    }
    return Layer;
}
