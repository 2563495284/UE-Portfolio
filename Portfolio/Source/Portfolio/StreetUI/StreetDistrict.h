#pragma once
#include "CoreMinimal.h"
#include "StreetPage.h"
#include "StreetDistrict.generated.h"

class UStreetButton;
class UStreetImage;
class UStreetLabel;
class UStreetPanel;

UCLASS()
class UStreetDistrict : public UStreetPage
{
    GENERATED_BODY()
public:
    UStreetDistrict();
protected:
    virtual void NativeOnInitialized() override;
    virtual void ApplyVisualState() override;
private:
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetImage> Background;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> MenuButtonInner;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetImage> MenuButtonIcon;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> MenuKeyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> PanThumb;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> MoveKeyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> MainMenuKeyLabel;

    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> MenuButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> ShortcutButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> PromptButton;
};
