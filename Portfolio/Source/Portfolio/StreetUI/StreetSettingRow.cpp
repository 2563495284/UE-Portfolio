#include "StreetSettingRow.h"
#include "StreetDraw.h"
#include "StreetElement.h"
#include "Components/ButtonSlot.h"

void UStreetSettingRowVisual::SetData(const FStreetSetting& InSetting, bool bInSelected, bool bInHovered)
{
    Setting = InSetting;
    bSelected = bInSelected;
    bHovered = bInHovered;
    RefreshElement();
}

int32 UStreetSettingRowVisual::PaintElement(const FGeometry& Geo, FSlateWindowElementList& Out,
    int32 Layer, const FWidgetStyle&) const
{
    const FLinearColor Black = StreetDraw::RGB(0x09090b);
    const FLinearColor White = StreetDraw::RGB(0xf7f7f6);
    const FLinearColor Gray = StreetDraw::RGB(0xb2b3b6);
    const FLinearColor Lime = StreetDraw::RGB(0xd8ff00);
    const FLinearColor Background = bSelected ? StreetDraw::RGB(0x30331f) : bHovered
        ? StreetDraw::RGB(0x24262a) : StreetDraw::RGB(0x181a1d);
    const FLinearColor Accent = bSelected ? Lime : bHovered ? White : StreetDraw::RGB(0x45474d);
    const FLinearColor TitleColor = bSelected || bHovered ? White : StreetDraw::RGB(0xdadbdd);
    const FLinearColor HintColor = bSelected ? StreetDraw::RGB(0xa8b56d) : Gray;
    const FLinearColor ValueBg = bSelected ? Lime : Black;
    const FLinearColor ValueColor = bSelected ? Black : White;
    const FLinearColor ArrowColor = bSelected ? Black : Gray;
    const bool bAction = Setting.Kind == EStreetSettingKind::Action;

    StreetDraw::Box(Out, Layer, Geo, FVector2f(0, 0), FVector2f(1320, 76), Background, 16, -.05f);
    StreetDraw::Box(Out, Layer, Geo, FVector2f(0, 8), FVector2f(6, 60), Accent, 3, -.08f);
    StreetDraw::Text(Out, Layer, Geo, Setting.Label, FVector2f(36, 8), 28, TitleColor, false, .08f);
    StreetDraw::Text(Out, Layer, Geo, Setting.Hint, FVector2f(38, 43), 17, HintColor, true, .08f);

    StreetDraw::Box(Out, Layer, Geo, FVector2f(1010, 14), FVector2f(280, 48), ValueBg, 14, -.08f);
    StreetDraw::Text(Out, Layer, Geo, Setting.Value, FVector2f(1048, 20), 25, ValueColor, false, .06f, 204);
    if (!bAction)
        StreetDraw::Arrow(Out, ++Layer, Geo, FVector2f(1034, 38), 14, ArrowColor, true);
    StreetDraw::Arrow(Out, ++Layer, Geo, FVector2f(1262, 38), 14, ArrowColor, false);
    return Layer;
}

void UStreetSettingRow::InitializeRow()
{
    if (Visual) return;
    Visual = NewObject<UStreetSettingRowVisual>(this);
    Visual->SetVisibility(ESlateVisibility::HitTestInvisible);
    SetContent(Visual);
    if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(GetContentSlot()))
    {
        ContentSlot->SetPadding(FMargin(0));
        ContentSlot->SetHorizontalAlignment(HAlign_Fill);
        ContentSlot->SetVerticalAlignment(VAlign_Fill);
    }
}

void UStreetSettingRow::SetSetting(const FStreetSetting& InSetting, bool bSelected, bool bHovered)
{
    if (!Visual) InitializeRow();
    if (Visual) Visual->SetData(InSetting, bSelected, bHovered);
}
