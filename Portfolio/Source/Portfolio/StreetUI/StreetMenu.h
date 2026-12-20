#pragma once
#include "CoreMinimal.h"
#include "StreetPage.h"
#include "StreetMenu.generated.h"

class UCanvasPanel;
class UStreetArrow;
class UStreetButton;
class UStreetImage;
class UStreetLabel;
class UStreetPanel;

UCLASS()
class UStreetMenu : public UStreetPage
{
    GENERATED_BODY()
public:
    UStreetMenu();
protected:
    virtual void NativeOnInitialized() override;
    virtual void ApplyVisualState() override;
private:
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetImage> AgentPortrait;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UCanvasPanel> QuickAccessRoot;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> HeaderBackPanel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetArrow> HeaderBackArrow;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> BackKeyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> EventCardOuter;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> EventCardInner;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> GiftCutV;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> GiftCutH;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> EnterKeyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> EntryCard2_Border;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> EntryCard2_Fill;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> EntryLabel2;

    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> BackButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> ForwardButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> ShortcutButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> PromptButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> SettingsButton;
};
