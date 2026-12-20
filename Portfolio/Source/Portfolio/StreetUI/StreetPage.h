#pragma once
#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "StreetTypes.h"
#include "StreetPage.generated.h"

class UStreetButton;
class UStreetRoot;

/** Base class for every screen Widget Blueprint; owns focus, input mode and navigation. */
UCLASS()
class UStreetPage : public UCommonActivatableWidget
{
    GENERATED_BODY()
public:
    UStreetPage();
    virtual void Execute(int32 Action);
    virtual void Hover(int32 Action);
    void Refresh(bool Animate = false);
    UWidget* GetDesignRoot() const { return DesignRoot; }

    EStreetScreen Screen = EStreetScreen::District;
    int32 Hovered = INDEX_NONE;
    bool bGamepad = false;

    UPROPERTY(Transient)
    TObjectPtr<UStreetRoot> Root;

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeOnActivated() override;
    virtual void NativeOnDeactivated() override;
    virtual void NativeDestruct() override;
    virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
    virtual UWidget* NativeGetDesiredFocusTarget() const override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry&, const FKeyEvent&) override;
    virtual FReply NativeOnMouseWheel(const FGeometry&, const FPointerEvent&) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
    virtual FReply NativeOnAnalogValueChanged(const FGeometry&, const FAnalogInputEvent&) override;

    void BindButton(UStreetButton* Button);
    virtual void Step(int32 Direction);
    virtual bool Adjust(int32 Direction) { return false; }
    virtual bool Submit() { return false; }
    /** Hooks for screen-specific model subscriptions. */
    virtual void OnScreenActivated() {}
    virtual void OnScreenDeactivated() {}
    /** Pushes current model/hover/ease state into the Widget Blueprint components. */
    virtual void ApplyVisualState() {}

    float Ease = 1.f;

private:
    void Detach();
    void TickAnimation();

    /** 1920x1080 design-space SizeBox inside the root ScaleBox. */
    UPROPERTY(meta=(BindWidget))
    TObjectPtr<UWidget> DesignRoot;

    FTimerHandle AnimTimer;
    double AnimStart = 0;
    bool bAnimating = false;
    double NextStep = 0;
};
