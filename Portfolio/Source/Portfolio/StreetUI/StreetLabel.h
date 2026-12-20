#pragma once
#include "CoreMinimal.h"
#include "StreetElement.h"
#include "StreetLabel.generated.h"

/** Skewable text component placed in Widget Blueprints. */
UCLASS()
class UStreetLabel : public UStreetElement
{
    GENERATED_BODY()
public:
    UStreetLabel();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FString Text;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    float Pixels = 32.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FLinearColor Color;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    bool bLatin = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    float Slant = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    float CenterWidth = 0.f;
    void SetLabel(const FString& InText);
protected:
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const override;
};
