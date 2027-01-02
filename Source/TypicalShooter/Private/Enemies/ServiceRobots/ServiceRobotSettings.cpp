#include "Enemies/ServiceRobots/ServiceRobotSettings.h"

#include "Enemies/EnemyCharacter.h"

bool UServiceRobotSettings::IsGuard(const AEnemyCharacter& Enemy) const
{
	// A class that is not loaded has nobody in the world.
	return Guards.ContainsByPredicate([&Enemy](const TSoftClassPtr<AEnemyCharacter>& Guard) { return Guard.Get() && Enemy.IsA(Guard.Get()); });
}
