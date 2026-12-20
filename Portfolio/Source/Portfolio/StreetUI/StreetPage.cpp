#include "StreetPage.h"
#include "StreetButton.h"
#include "StreetRoot.h"
#include "StreetModel.h"
#include "StreetLayout.h"
#include "CommonInputSubsystem.h"
#include "CommonInputModeTypes.h"
#include "Engine/World.h"
#include "TimerManager.h"

UStreetPage::UStreetPage()
{
    SetIsFocusable(true);
}

void UStreetPage::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    if (!DesignRoot)
        UE_LOG(LogTemp, Error, TEXT("StreetUI: page %s is missing its 'DesignRoot' widget"), *GetName());
}

void UStreetPage::BindButton(UStreetButton* Button)
{
    if (Button) Button->Bind(this);
}

void UStreetPage::Refresh(bool Animate)
{
    UWorld* World = GetWorld();
    if (Animate && World)
    {
        AnimStart = World->GetTimeSeconds();
        Ease = 0.f;
        if (!bAnimating)
        {
            bAnimating = true;
            World->GetTimerManager().SetTimer(AnimTimer,
                FTimerDelegate::CreateUObject(this, &UStreetPage::TickAnimation), 0.016f, true);
        }
    }
    else if (!bAnimating)
    {
        Ease = 1.f;
    }
    ApplyVisualState();
}

void UStreetPage::TickAnimation()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        bAnimating = false;
        Ease = 1.f;
        ApplyVisualState();
        return;
    }
    const float Alpha = FMath::Clamp(float((World->GetTimeSeconds() - AnimStart) / 0.18), 0.f, 1.f);
    Ease = 1.f - FMath::Cube(1.f - Alpha);
    ApplyVisualState();
    if (Alpha >= 1.f)
    {
        bAnimating = false;
        World->GetTimerManager().ClearTimer(AnimTimer);
    }
}

UWidget* UStreetPage::NativeGetDesiredFocusTarget() const
{
    return const_cast<UStreetPage*>(this);
}

TOptional<FUIInputConfig> UStreetPage::GetDesiredInputConfig() const
{
    return FUIInputConfig(Screen == EStreetScreen::District ? ECommonInputMode::All : ECommonInputMode::Menu,
        EMouseCaptureMode::NoCapture,EMouseLockMode::DoNotLock,false);
}

void UStreetPage::NativeOnActivated()
{
    Super::NativeOnActivated();
    Hovered = INDEX_NONE;
    if (UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
    {
        bGamepad = Input->GetCurrentInputType() == ECommonInputType::Gamepad;
        Input->OnInputMethodChangedNative.AddWeakLambda(this,[this](ECommonInputType Mode){
            bGamepad = Mode == ECommonInputType::Gamepad;
            Refresh();
        });
    }
    OnScreenActivated();
    SetUserFocus(GetOwningPlayer());
    Refresh(true);
    UE_LOG(LogTemp,Display,TEXT("StreetUI activated %d"),int32(Screen));
}

void UStreetPage::Detach()
{
    if (UWorld* World = GetWorld())
        World->GetTimerManager().ClearTimer(AnimTimer);
    bAnimating = false;
    Ease = 1.f;
    if (auto* Input = UCommonInputSubsystem::Get(GetOwningLocalPlayer()))
        Input->OnInputMethodChangedNative.RemoveAll(this);
    OnScreenDeactivated();
}

void UStreetPage::NativeOnDeactivated() { Detach(); Super::NativeOnDeactivated(); }
void UStreetPage::NativeDestruct() { Detach(); Super::NativeDestruct(); }

void UStreetPage::Hover(int32 Action)
{
    Hovered = Action;
    Refresh();
}

void UStreetPage::Execute(int32 Action)
{
    if (!IsActivated() || !Root || Root->Top() != this) return;
    if (Action == FStreetLayout::Prompt)
        Action = Screen == EStreetScreen::Events ? FStreetLayout::Back : FStreetLayout::Forward;
    if (Action == FStreetLayout::Shortcut) Action = FStreetLayout::Forward;
    if (Action == FStreetLayout::Back && Screen != EStreetScreen::District) DeactivateWidget();
    else if (Action == FStreetLayout::Forward)
        Root->Push(Screen == EStreetScreen::District ? EStreetScreen::Menu : EStreetScreen::Events);
    else if (Action == FStreetLayout::Settings) Root->Push(EStreetScreen::Settings);
    else if (Screen == EStreetScreen::Events && Root->Model) Root->Model->Select(Action);
}

FReply UStreetPage::NativeOnMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
    if (Event.GetEffectingButton() == EKeys::RightMouseButton && Screen != EStreetScreen::District)
        Execute(FStreetLayout::Back);
    return FReply::Handled();
}

void UStreetPage::Step(int32 Direction)
{
    if (Screen == EStreetScreen::Events && Root && Root->Model)
        Root->Model->Select(Root->Model->Index()+Direction);
}

FReply UStreetPage::NativeOnPreviewKeyDown(const FGeometry& Geo,const FKeyEvent& Event)
{
    const FKey K = Event.GetKey();
    if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right || K == EKeys::Gamepad_Special_Right)
    {
        if (!Event.IsRepeat()) Execute(Screen == EStreetScreen::District ? FStreetLayout::Forward : FStreetLayout::Back);
    }
    else if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom)
    {
        if (!Event.IsRepeat() && !Submit() && Screen != EStreetScreen::Events) Execute(FStreetLayout::Forward);
    }
    else if (K == EKeys::Up || K == EKeys::Gamepad_DPad_Up || K == EKeys::W) Step(-1);
    else if (K == EKeys::Down || K == EKeys::Gamepad_DPad_Down || K == EKeys::S) Step(1);
    else if (K == EKeys::Left || K == EKeys::Gamepad_DPad_Left || K == EKeys::A)
    {
        if (!Adjust(-1)) return Super::NativeOnPreviewKeyDown(Geo,Event);
    }
    else if (K == EKeys::Right || K == EKeys::Gamepad_DPad_Right || K == EKeys::D)
    {
        if (!Adjust(1)) return Super::NativeOnPreviewKeyDown(Geo,Event);
    }
    else return Super::NativeOnPreviewKeyDown(Geo,Event);
    return FReply::Handled();
}

FReply UStreetPage::NativeOnAnalogValueChanged(const FGeometry& Geo,const FAnalogInputEvent& Event)
{
    if (Screen == EStreetScreen::Events && Event.GetKey() == EKeys::Gamepad_LeftY)
    {
        const float V = Event.GetAnalogValue();
        if (FMath::Abs(V)<.35f) NextStep = 0;
        else if (FMath::Abs(V)>.6f && FPlatformTime::Seconds()>NextStep)
        {
            Step(V>0 ? -1 : 1);
            NextStep = FPlatformTime::Seconds()+.22;
        }
        return FReply::Handled();
    }
    return Super::NativeOnAnalogValueChanged(Geo,Event);
}

FReply UStreetPage::NativeOnMouseWheel(const FGeometry& Geo,const FPointerEvent& Event)
{
    if (Screen != EStreetScreen::Events) return Super::NativeOnMouseWheel(Geo,Event);
    Step(Event.GetWheelDelta()>0 ? -1 : 1);
    return FReply::Handled();
}
