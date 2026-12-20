#include "StreetEventRow.h"
#include "StreetDraw.h"

UStreetEventRow::UStreetEventRow()
{
}

void UStreetEventRow::SetRow(int32 InNumber, const FString& InTitle, const FString& InTag,
    bool bInActive, bool bInHovered)
{
    Number = InNumber;
    Title = InTitle;
    Tag = InTag;
    bActive = bInActive;
    bHovered = bInHovered;
    RefreshElement();
}

int32 UStreetEventRow::PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
    int32 Layer, const FWidgetStyle&) const
{
    const FLinearColor Black = StreetDraw::RGB(0x09090b), White = StreetDraw::RGB(0xf7f7f6);
    const FLinearColor Lime = StreetDraw::RGB(0xd8ff00), Gray = StreetDraw::RGB(0xb2b3b6);
    const float X = 4.f + (bActive ? 12.f : 0.f);
    const float Y = 4.f;
    const FLinearColor Ink = bActive ? Black : White;

    StreetDraw::Box(Out, Layer, Geo, FVector2f(X - 4, Y - 4), FVector2f(478, 138),
        bActive ? Lime : bHovered ? White : Black, 26, -.11f);
    StreetDraw::Box(Out, Layer, Geo, FVector2f(X, Y), FVector2f(470, 130), Black, 23, -.11f);
    StreetDraw::Box(Out, Layer, Geo, FVector2f(X + 6, Y + 6), FVector2f(458, 118),
        bActive ? Lime : bHovered ? StreetDraw::RGB(0x454648) : StreetDraw::RGB(0x292a2c), 18, -.11f);
    StreetDraw::Box(Out, Layer, Geo, FVector2f(X + 33, Y + 33), FVector2f(64, 64),
        bActive ? Black : StreetDraw::RGB(0x151516), 32);
    StreetDraw::Text(Out, Layer, Geo, FString::Printf(TEXT("%02d"), Number),
        FVector2f(X + 33, Y + 48), 26, bActive ? Lime : Gray, true, .14f, 64);
    StreetDraw::Text(Out, Layer, Geo, Title, FVector2f(X + 117, Y + 20), 39, Ink, false, .11f);
    StreetDraw::Text(Out, Layer, Geo, Tag, FVector2f(X + 119, Y + 78), 19,
        bActive ? StreetDraw::RGB(0x3e4802) : Gray, true, .1f);
    if (bActive)
        StreetDraw::Arrow(Out, ++Layer, Geo, FVector2f(X + 421, Y + 64), 22, Black);
    return Layer;
}
