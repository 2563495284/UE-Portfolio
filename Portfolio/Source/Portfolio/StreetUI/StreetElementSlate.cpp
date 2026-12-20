#include "StreetElementSlate.h"
#include "StreetElement.h"

void SStreetElement::Construct(const FArguments& Args)
{
    Element = Args._Element;
    SetCanTick(false);
}

int32 SStreetElement::OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&,
    FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool) const
{
    if (UStreetElement* Widget = Element.Get())
        return Widget->PaintElement(Geo, Out, Layer, Style);
    return Layer;
}

FReply SStreetElement::OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& Event)
{
    if (UStreetElement* Widget = Element.Get())
        return Widget->HandleElementMouseButtonDown(Geo, Event);
    return FReply::Unhandled();
}

FReply SStreetElement::OnMouseButtonUp(const FGeometry& Geo, const FPointerEvent& Event)
{
    if (UStreetElement* Widget = Element.Get())
        return Widget->HandleElementMouseButtonUp(Geo, Event);
    return FReply::Unhandled();
}
