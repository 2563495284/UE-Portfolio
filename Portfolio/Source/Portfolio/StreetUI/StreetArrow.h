#pragma once
#include "CoreMinimal.h"
#include "StreetElement.h"
#include "StreetArrow.generated.h"

/** Single chevron arrow component. */
UCLASS()
class UStreetArrow : public UStreetElement
{
    GENERATED_BODY()
public:
    UStreetArrow();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FLinearColor Color;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    bool bLeft = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    float Size = 20.f;
protected:
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const override;
};
