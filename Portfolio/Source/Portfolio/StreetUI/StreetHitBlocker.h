#pragma once
#include "CoreMinimal.h"
#include "StreetElement.h"
#include "StreetHitBlocker.generated.h"

/** Full-rectangle hit-test surface used to keep input inside a page or modal layer. */
UCLASS()
class UStreetHitBlocker : public UStreetElement
{
    GENERATED_BODY()
public:
    UStreetHitBlocker();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FLinearColor Color = FLinearColor::Transparent;

protected:
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const override;
    virtual FReply HandleElementMouseButtonDown(const FGeometry& Geo, const FPointerEvent& Event) override;
    virtual FReply HandleElementMouseButtonUp(const FGeometry& Geo, const FPointerEvent& Event) override;
};
