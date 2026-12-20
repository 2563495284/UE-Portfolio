#include "StreetUIManager.h"
#include "StreetRoot.h"
#include "GameFramework/PlayerController.h"

void UStreetUIManager::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    RootClass = nullptr;
}

void UStreetUIManager::Deinitialize()
{
    ShutdownRoot();
    Super::Deinitialize();
}

void UStreetUIManager::PlayerControllerChanged(APlayerController* NewPlayerController)
{
    if (NewPlayerController && NewPlayerController->IsLocalController())
        EnsureRoot(NewPlayerController);
    else if (!NewPlayerController)
        ShutdownRoot();
    Super::PlayerControllerChanged(NewPlayerController);
}

UClass* UStreetUIManager::ResolveRootClass()
{
    if (!RootClass)
    {
        RootClass = LoadClass<UStreetRoot>(nullptr,
            TEXT("/Game/StreetUI/WBP_StreetRoot.WBP_StreetRoot_C"));
        if (!RootClass)
            UE_LOG(LogTemp, Error, TEXT("StreetUI: missing root Widget Blueprint /Game/StreetUI/WBP_StreetRoot"));
    }
    return RootClass.Get();
}

UStreetRoot* UStreetUIManager::EnsureRoot(APlayerController* PC)
{
    if (Root && IsValid(Root)) return Root;
    if (!PC) return nullptr;

    UClass* Class = ResolveRootClass();
    if (!Class) return nullptr;

    OwningController = PC;
    Root = CreateWidget<UStreetRoot>(PC, Class);
    if (Root)
    {
        Root->AddToViewport(10);
        PC->bShowMouseCursor = true;
    }
    return Root;
}

void UStreetUIManager::ShutdownRoot()
{
    if (Root && IsValid(Root)) Root->RemoveFromParent();
    Root = nullptr;
    OwningController.Reset();
}
