#pragma once
#include "CoreMinimal.h"
#include "StreetElement.h"
#include "StreetImage.generated.h"

class UTexture2D;

/** Texture/atlas-image component with UV crop, tint, skew and optional tiling. */
UCLASS()
class UStreetImage : public UStreetElement
{
    GENERATED_BODY()
public:
    UStreetImage();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    TObjectPtr<UTexture2D> Texture;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FLinearColor Tint;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FVector2D UVMin;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FVector2D UVMax;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    float Skew = 0.f;
    /** When both axes are non-zero the texture repeats at this design-space tile size. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Street")
    FVector2D TileSize;
protected:
    virtual int32 PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
        int32 Layer, const FWidgetStyle& Style) const override;
};
