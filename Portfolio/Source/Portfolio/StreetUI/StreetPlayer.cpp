#include "StreetPlayer.h"
#include "StreetRoot.h"
#include "StreetPage.h"
#include "StreetModel.h"
#include "StreetReview.h"
#include "StreetUIManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

AStreetPlayer::AStreetPlayer()
{
}

void AStreetPlayer::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    bShowMouseCursor = true;

    UStreetUIManager* UIManager = GetLocalPlayer() ? GetLocalPlayer()->GetSubsystem<UStreetUIManager>() : nullptr;
    UStreetRoot* Root = UIManager ? UIManager->EnsureRoot(this) : nullptr;

#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("StreetReview")) && GetWorld()->WorldType==EWorldType::Game)
        StreetReview::Run(Root);
#endif

    auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
    auto* Input = Cast<UEnhancedInputComponent>(InputComponent);
    if (Sub && Input)
    {
        StreetContext = NewObject<UInputMappingContext>(this);
        auto* Axis = NewObject<UInputAction>(StreetContext);
        Axis->ValueType = EInputActionValueType::Axis1D;
        StreetContext->MapKey(Axis,EKeys::D);
        StreetContext->MapKey(Axis,EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(StreetContext));
        StreetContext->MapKey(Axis,EKeys::Gamepad_LeftX);
        Input->BindAction(Axis,ETriggerEvent::Triggered,this,&AStreetPlayer::Pan);
        Sub->AddMappingContext(StreetContext,0);
    }
}

void AStreetPlayer::Pan(const FInputActionValue& Value)
{
    UStreetUIManager* UIManager = GetLocalPlayer() ? GetLocalPlayer()->GetSubsystem<UStreetUIManager>() : nullptr;
    UStreetRoot* Root = UIManager ? UIManager->GetRoot() : nullptr;
    if (!Root || !Root->Top() || Root->Top()->Screen != EStreetScreen::District) return;
    float& Offset = Root->Model->Pan;
    const float Prev = Offset;
    Offset = FMath::Clamp(Prev + Value.Get<float>() * GetWorld()->GetDeltaSeconds(),-1.f,1.f);
    if (Offset != Prev) Root->Top()->Refresh();
}

void AStreetPlayer::EndPlay(const EEndPlayReason::Type Reason)
{
    if (StreetContext)
        if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
            Sub->RemoveMappingContext(StreetContext);
    if (auto* UIManager = GetLocalPlayer() ? GetLocalPlayer()->GetSubsystem<UStreetUIManager>() : nullptr)
        UIManager->ShutdownRoot();
    Super::EndPlay(Reason);
}
