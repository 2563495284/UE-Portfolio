#include "StreetSettings.h"
#include "StreetArrow.h"
#include "StreetButton.h"
#include "StreetDraw.h"
#include "StreetLabel.h"
#include "StreetLayout.h"
#include "StreetModel.h"
#include "StreetPanel.h"
#include "StreetRoot.h"
#include "StreetSettingRow.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

UStreetSettings::UStreetSettings()
{
    Screen = EStreetScreen::Settings;
}

void UStreetSettings::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    BindButton(BackButton);
}

void UStreetSettings::OnScreenActivated()
{
    SelectedRow = 0;
    RebuildRows();
    RefreshRows();
}

void UStreetSettings::RebuildRows()
{
    if (!SettingList || !Root || !Root->Model) return;
    const int32 Count = Root->Model->Settings.Num();
    if (Rows.Num() == Count && Count > 0) return;

    SettingList->ClearChildren();
    Rows.Reset();

    for (int32 i = 0; i < Count; ++i)
    {
        UStreetSettingRow* Row = NewObject<UStreetSettingRow>(SettingList);
        Row->InitializeRow();
        Row->Command = i;
        Row->Bind(this);

        USizeBox* Box = NewObject<USizeBox>(SettingList);
        Box->SetWidthOverride(1320.f);
        Box->SetHeightOverride(76.f);
        Box->AddChild(Row);
        if (UVerticalBoxSlot* BoxSlot = SettingList->AddChildToVerticalBox(Box))
            BoxSlot->SetPadding(FMargin(0, 0, 0, 8));
        Rows.Add(Row);
    }
}

void UStreetSettings::RefreshRows()
{
    if (!Root || !Root->Model) return;
    const UStreetModel& Model = *Root->Model;
    for (int32 i = 0; i < Rows.Num(); ++i)
    {
        if (!Rows[i]) continue;
        if (Model.Settings.IsValidIndex(i))
        {
            Rows[i]->SetVisibility(ESlateVisibility::Visible);
            Rows[i]->SetSetting(Model.Settings[i], i == SelectedRow, Hovered == i);
        }
        else
        {
            Rows[i]->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
}

void UStreetSettings::ApplyVisualState()
{
    if (!Root || !Root->Model) return;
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
    RefreshRows();
}

void UStreetSettings::Execute(int32 Action)
{
    if (!IsActivated() || !Root || Root->Top() != this || !Root->Model) return;
    if (Action == FStreetLayout::Back)
    {
        DeactivateWidget();
        return;
    }
    if (Action >= 0 && Action < Root->Model->Settings.Num())
    {
        SelectedRow = Action;
        ActivateRow(Action);
    }
}

void UStreetSettings::Step(int32 Direction)
{
    if (!Root || !Root->Model || Root->Model->Settings.IsEmpty()) return;
    const int32 Count = Root->Model->Settings.Num();
    SelectedRow = (SelectedRow + Direction + Count) % Count;
    Hovered = INDEX_NONE;
    Refresh();
}

bool UStreetSettings::Adjust(int32 Direction)
{
    if (!Root || !Root->Model || !Root->Model->Settings.IsValidIndex(SelectedRow)) return false;
    const FStreetSetting& Setting = Root->Model->Settings[SelectedRow];
    if (Setting.Kind == EStreetSettingKind::Action) return true;

    if (Root->Model->CycleSetting(SelectedRow, Direction))
    {
        Refresh();
        Root->ShowToast(FString::Printf(TEXT("%s：%s"), *Setting.Label, *Root->Model->Settings[SelectedRow].Value));
    }
    return true;
}

bool UStreetSettings::Submit()
{
    if (Root && Root->Model && Root->Model->Settings.IsValidIndex(SelectedRow))
        ActivateRow(SelectedRow);
    return true;
}

void UStreetSettings::ActivateRow(int32 Index)
{
    if (!Root || !Root->Model || !Root->Model->Settings.IsValidIndex(Index)) return;
    UStreetModel* Model = Root->Model;
    const FStreetSetting& Setting = Model->Settings[Index];

    if (Setting.Kind == EStreetSettingKind::Action)
    {
        TWeakObjectPtr<UStreetSettings> WeakThis(this);
        Root->Confirm(TEXT("恢复默认设置"), TEXT("将画质、音频、语言与输入选项恢复为初始值。"),
            [WeakThis]()
            {
                if (!WeakThis.IsValid()) return;
                UStreetRoot* Root = WeakThis->Root;
                if (!Root || !Root->Model) return;
                Root->Model->ResetSettings();
                WeakThis->SelectedRow = 0;
                WeakThis->Refresh();
                Root->ShowToast(TEXT("已恢复默认设置"));
            });
        return;
    }

    if (Model->CycleSetting(Index, 1))
    {
        Refresh();
        Root->ShowToast(FString::Printf(TEXT("%s：%s"), *Setting.Label, *Model->Settings[Index].Value));
    }
}
