#include "StreetButton.h"
#include "StreetPage.h"

UStreetButton::UStreetButton()
{
    InitIsFocusable(false);
    SetVisibility(ESlateVisibility::Visible);
    FSlateBrush Empty;
    Empty.DrawAs = ESlateBrushDrawType::NoDrawType;
    SetStyle(FButtonStyle().SetNormal(Empty).SetHovered(Empty).SetPressed(Empty).SetDisabled(Empty));
}

void UStreetButton::Bind(UStreetPage* Page)
{
    if (bBound || !Page) return;
    bBound = true;
    OwnerPage = Page;
    OnClicked.AddDynamic(this,&UStreetButton::Click);
    OnHovered.AddDynamic(this,&UStreetButton::Enter);
    OnUnhovered.AddDynamic(this,&UStreetButton::Leave);
}

void UStreetButton::Click() { if (OwnerPage.IsValid()) OwnerPage->Execute(Command); }
void UStreetButton::Enter() { if (OwnerPage.IsValid()) OwnerPage->Hover(Command); }
void UStreetButton::Leave()
{
    if (OwnerPage.IsValid() && OwnerPage->Hovered == Command) OwnerPage->Hover(INDEX_NONE);
}
