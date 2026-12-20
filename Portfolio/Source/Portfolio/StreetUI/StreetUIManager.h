#pragma once
#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "StreetUIManager.generated.h"

class APlayerController;
class UStreetRoot;

/** Owns the viewport layer host for one local player, independent of any map or PlayerController lifetime. */
UCLASS()
class UStreetUIManager : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;

    UStreetRoot* EnsureRoot(APlayerController* PC);
    UStreetRoot* GetRoot() const { return Root; }
    void ShutdownRoot();

private:
    UClass* ResolveRootClass();

    UPROPERTY(Transient)
    TObjectPtr<UStreetRoot> Root;

    TWeakObjectPtr<APlayerController> OwningController;
    TSubclassOf<UStreetRoot> RootClass;
};
