#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "StreetUIWidgetsCommandlet.generated.h"

/** Generates the UMG Widget Blueprint assets (and font assets) used by StreetUI. */
UCLASS()
class UStreetUIWidgetsCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UStreetUIWidgetsCommandlet();
    virtual int32 Main(const FString& Params) override;
};
