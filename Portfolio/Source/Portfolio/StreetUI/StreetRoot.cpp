#include "StreetRoot.h"
#include "StreetConfirm.h"
#include "StreetModel.h"
#include "StreetPage.h"
#include "StreetToast.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void UStreetRoot::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!Model)
    {
        Model = NewObject<UStreetModel>(this);
        Model->Initialize();
    }

    auto PrepareStack = [this](UCommonActivatableWidgetStack* Stack, const TCHAR* Name)
    {
        if (!Stack)
        {
            UE_LOG(LogTemp, Error, TEXT("StreetUI: WBP_StreetRoot is missing its '%s' layer"), Name);
            return;
        }
        Stack->SetTransitionDuration(0.f);
        Stack->OnDisplayedWidgetChanged().AddUObject(this, &UStreetRoot::HandleDisplayedWidgetChanged);
    };
    PrepareStack(HudStack, TEXT("HudStack"));
    PrepareStack(PageStack, TEXT("PageStack"));
    PrepareStack(ModalStack, TEXT("ModalStack"));
    if (OverlayRoot) OverlayRoot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UStreetRoot::NativeConstruct()
{
    Super::NativeConstruct();
    if (HudStack && HudStack->GetNumWidgets() == 0) Push(EStreetScreen::District);
}

void UStreetRoot::NativeDestruct()
{
    if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(ToastTimer);
    Super::NativeDestruct();
}

UStreetPage* UStreetRoot::Top() const
{
    if (ModalStack)
        if (auto* Active = Cast<UStreetPage>(ModalStack->GetActiveWidget())) return Active;
    if (PageStack)
        if (auto* Active = Cast<UStreetPage>(PageStack->GetActiveWidget())) return Active;
    if (HudStack)
        return Cast<UStreetPage>(HudStack->GetActiveWidget());
    return nullptr;
}

UClass* UStreetRoot::ResolvePageClass(EStreetScreen Screen) const
{
    UClass* Type = nullptr;
    const TCHAR* Path = nullptr;
    switch (Screen)
    {
    case EStreetScreen::District:
        Type = DistrictClass.Get();
        Path = TEXT("/Game/StreetUI/WBP_StreetDistrict.WBP_StreetDistrict_C");
        break;
    case EStreetScreen::Menu:
        Type = MenuClass.Get();
        Path = TEXT("/Game/StreetUI/WBP_StreetMenu.WBP_StreetMenu_C");
        break;
    case EStreetScreen::Events:
        Type = EventsClass.Get();
        Path = TEXT("/Game/StreetUI/WBP_StreetEvents.WBP_StreetEvents_C");
        break;
    case EStreetScreen::Settings:
        Type = SettingsClass.Get();
        Path = TEXT("/Game/StreetUI/WBP_StreetSettings.WBP_StreetSettings_C");
        break;
    case EStreetScreen::Confirm:
        Type = ConfirmClass.Get();
        Path = TEXT("/Game/StreetUI/WBP_StreetConfirm.WBP_StreetConfirm_C");
        break;
    }
    if (Type) return Type;
    return Path ? LoadClass<UStreetPage>(nullptr, Path) : nullptr;
}

void UStreetRoot::Push(EStreetScreen Screen)
{
    if (Screen == EStreetScreen::Confirm || Screen == EStreetScreen::District)
    {
        if (Screen == EStreetScreen::District && HudStack && HudStack->GetNumWidgets() == 0)
        {
            if (UClass* Type = ResolvePageClass(Screen))
                HudStack->AddWidget<UStreetPage>(Type, [this](UStreetPage& Page) { Page.Root = this; });
        }
        return;
    }

    if (!PageStack) return;
    if (auto* Active = Cast<UStreetPage>(PageStack->GetActiveWidget()); Active && Active->Screen == Screen) return;

    UClass* Type = ResolvePageClass(Screen);
    if (!Type)
    {
        UE_LOG(LogTemp, Error, TEXT("StreetUI: missing page Widget Blueprint for screen %d"), int32(Screen));
        return;
    }
    PageStack->AddWidget<UStreetPage>(Type, [this](UStreetPage& Page) { Page.Root = this; });
}

UStreetPage* UStreetRoot::PushModal(TSubclassOf<UStreetPage> PageClass)
{
    if (!ModalStack || !PageClass) return nullptr;
    return ModalStack->AddWidget<UStreetPage>(PageClass, [this](UStreetPage& Page) { Page.Root = this; });
}

void UStreetRoot::Confirm(const FString& Title, const FString& Message, TFunction<void()> OnConfirm)
{
    if (!ModalStack || !ConfirmClass)
    {
        UE_LOG(LogTemp, Error, TEXT("StreetUI: confirm modal class is not configured"));
        if (OnConfirm) OnConfirm();
        return;
    }
    if (ModalStack->GetActiveWidget()) return;

    ModalStack->AddWidget<UStreetPage>(ConfirmClass,
        [this, &Title, &Message, &OnConfirm](UStreetPage& Page)
        {
            Page.Root = this;
            if (UStreetConfirm* ConfirmPage = Cast<UStreetConfirm>(&Page))
                ConfirmPage->Configure(Title, Message, MoveTemp(OnConfirm));
        });
}

void UStreetRoot::ShowToast(const FString& Message, float Seconds)
{
    UWorld* World = GetWorld();
    if (!OverlayRoot || !World) return;

    if (!Toast || !IsValid(Toast))
    {
        Toast = NewObject<UStreetToast>(this);
        UCanvasPanelSlot* ToastSlot = OverlayRoot->AddChildToCanvas(Toast);
        ToastSlot->SetPosition(FVector2D(610, 176));
        ToastSlot->SetSize(FVector2D(700, 64));
        ToastSlot->SetZOrder(100);
    }
    Toast->SetMessage(Message);
    Toast->SetVisibility(ESlateVisibility::HitTestInvisible);

    World->GetTimerManager().ClearTimer(ToastTimer);
    if (Seconds > 0.f)
        World->GetTimerManager().SetTimer(ToastTimer, FTimerDelegate::CreateUObject(this, &UStreetRoot::HideToast),
            Seconds, false);
}

void UStreetRoot::HideToast()
{
    if (Toast && IsValid(Toast)) Toast->SetVisibility(ESlateVisibility::Collapsed);
}

void UStreetRoot::FocusTop()
{
    if (UStreetPage* Page = Top())
        if (Page->IsActivated()) Page->SetUserFocus(GetOwningPlayer());
}

void UStreetRoot::HandleDisplayedWidgetChanged(UCommonActivatableWidget*)
{
    FocusTop();
}
