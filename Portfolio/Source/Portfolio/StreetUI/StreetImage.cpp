#include "StreetImage.h"
#include "StreetDraw.h"
#include "Engine/Texture2D.h"

UStreetImage::UStreetImage()
{
    Tint = FLinearColor::White;
    UVMin = FVector2D(0, 0);
    UVMax = FVector2D(1, 1);
    TileSize = FVector2D(0, 0);
}

int32 UStreetImage::PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
    int32 Layer, const FWidgetStyle&) const
{
    if (!Texture) return Layer;

    const FVector2f LocalSize = FVector2f(Geo.GetLocalSize());
    const FBox2f UV{FVector2f(UVMin), FVector2f(UVMax)};
    if (TileSize.X > 0 && TileSize.Y > 0)
    {
        for (float Y = 0; Y < LocalSize.Y; Y += TileSize.Y)
        {
            for (float X = 0; X < LocalSize.X; X += TileSize.X)
            {
                StreetDraw::Image(Out, Layer, Geo, Texture, FVector2f(X, Y),
                    FVector2f(TileSize), Tint, UV, Skew);
            }
        }
    }
    else
    {
        StreetDraw::Image(Out, Layer, Geo, Texture, FVector2f(0, 0), LocalSize, Tint, UV, Skew);
    }
    return Layer;
}
