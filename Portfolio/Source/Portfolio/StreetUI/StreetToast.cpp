#include "StreetToast.h"
#include "StreetDraw.h"

void UStreetToast::SetMessage(const FString& InMessage)
{
    Message = InMessage;
    RefreshElement();
}

int32 UStreetToast::PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
    int32 Layer, const FWidgetStyle&) const
{
    StreetDraw::Box(Out, Layer, Geo, FVector2f(0, 0), FVector2f(Geo.GetLocalSize()),
        StreetDraw::RGB(0x09090b, .94f), 24, -.04f);
    StreetDraw::Box(Out, Layer, Geo, FVector2f(18, 16), FVector2f(5, 32),
        StreetDraw::RGB(0xd8ff00), 3, -.12f);
    StreetDraw::Text(Out, Layer, Geo, Message, FVector2f(40, 17), 23,
        StreetDraw::RGB(0xf7f7f6), false, .04f);
    return Layer;
}
