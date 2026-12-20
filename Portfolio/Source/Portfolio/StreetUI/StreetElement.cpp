#include "StreetElement.h"
#include "StreetElementSlate.h"

UStreetElement::UStreetElement()
{
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UStreetElement::RefreshElement()
{
    if (View.IsValid()) View->Invalidate(EInvalidateWidgetReason::Paint);
}

TSharedRef<SWidget> UStreetElement::RebuildWidget()
{
    return SAssignNew(View, SStreetElement).Element(this);
}

void UStreetElement::ReleaseSlateResources(bool bReleaseChildren)
{
    Super::ReleaseSlateResources(bReleaseChildren);
    View.Reset();
}

void UStreetElement::SynchronizeProperties()
{
    Super::SynchronizeProperties();
    RefreshElement();
}

int32 UStreetElement::PaintElement(const FGeometry&, FSlateWindowElementList&, int32 Layer,
    const FWidgetStyle&) const
{
    return Layer;
}

FReply UStreetElement::HandleElementMouseButtonDown(const FGeometry&, const FPointerEvent&)
{
    return FReply::Unhandled();
}

FReply UStreetElement::HandleElementMouseButtonUp(const FGeometry&, const FPointerEvent&)
{
    return FReply::Unhandled();
}
