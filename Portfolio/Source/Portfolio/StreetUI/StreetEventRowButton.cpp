#include "StreetEventRowButton.h"
#include "StreetEventRow.h"
#include "Components/ButtonSlot.h"

void UStreetEventRowButton::InitializeRow()
{
    if (RowVisual) return;
    RowVisual = NewObject<UStreetEventRow>(this);
    RowVisual->SetVisibility(ESlateVisibility::HitTestInvisible);
    SetContent(RowVisual);
    if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(GetContentSlot()))
    {
        ContentSlot->SetPadding(FMargin(0));
        ContentSlot->SetHorizontalAlignment(HAlign_Fill);
        ContentSlot->SetVerticalAlignment(VAlign_Fill);
    }
}

void UStreetEventRowButton::SetRow(int32 Number, const FString& Title, const FString& Tag,
    bool bActive, bool bHovered)
{
    if (!RowVisual) InitializeRow();
    if (RowVisual) RowVisual->SetRow(Number, Title, Tag, bActive, bHovered);
}
