#pragma once
#include "CoreMinimal.h"
#include "StreetElement.h"
#include "StreetPanel.generated.h"

/** Rounded/skewed solid box placed in Widget Blueprints. */
UCLASS()
class UStreetPanel : public UStreetElement
{
    GENERATED_BODY()
public:
    UStreetPanel();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FLinearColor Color;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    float Radius = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    float Skew = 0.f;
protected:
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const override;
};
