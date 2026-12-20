#pragma once
#include "CoreMinimal.h"
#include "StreetElement.h"
#include "StreetStepDots.generated.h"

/** Page indicator dots under the event list. */
UCLASS()
class UStreetStepDots : public UStreetElement
{
    GENERATED_BODY()
public:
    UStreetStepDots();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    int32 Count = 5;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    int32 Active = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FLinearColor ActiveColor;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FLinearColor InactiveColor;
protected:
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const override;
};
