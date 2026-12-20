#pragma once
#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Input/Reply.h"
#include "StreetElement.generated.h"

class SStreetElement;
class FSlateWindowElementList;
class FWidgetStyle;
struct FGeometry;
struct FPointerEvent;

/** Base for reusable Slate-painted components that are placed inside Widget Blueprints. */
UCLASS(Abstract)
class UStreetElement : public UWidget
{
    GENERATED_BODY()
public:
    UStreetElement();
    void RefreshElement();

    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void ReleaseSlateResources(bool bReleaseChildren) override;
    virtual void SynchronizeProperties() override;

protected:
    friend class SStreetElement;
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const;
    virtual FReply HandleElementMouseButtonDown(const FGeometry& Geo, const FPointerEvent& Event);
    virtual FReply HandleElementMouseButtonUp(const FGeometry& Geo, const FPointerEvent& Event);

private:
    TSharedPtr<SStreetElement> View;
};
