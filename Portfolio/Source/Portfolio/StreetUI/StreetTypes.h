#pragma once
#include "CoreMinimal.h"

enum class EStreetScreen : uint8 { District, Menu, Events, Settings, Confirm };

enum class EStreetSettingKind : uint8 { Choice, Toggle, Slider, Action };

struct FStreetSetting
{
    FName Id;
    FString Label;
    FString Hint;
    FString Value;
    EStreetSettingKind Kind = EStreetSettingKind::Choice;
    TArray<FString> Options;
};
