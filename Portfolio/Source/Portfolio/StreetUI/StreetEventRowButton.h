#pragma once
#include "CoreMinimal.h"
#include "StreetButton.h"
#include "StreetEventRowButton.generated.h"

class UStreetEventRow;

/** Runtime-created event list row: a single UButton whose content is the row visual. */
UCLASS()
class UStreetEventRowButton : public UStreetButton
{
    GENERATED_BODY()
public:
    void InitializeRow();
    void SetRow(int32 Number, const FString& Title, const FString& Tag, bool bActive, bool bHovered);

private:
    UPROPERTY(Transient)
    TObjectPtr<UStreetEventRow> RowVisual;
};
