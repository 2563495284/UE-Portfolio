#include "StreetHitBlocker.h"
#include "StreetDraw.h"
#include "Input/Events.h"

UStreetHitBlocker::UStreetHitBlocker()
{
    SetVisibility(ESlateVisibility::Visible);
}

int32 UStreetHitBlocker::PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
    int32 Layer, const FWidgetStyle&) const
{
    if (Color.A > 0.f)
    {
        StreetDraw::Box(Out, Layer, Geo, FVector2f(0, 0), FVector2f(Geo.GetLocalSize()), Color);
    }
    return Layer;
}

FReply UStreetHitBlocker::HandleElementMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
    // Left clicks stay with the upper layer. Right clicks bubble to the page so
    // the shared back gesture still works while a modal is open.
    return Event.GetEffectingButton() == EKeys::LeftMouseButton ? FReply::Handled() : FReply::Unhandled();
}

FReply UStreetHitBlocker::HandleElementMouseButtonUp(const FGeometry&, const FPointerEvent& Event)
{
    return Event.GetEffectingButton() == EKeys::LeftMouseButton ? FReply::Handled() : FReply::Unhandled();
}
