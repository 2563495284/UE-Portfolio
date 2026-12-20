#include "StreetGameMode.h"
#include "StreetPlayer.h"

AStreetGameMode::AStreetGameMode()
{
    PlayerControllerClass = AStreetPlayer::StaticClass();
    DefaultPawnClass = nullptr;
}
