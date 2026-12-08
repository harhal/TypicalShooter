#include "Enemies/Coordination/EnemyCoordinationSettings.h"

int32 UEnemyCoordinationSettings::GetTokenCount(const int32 GroupSize, const int32 Bonus) const
{
	return EnemyCoordination::TokenCount(GroupSize, Tokens, Bonus);
}
