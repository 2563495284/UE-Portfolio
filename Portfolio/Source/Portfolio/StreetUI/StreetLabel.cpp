#include "StreetLabel.h"
#include "StreetDraw.h"

UStreetLabel::UStreetLabel()
{
    Color = FLinearColor::White;
}

void UStreetLabel::SetLabel(const FString& InText)
{
    if (Text == InText) return;
    Text = InText;
    RefreshElement();
}

int32 UStreetLabel::PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
    int32 Layer, const FWidgetStyle&) const
{
    StreetDraw::Text(Out, Layer, Geo, Text, FVector2f(0, 0), Pixels, Color, bLatin, Slant, CenterWidth);
    return Layer;
}
