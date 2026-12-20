#pragma once
#include "CoreMinimal.h"
#include "StreetPage.h"
#include "StreetSettings.generated.h"

class UStreetArrow;
class UStreetButton;
class UStreetLabel;
class UStreetPanel;
class UStreetSettingRow;
class UVerticalBox;

/** Data-driven settings page: rows are built at runtime from UStreetModel::Settings. */
UCLASS()
class UStreetSettings : public UStreetPage
{
    GENERATED_BODY()
public:
    UStreetSettings();
    virtual void Execute(int32 Action) override;

protected:
    virtual void NativeOnInitialized() override;
    virtual void OnScreenActivated() override;
    virtual void ApplyVisualState() override;
    virtual void Step(int32 Direction) override;
    virtual bool Adjust(int32 Direction) override;
    virtual bool Submit() override;

private:
    void RebuildRows();
    void RefreshRows();
    void ActivateRow(int32 Index);

    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UVerticalBox> SettingList;

    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetPanel> HeaderBackPanel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetArrow> HeaderBackArrow;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetLabel> BackKeyLabel;
    UPROPERTY(meta=(BindWidget)) TObjectPtr<UStreetButton> BackButton;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStreetSettingRow>> Rows;

    int32 SelectedRow = 0;
};
