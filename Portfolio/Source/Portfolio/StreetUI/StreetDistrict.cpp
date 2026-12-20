#include "StreetDistrict.h"
#include "StreetButton.h"
#include "StreetDraw.h"
#include "StreetImage.h"
#include "StreetLabel.h"
#include "StreetLayout.h"
#include "StreetModel.h"
#include "StreetPanel.h"
#include "StreetRoot.h"

UStreetDistrict::UStreetDistrict()
{
    Screen = EStreetScreen::District;
}

void UStreetDistrict::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    BindButton(MenuButton);
    BindButton(ShortcutButton);
    BindButton(PromptButton);
}

void UStreetDistrict::ApplyVisualState()
{
    if (!Root || !Root->Model) return;
    const UStreetModel& VM = *Root->Model;

    if (Background)
    {
        const float U = .5f + VM.Pan * .091f;
        Background->UVMin = FVector2D(U - .3965f, 0);
        Background->UVMax = FVector2D(U + .3965f, 1);
        Background->RefreshElement();
    }

    const bool Hot = Hovered == FStreetLayout::Forward;
    if (MenuButtonInner)
    {
        MenuButtonInner->Color = Hot ? StreetDraw::RGB(0xd8ff00) : StreetDraw::RGB(0x202124);
        MenuButtonInner->RefreshElement();
    }
    if (MenuButtonIcon)
    {
        MenuButtonIcon->Tint = Hot ? StreetDraw::RGB(0x09090b) : StreetDraw::RGB(0xf7f7f6);
        MenuButtonIcon->RefreshElement();
    }
    if (MenuKeyLabel) MenuKeyLabel->SetLabel(bGamepad ? TEXT("Menu") : TEXT("Esc"));
    if (MoveKeyLabel) MoveKeyLabel->SetLabel(bGamepad ? TEXT("LS") : TEXT("A / D"));
    if (MainMenuKeyLabel) MainMenuKeyLabel->SetLabel(bGamepad ? TEXT("Menu") : TEXT("Esc"));
    if (PanThumb)
        PanThumb->SetRenderTranslation(FVector2D(((VM.Pan + 1.f) * .5f) * 175.f, 0.f));
}
