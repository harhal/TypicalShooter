#include "PlayerOptions/PlayerOptions.h"

void UPlayerOptions::SetShowsEnemyBars(const bool bShow)
{
	bHideEnemyBars = !bShow;
	SaveConfig();
	OnEnemyBarsSwitched.Broadcast();
}
