#pragma once
#include "CoreMinimal.h"
#include "StreetPage.h"
#include "StreetEvents.generated.h"

class UStreetArrow;
class UStreetButton;
class UStreetEventRowButton;
class UStreetImage;
class UStreetLabel;
class UStreetPanel;
class UStreetStepDots;
class UTextBlock;
class UVerticalBox;

UCLASS()
class UStreetEvents : public UStreetPage
{
    GENERATED_BODY()
public:
    UStreetEvents();
protected:
    virtual void NativeOnInitialized() override;
    virtual void OnScreenActivated() override;
    virtual void OnScreenDeactivated() override;
    virtual void ApplyVisualState() override;
private:
    void UpdateDescription();
    void RebuildRows();

    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> HeaderBackPanel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetArrow> HeaderBackArrow;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> BackKeyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> FooterBackKeyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> MoveKeyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> CounterLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> TotalLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> EmptyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetImage> Poster;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> PosterEmptyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> PosterTitle;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> EventDate;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetStepDots> StepDots;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> Description;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UVerticalBox> EventList;

    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> BackButton;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> PromptButton;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStreetEventRowButton>> RowButtons;
};
