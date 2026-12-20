#pragma once
#include "CoreMinimal.h"
#include "StreetPage.h"
#include "StreetConfirm.generated.h"

class UStreetButton;
class UStreetLabel;
class UStreetPanel;

/** Modal confirmation page; lives on the Modal layer and blocks the page underneath. */
UCLASS()
class UStreetConfirm : public UStreetPage
{
    GENERATED_BODY()
public:
    UStreetConfirm();
    void Configure(const FString& InTitle, const FString& InMessage, TFunction<void()> InOnConfirm);
    virtual void Execute(int32 Action) override;

protected:
    virtual void NativeOnInitialized() override;
    virtual void OnScreenActivated() override;
    virtual void ApplyVisualState() override;
    virtual bool Adjust(int32 Direction) override;
    virtual bool Submit() override;

private:
    void Close(bool bConfirmed);

    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> TitleText;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> MessageText;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> YesButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> NoButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> YesBg;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> YesLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> YesKeyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> NoBg;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> NoLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> NoKeyLabel;

    FString Title;
    FString Message;
    TFunction<void()> OnConfirm;
    int32 Selected = 0;
};
