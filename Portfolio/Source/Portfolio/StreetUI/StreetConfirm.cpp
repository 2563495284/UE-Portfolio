#include "StreetConfirm.h"
#include "StreetButton.h"
#include "StreetLabel.h"
#include "StreetLayout.h"
#include "StreetPanel.h"
#include "StreetRoot.h"
#include "StreetDraw.h"

UStreetConfirm::UStreetConfirm()
{
    Screen = EStreetScreen::Confirm;
}

void UStreetConfirm::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    BindButton(YesButton);
    BindButton(NoButton);
}

void UStreetConfirm::Configure(const FString& InTitle, const FString& InMessage, TFunction<void()> InOnConfirm)
{
    Title = InTitle;
    Message = InMessage;
    OnConfirm = MoveTemp(InOnConfirm);
    Refresh();
}

void UStreetConfirm::OnScreenActivated()
{
    Selected = 0;
    Hovered = INDEX_NONE;
}

void UStreetConfirm::ApplyVisualState()
{
    if (TitleText) TitleText->SetLabel(Title);
    if (MessageText) MessageText->SetLabel(Message);
    if (YesKeyLabel) YesKeyLabel->SetLabel(bGamepad ? TEXT("A") : TEXT("Enter"));
    if (NoKeyLabel) NoKeyLabel->SetLabel(bGamepad ? TEXT("B") : TEXT("Esc"));

    const bool bYesHot = Selected == 0 || Hovered == FStreetLayout::Yes;
    const bool bNoHot = Selected == 1 || Hovered == FStreetLayout::No;
    const FLinearColor Lime = StreetDraw::RGB(0xd8ff00);
    const FLinearColor Ink = StreetDraw::RGB(0x09090b);
    const FLinearColor White = StreetDraw::RGB(0xf7f7f6);
    const FLinearColor Dark = StreetDraw::RGB(0x202124);

    if (YesBg) { YesBg->Color = bYesHot ? Lime : Dark; YesBg->RefreshElement(); }
    if (YesLabel) { YesLabel->Color = bYesHot ? Ink : White; YesLabel->RefreshElement(); }
    if (NoBg) { NoBg->Color = bNoHot ? Lime : Dark; NoBg->RefreshElement(); }
    if (NoLabel) { NoLabel->Color = bNoHot ? Ink : White; NoLabel->RefreshElement(); }
}

void UStreetConfirm::Execute(int32 Action)
{
    if (!IsActivated() || !Root || Root->Top() != this) return;
    if (Action == FStreetLayout::Yes) Close(true);
    else if (Action == FStreetLayout::No || Action == FStreetLayout::Back) Close(false);
}

bool UStreetConfirm::Adjust(int32 Direction)
{
    Selected = FMath::Clamp(Selected + Direction, 0, 1);
    Hovered = INDEX_NONE;
    Refresh();
    return true;
}

bool UStreetConfirm::Submit()
{
    Execute(Selected == 0 ? FStreetLayout::Yes : FStreetLayout::No);
    return true;
}

void UStreetConfirm::Close(bool bConfirmed)
{
    TFunction<void()> Callback = MoveTemp(OnConfirm);
    OnConfirm = nullptr;
    DeactivateWidget();
    if (bConfirmed && Callback) Callback();
}
