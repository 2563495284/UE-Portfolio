#pragma once
#include "CoreMinimal.h"
#include "StreetElement.h"
#include "StreetGradient.generated.h"

/** Linear two-color gradient component used for top/bottom fades. */
UCLASS()
class UStreetGradient : public UStreetElement
{
    GENERATED_BODY()
public:
    UStreetGradient();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FLinearColor ColorA;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FLinearColor ColorB;
protected:
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const override;
};
