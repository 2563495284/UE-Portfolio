#pragma once
#include "CoreMinimal.h"

class UStreetRoot;

#if !UE_BUILD_SHIPPING
namespace StreetReview
{
    /** Standalone-only automated walkthrough; saves viewport captures and exits. */
    void Run(UStreetRoot* UI);
}
#endif
