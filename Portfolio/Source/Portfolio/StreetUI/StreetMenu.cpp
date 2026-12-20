#include "StreetMenu.h"
#include "StreetArrow.h"
#include "StreetButton.h"
#include "StreetDraw.h"
#include "StreetImage.h"
#include "StreetLabel.h"
#include "StreetLayout.h"
#include "StreetPanel.h"
#include "Components/CanvasPanel.h"

UStreetMenu::UStreetMenu()
{
    Screen = EStreetScreen::Menu;
}

void UStreetMenu::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    BindButton(BackButton);
    BindButton(ForwardButton);
    BindButton(ShortcutButton);
    BindButton(PromptButton);
    BindButton(SettingsButton);
}

void UStreetMenu::ApplyVisualState()
{
    if (AgentPortrait)
        AgentPortrait->SetRenderTranslation(FVector2D(-(1.f - Ease) * 70.f, 0.f));

    const float Shift = (1.f - Ease) * 46.f;
    if (QuickAccessRoot)
        QuickAccessRoot->SetRenderTranslation(FVector2D(Shift, 0.f));

    const bool Hot = Hovered == FStreetLayout::Forward;
    if (EventCardOuter)
    {
        EventCardOuter->Color = Hot ? StreetDraw::RGB(0xf7f7f6) : StreetDraw::RGB(0xd8ff00);
        EventCardOuter->RefreshElement();
    }
    if (EventCardInner)
    {
        EventCardInner->Color = Hot ? StreetDraw::RGB(0xf2ff65) : StreetDraw::RGB(0xd8ff00);
        EventCardInner->RefreshElement();
    }
    if (GiftCutV)
    {
        GiftCutV->Color = Hot ? StreetDraw::RGB(0xf2ff65) : StreetDraw::RGB(0xd8ff00);
        GiftCutV->RefreshElement();
    }
    if (GiftCutH)
    {
        GiftCutH->Color = Hot ? StreetDraw::RGB(0xf2ff65) : StreetDraw::RGB(0xd8ff00);
        GiftCutH->RefreshElement();
    }

    const bool HotBack = Hovered == FStreetLayout::Back;
    if (HeaderBackPanel)
    {
        HeaderBackPanel->Color = HotBack ? StreetDraw::RGB(0xd8ff00) : StreetDraw::RGB(0x202124);
        HeaderBackPanel->RefreshElement();
    }
    if (HeaderBackArrow)
    {
        HeaderBackArrow->Color = HotBack ? StreetDraw::RGB(0x09090b) : StreetDraw::RGB(0xf7f7f6);
        HeaderBackArrow->RefreshElement();
    }
    if (BackKeyLabel) BackKeyLabel->SetLabel(bGamepad ? TEXT("B") : TEXT("Esc"));
    if (EnterKeyLabel) EnterKeyLabel->SetLabel(bGamepad ? TEXT("A") : TEXT("Enter"));

    const bool HotSettings = Hovered == FStreetLayout::Settings;
    if (EntryCard2_Border)
    {
        EntryCard2_Border->Color = HotSettings ? StreetDraw::RGB(0xf7f7f6) : StreetDraw::RGB(0x09090b);
        EntryCard2_Border->RefreshElement();
    }
    if (EntryCard2_Fill)
    {
        EntryCard2_Fill->Color = HotSettings ? StreetDraw::RGB(0x3a3c40) : StreetDraw::RGB(0x292a2c);
        EntryCard2_Fill->RefreshElement();
    }
    if (EntryLabel2)
    {
        EntryLabel2->Color = HotSettings ? StreetDraw::RGB(0xf7f7f6) : StreetDraw::RGB(0xb2b3b6);
        EntryLabel2->RefreshElement();
    }
}
