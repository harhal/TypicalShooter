#include "BalanceLab/BalanceEnemy.h"

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Shooting/HealthComponent.h"

FBalanceEnemy BalanceEnemies::Resolve(const TSubclassOf<AEnemyCharacter>& EnemyClass, const int32 Level)
{
	FBalanceEnemy Enemy;
	if (const AEnemyCharacter* Defaults = EnemyClass ? EnemyClass.GetDefaultObject() : nullptr)
	{
		Enemy.Health = Defaults->GetHealth()->MaxHealth * GetDefault<UEnemyLevelSettings>()->GetHealthMultiplier(Level);
		Enemy.HeadMultiplier = Defaults->GetHeadWeakSpot()->GetMultiplier();
	}
	return Enemy;
}
