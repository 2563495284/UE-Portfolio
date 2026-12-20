#pragma once
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class UStreetElement;

class SStreetElement final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SStreetElement) {}
        SLATE_ARGUMENT(TWeakObjectPtr<UStreetElement>, Element)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args);
    virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100, 100); }
    virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool) const override;
    virtual FReply OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& Event) override;
    virtual FReply OnMouseButtonUp(const FGeometry& Geo, const FPointerEvent& Event) override;

private:
    TWeakObjectPtr<UStreetElement> Element;
};
