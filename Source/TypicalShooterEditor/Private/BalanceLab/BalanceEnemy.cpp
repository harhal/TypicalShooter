#include "BalanceLab/BalanceEnemy.h"

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/HealthComponent.h"

namespace BalanceEnemyPrivate
{
	FBalanceWeapon ResolveAttack(const AEnemyCharacter& Defaults, const int32 Level)
	{
		TArray<FAttackStatBonus> Stats = Defaults.AttackStats;
		for (FAttackStatBonus& Stat : Stats)
		{
			Stat.Value *= GetDefault<UEnemyLevelSettings>()->GetAttackMultiplier(Stat.Attribute, Level);
		}
		FBalanceWeapon Attack;
		Attack.Stats = BalanceSetup::ResolveAttack(Stats);
		Attack.NumProjectiles = Defaults.AttackAbility ? Defaults.AttackAbility.GetDefaultObject()->Pattern.GetNumProjectiles() : 0;
		Attack.MagazineSize = MAX_int32;
		return Attack;
	}
}

FBalanceEnemy BalanceEnemies::Resolve(const TSubclassOf<AEnemyCharacter>& EnemyClass, const int32 Level)
{
	FBalanceEnemy Enemy;
	Enemy.Level = Level;
	if (const AEnemyCharacter* Defaults = EnemyClass ? EnemyClass.GetDefaultObject() : nullptr)
	{
		Enemy.Health = Defaults->GetHealth()->MaxHealth * GetDefault<UEnemyLevelSettings>()->GetHealthMultiplier(Level);
		Enemy.HeadMultiplier = Defaults->GetHeadWeakSpot()->GetMultiplier();
		Enemy.Attack = BalanceEnemyPrivate::ResolveAttack(*Defaults, Level);
	}
	return Enemy;
}
