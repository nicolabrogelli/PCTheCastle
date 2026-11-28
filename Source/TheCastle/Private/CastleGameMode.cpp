// =============================================================================
//  THE CASTLE - GameMode
// =============================================================================
#include "CastleGameMode.h"
#include "CastleHUD.h"

ACastleGameMode::ACastleGameMode()
{
	HUDClass = ACastleHUD::StaticClass();
	DefaultPawnClass = nullptr;
}
