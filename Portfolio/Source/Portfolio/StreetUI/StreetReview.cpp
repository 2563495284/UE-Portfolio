#include "StreetReview.h"

#if !UE_BUILD_SHIPPING
#include "StreetRoot.h"
#include "StreetPage.h"
#include "StreetModel.h"
#include "StreetLayout.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/HittestGrid.h"
#include "UnrealClient.h"
#include "TimerManager.h"

namespace StreetReview
{
namespace
{
void StepWalkthrough(UStreetRoot* UI, int32 Step, int32 Waits);

void Later(UStreetRoot* UI, int32 Next, int32 Retries)
{
    FTimerHandle Handle;
    UI->GetWorld()->GetTimerManager().SetTimer(Handle,
        FTimerDelegate::CreateWeakLambda(UI,[=]{ StepWalkthrough(UI, Next, Retries); }),.55f,false);
}

void StepWalkthrough(UStreetRoot* UI, int32 Step, int32 Waits)
{
    if (!Step) { Later(UI,1,0); return; }
    if ((FScreenshotRequest::IsScreenshotRequested() || UI->Model->bLoading) && Waits < 15)
    {
        Later(UI,Step,Waits+1);
        return;
    }
    auto Press = [](FKey Key)
    {
        FKeyEvent Event(Key,FModifierKeysState(),0,false,0,0);
        FSlateApplication::Get().ProcessKeyDownEvent(Event);
        FSlateApplication::Get().ProcessKeyUpEvent(Event);
    };
    auto Check = [UI,Step](EStreetScreen Screen,int32 Index = INDEX_NONE)
    {
        bool bOK = UI->Top() && UI->Top()->Screen == Screen && UI->Top()->IsActivated();
        if (Index >= 0) bOK &= UI->Model->Index() == Index && UI->Model->Poster != nullptr
            && UI->Model->Poster->GetName() == TEXT("T_")+UI->Model->SelectedId.ToString();
        else bOK &= !UI->Model->Poster;
        UE_LOG(LogTemp,Display,TEXT("StreetReview %d %s"),Step,bOK?TEXT("PASS"):TEXT("FAIL"));
        if (Step <= 13 || Step == 29 || Step == 39 || Step == 42 || Step == 44)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Street_%02d.png"),Step),true,false);
    };
    auto CheckSetting = [UI,Step](int32 Index, const TCHAR* Expected)
    {
        const bool bOK = UI->Model && UI->Model->Settings.IsValidIndex(Index)
            && UI->Model->Settings[Index].Value == Expected;
        UE_LOG(LogTemp,Display,TEXT("StreetReview setting %d %s"),Step,bOK?TEXT("PASS"):TEXT("FAIL"));
    };
    auto Click = [UI](float X,float Y)
    {
        if (!UI->Top()) return;
        auto& App = FSlateApplication::Get();
        UWidget* DesignRoot = UI->Top()->GetDesignRoot();
        if (!DesignRoot) return;
        const auto Pos = DesignRoot->GetCachedGeometry().LocalToAbsolute(FVector2D(X,Y));
        const TSet<FKey> Pressed{EKeys::LeftMouseButton}, Empty;
        // Offscreen windows are not found by the operating system's cursor lookup.
        auto Window = App.FindWidgetWindow(UI->TakeWidget());
        if (!Window) return;
        auto Hits = Window->GetHittestGrid().GetBubblePath(Pos,0,false,0);
        FWidgetPath Path(Hits);
        UE_LOG(LogTemp,Display,TEXT("StreetReview pointer %s -> %s"),*Pos.ToString(),
            Path.IsValid()?*Path.GetLastWidget()->GetTypeAsString():TEXT("none"));
        App.RoutePointerMoveEvent(Path,FPointerEvent(0,Pos,Pos,Empty,EKeys::Invalid,0,FModifierKeysState()),false);
        App.RoutePointerDownEvent(Path,FPointerEvent(0,Pos,Pos,Pressed,EKeys::LeftMouseButton,0,FModifierKeysState()));
        App.RoutePointerUpEvent(Path,FPointerEvent(0,Pos,Pos,Empty,EKeys::LeftMouseButton,0,FModifierKeysState()));
    };
    switch(Step)
    {
    case 1: Check(EStreetScreen::District); break;
    case 2: Press(EKeys::Escape); break;
    case 3: Check(EStreetScreen::Menu); break;
    case 4: Press(EKeys::Enter); break;
    case 5: Check(EStreetScreen::Events,0); break;
    case 6: case 8: case 10: case 12: Press(EKeys::Down); break;
    case 7: case 9: case 11: case 13: Check(EStreetScreen::Events,(Step-5)/2); break;
    case 14: for(int32 i=0;i<4;++i) Press(EKeys::Up); Press(EKeys::Down); break;
    case 15: Check(EStreetScreen::Events,1); break;
    case 16: Press(EKeys::Escape); break;
    case 17: Check(EStreetScreen::Menu); break;
    case 18: Press(EKeys::Enter); break;
    case 19: Check(EStreetScreen::Events,1); break;
    case 20: Press(EKeys::Escape); break;
    case 21: Press(EKeys::Escape); break;
    case 22: Check(EStreetScreen::District); break;
    case 23: Click(120,96); break;
    case 24: Click(1350,360); break;
    case 25: Click(313,706); break;
    case 26: Check(EStreetScreen::Events,3); break;
    case 27: Click(130,81); break;
    case 28: Check(EStreetScreen::Menu); Press(EKeys::Gamepad_FaceButton_Bottom); break;
    case 29: Check(EStreetScreen::Events,3); break;
    case 30: Press(EKeys::Gamepad_DPad_Down); break;
    case 31: Check(EStreetScreen::Events,4); break;
    case 32: Press(EKeys::Gamepad_FaceButton_Right); break;
    case 33: Check(EStreetScreen::Menu); break;
    case 34: Press(EKeys::Gamepad_FaceButton_Right); break;
    case 35: Check(EStreetScreen::District); break;
    case 36: Press(EKeys::Escape); break;
    case 37: Check(EStreetScreen::Menu); break;
    case 38: Click(1660,600); break;
    case 39: Check(EStreetScreen::Settings); break;
    case 40: Press(EKeys::Down); Press(EKeys::Right); CheckSetting(1, TEXT("120")); break;
    case 41: for (int32 i = 0; i < 6; ++i) Press(EKeys::Down); Press(EKeys::Enter); break;
    case 42: Check(EStreetScreen::Confirm); break;
    case 43: Press(EKeys::Enter); break;
    case 44: Check(EStreetScreen::Settings); CheckSetting(1, TEXT("60")); break;
    case 45: Click(130,81); break;
    case 46: Check(EStreetScreen::Menu); break;
    case 47: Press(EKeys::Escape); break;
    case 48: Check(EStreetScreen::District); break;
    default: FPlatformMisc::RequestExit(false); return;
    }
    Later(UI,Step+1,0);
}
} // namespace

void Run(UStreetRoot* UI)
{
    if (UI) StepWalkthrough(UI, 0, 0);
}
} // namespace StreetReview
#endif
