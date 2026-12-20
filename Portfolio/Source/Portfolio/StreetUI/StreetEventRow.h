#pragma once
#include "CoreMinimal.h"
#include "StreetElement.h"
#include "StreetEventRow.generated.h"

/** Reusable event-list row component; state is driven by UStreetEvents. */
UCLASS()
class UStreetEventRow : public UStreetElement
{
    GENERATED_BODY()
public:
    UStreetEventRow();
    void SetRow(int32 InNumber, const FString& InTitle, const FString& InTag, bool bInActive, bool bInHovered);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    int32 Number = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FString Title;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FString Tag;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    bool bActive = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    bool bHovered = false;
protected:
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const override;
};
