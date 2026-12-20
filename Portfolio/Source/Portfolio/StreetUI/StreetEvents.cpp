#include "StreetEvents.h"
#include "StreetArrow.h"
#include "StreetButton.h"
#include "StreetDraw.h"
#include "StreetEventRow.h"
#include "StreetEventRowButton.h"
#include "StreetImage.h"
#include "StreetLabel.h"
#include "StreetLayout.h"
#include "StreetModel.h"
#include "StreetPanel.h"
#include "StreetRoot.h"
#include "StreetStepDots.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"

UStreetEvents::UStreetEvents()
{
    Screen = EStreetScreen::Events;
}

void UStreetEvents::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    BindButton(BackButton);
    BindButton(PromptButton);
}

void UStreetEvents::OnScreenActivated()
{
    if (!Root || !Root->Model) return;
    auto* VM = Root->Model.Get();
    using Fields = UStreetModel::FFieldNotificationClassDescriptor;
    for (auto Field : {Fields::SelectedId,Fields::Poster,Fields::bLoading})
    {
        VM->AddFieldValueChangedDelegate(Field,INotifyFieldValueChanged::FFieldValueChangedDelegate::CreateWeakLambda(
            this,[this](UObject*,UE::FieldNotification::FFieldId Changed){
                if (Changed == Fields::SelectedId) UpdateDescription();
                Refresh(Changed == Fields::Poster && Root && Root->Model->Poster != nullptr);
            }));
    }
    VM->OpenEvents();
    UpdateDescription();
    RebuildRows();
}

void UStreetEvents::OnScreenDeactivated()
{
    if (Root && Root->Model)
    {
        Root->Model->RemoveAllFieldValueChangedDelegates(this);
        Root->Model->CloseEvents();
    }
}

void UStreetEvents::ApplyVisualState()
{
    if (!Root || !Root->Model) return;
    const UStreetModel& VM = *Root->Model;
    const int32 Current = VM.Index();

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
    if (FooterBackKeyLabel) FooterBackKeyLabel->SetLabel(bGamepad ? TEXT("B") : TEXT("Esc"));
    if (MoveKeyLabel) MoveKeyLabel->SetLabel(bGamepad ? TEXT("LS") : TEXT("W / S"));
    if (CounterLabel) CounterLabel->SetLabel(FString::Printf(TEXT("%02d"), Current == INDEX_NONE ? 0 : Current + 1));
    if (TotalLabel) TotalLabel->SetLabel(FString::Printf(TEXT("/  %02d"), VM.Events.Num()));
    if (EmptyLabel) EmptyLabel->SetVisibility(Current == INDEX_NONE ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

    for (int32 i = 0; i < RowButtons.Num(); ++i)
    {
        UStreetEventRowButton* Row = RowButtons[i];
        if (!Row) continue;
        if (VM.Events.IsValidIndex(i))
        {
            Row->SetVisibility(ESlateVisibility::Visible);
            Row->SetRow(i + 1, VM.Events[i].Name, VM.Events[i].Tag, i == Current, Hovered == i);
        }
        else
        {
            Row->SetVisibility(ESlateVisibility::Collapsed);
        }
    }

    if (Current == INDEX_NONE) return;
    const FStreetEvent& Event = VM.Events[Current];

    if (UTexture2D* Texture = VM.Poster.Get())
    {
        const float W = 1162.f, H = 502.f;
        const float Ratio = (W / H) * float(Texture->GetSizeY()) / float(Texture->GetSizeX());
        const bool bPadded = Event.Id == TEXT("Concert") || Event.Id == TEXT("Summer") || Event.Id == TEXT("Sunset");
        const float Half = FMath::Min(bPadded ? .288f : .5f, Ratio * .5f);
        const float Center = FMath::Clamp(Event.Center, Half, 1.f - Half);
        const float V = FMath::Max(0.f, .5f - Half / Ratio);
        if (Poster)
        {
            Poster->Texture = Texture;
            Poster->UVMin = FVector2D(Center - Half, V);
            Poster->UVMax = FVector2D(Center + Half, 1.f - V);
            Poster->Tint = FLinearColor(1.f, 1.f, 1.f, Ease);
            Poster->SetVisibility(ESlateVisibility::HitTestInvisible);
            Poster->RefreshElement();
        }
        if (PosterEmptyLabel) PosterEmptyLabel->SetVisibility(ESlateVisibility::Collapsed);
    }
    else
    {
        if (Poster) Poster->SetVisibility(ESlateVisibility::Collapsed);
        if (PosterEmptyLabel)
        {
            PosterEmptyLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
            PosterEmptyLabel->SetLabel(VM.bLoading ? TEXT("加载中…") : TEXT("暂无活动图片"));
        }
    }

    if (PosterTitle)
    {
        PosterTitle->SetLabel(Event.Name);
        PosterTitle->SetRenderTranslation(FVector2D(0.f, (1.f - Ease) * 17.f));
    }
    if (EventDate) EventDate->SetLabel(Event.Date);
    if (StepDots)
    {
        StepDots->Active = Current;
        StepDots->Count = VM.Events.Num();
        StepDots->RefreshElement();
    }
}

void UStreetEvents::UpdateDescription()
{
    if (!Description || !Root || !Root->Model) return;
    const auto* VM = Root->Model.Get();
    const int32 Index = VM->Index();
    Description->SetText(VM->Events.IsValidIndex(Index)
        ? FText::FromString(VM->Events[Index].Description) : FText::GetEmpty());
}

void UStreetEvents::RebuildRows()
{
    if (!EventList || !Root || !Root->Model) return;
    const int32 Count = Root->Model->Events.Num();
    if (RowButtons.Num() == Count && Count > 0) return;

    EventList->ClearChildren();
    RowButtons.Reset();

    for (int32 i = 0; i < Count; ++i)
    {
        UStreetEventRowButton* Row = NewObject<UStreetEventRowButton>(EventList);
        Row->InitializeRow();
        Row->Command = i;
        Row->Bind(this);

        USizeBox* Box = NewObject<USizeBox>(EventList);
        Box->SetWidthOverride(492.f);
        Box->SetHeightOverride(138.f);
        Box->AddChild(Row);
        if (UVerticalBoxSlot* BoxSlot = EventList->AddChildToVerticalBox(Box))
            BoxSlot->SetPadding(FMargin(0, 0, 0, 8));
        RowButtons.Add(Row);
    }
}
