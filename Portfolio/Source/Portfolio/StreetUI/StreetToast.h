#pragma once
#include "CoreMinimal.h"
#include "StreetElement.h"
#include "StreetToast.generated.h"

/** Non-activating overlay message (Overlay layer). */
UCLASS()
class UStreetToast : public UStreetElement
{
    GENERATED_BODY()
public:
    void SetMessage(const FString& InMessage);

protected:
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const override;

private:
    FString Message;
};
