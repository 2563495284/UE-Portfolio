#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "StreetPlayer.generated.h"

class UInputMappingContext;

UCLASS()
class AStreetPlayer : public APlayerController
{
    GENERATED_BODY()
public:
    AStreetPlayer();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void Pan(const struct FInputActionValue& Value);

    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> StreetContext;
};
