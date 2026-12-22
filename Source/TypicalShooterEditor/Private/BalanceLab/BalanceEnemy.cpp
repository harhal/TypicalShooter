#include "BalanceLab/BalanceEnemy.h"

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Enemies/Types/EnemySummoner.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Shooting/HealthComponent.h"

FBalanceEnemy BalanceEnemies::Resolve(const TSubclassOf<AEnemyCharacter>& EnemyClass, const int32 Level)
{
	FBalanceEnemy Enemy;
	Enemy.Level = Level;
	if (const AEnemyCharacter* Defaults = EnemyClass ? EnemyClass.GetDefaultObject() : nullptr)
	{
		Enemy.Health = Defaults->GetHealth()->MaxHealth * GetDefault<UEnemyLevelSettings>()->GetHealthMultiplier(Level);
		Enemy.HeadMultiplier = Defaults->GetHeadWeakSpot()->GetMultiplier();
		Enemy.Attack = BalanceEnemyAttacks::Resolve(*Defaults, Level);
		Enemy.bHasUncountedEffects = Defaults->IsA<AEnemyHacker>() || Defaults->IsA<AEnemyBuffer>() || Defaults->IsA<AEnemySummoner>();
	}
	return Enemy;
}
