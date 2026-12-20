#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "StreetTypes.h"
#include "StreetRoot.generated.h"

class UCanvasPanel;
class UCommonActivatableWidget;
class UCommonActivatableWidgetStack;
class UStreetModel;
class UStreetPage;
class UStreetToast;

/**
 * Viewport layer host (authored as WBP_StreetRoot and owned by UStreetUIManager).
 * HUD, Page, Modal and Overlay are independent layers so lower UI stays alive
 * while input is routed to the topmost one.
 */
UCLASS()
class UStreetRoot : public UUserWidget
{
    GENERATED_BODY()
public:
    UStreetPage* Top() const;
    void Push(EStreetScreen Screen);
    UStreetPage* PushModal(TSubclassOf<UStreetPage> PageClass);
    void Confirm(const FString& Title, const FString& Message, TFunction<void()> OnConfirm);
    void ShowToast(const FString& Message, float Seconds = 1.8f);
    void FocusTop();

    UPROPERTY(Transient)
    TObjectPtr<UStreetModel> Model;

    /** Page Widget Blueprints pushed into their layers (authored on WBP_StreetRoot). */
    UPROPERTY(EditDefaultsOnly, Category="Street")
    TSubclassOf<UStreetPage> DistrictClass;
    UPROPERTY(EditDefaultsOnly, Category="Street")
    TSubclassOf<UStreetPage> MenuClass;
    UPROPERTY(EditDefaultsOnly, Category="Street")
    TSubclassOf<UStreetPage> EventsClass;
    UPROPERTY(EditDefaultsOnly, Category="Street")
    TSubclassOf<UStreetPage> SettingsClass;
    UPROPERTY(EditDefaultsOnly, Category="Street")
    TSubclassOf<UStreetPage> ConfirmClass;

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

private:
    UClass* ResolvePageClass(EStreetScreen Screen) const;
    void HandleDisplayedWidgetChanged(UCommonActivatableWidget* Widget);
    void HideToast();

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UCommonActivatableWidgetStack> HudStack;
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UCommonActivatableWidgetStack> PageStack;
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UCommonActivatableWidgetStack> ModalStack;
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UCanvasPanel> OverlayRoot;

    UPROPERTY(Transient)
    TObjectPtr<UStreetToast> Toast;

    FTimerHandle ToastTimer;
};
