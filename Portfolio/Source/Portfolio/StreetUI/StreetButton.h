#pragma once
#include "CoreMinimal.h"
#include "Components/Button.h"
#include "StreetButton.generated.h"

class UStreetPage;

/**
 * Self-contained composite button. UButton owns hit-testing; its content slot
 * owns the visible panels, icons, text, key hints and focus decoration.
 */
UCLASS()
class UStreetButton : public UButton
{
    GENERATED_BODY()
public:
    UStreetButton();
    void Bind(UStreetPage* Page);

    /** Action dispatched when clicked. Authored per button in the Widget Blueprint. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    int32 Command = 0;

private:
    UFUNCTION() void Click();
    UFUNCTION() void Enter();
    UFUNCTION() void Leave();

    TWeakObjectPtr<UStreetPage> OwnerPage;
    bool bBound = false;
};
