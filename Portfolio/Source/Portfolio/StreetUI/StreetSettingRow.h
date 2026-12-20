#pragma once
#include "CoreMinimal.h"
#include "StreetButton.h"
#include "StreetElement.h"
#include "StreetTypes.h"
#include "StreetSettingRow.generated.h"

/** Slate-painted content of one settings row; lives inside UStreetSettingRow's content slot. */
UCLASS()
class UStreetSettingRowVisual : public UStreetElement
{
    GENERATED_BODY()
public:
    void SetData(const FStreetSetting& InSetting, bool bInSelected, bool bInHovered);

protected:
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const override;

private:
    FStreetSetting Setting;
    bool bSelected = false;
    bool bHovered = false;
};

/** Runtime-created settings row; visual and interaction live in the same UButton subtree. */
UCLASS()
class UStreetSettingRow : public UStreetButton
{
    GENERATED_BODY()
public:
    void InitializeRow();
    void SetSetting(const FStreetSetting& InSetting, bool bSelected, bool bHovered);

private:
    UPROPERTY(Transient)
    TObjectPtr<UStreetSettingRowVisual> Visual;
};
