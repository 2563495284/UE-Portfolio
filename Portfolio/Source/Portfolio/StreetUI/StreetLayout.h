#pragma once
#include "CoreMinimal.h"

// Named UI actions dispatched by page buttons and CommonUI key handling.
struct FStreetLayout
{
    static constexpr int32 Back = -2, Forward = -3, Shortcut = -4, Prompt = -5;
    static constexpr int32 Settings = -6, Yes = -7, No = -8;
};
