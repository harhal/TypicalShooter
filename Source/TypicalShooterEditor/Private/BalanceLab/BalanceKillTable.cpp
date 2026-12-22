#include "BalanceLab/BalanceKillTable.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceSetup.h"
#include "Engine/Blueprint.h"
#include "Enemies/EnemyCharacter.h"

namespace BalanceKillTablePrivate
{
	FText GetName(const UClass& Class)
	{
		FString Name = Class.GetName();
		Name.RemoveFromStart(TEXT("BP_"));
		Name.RemoveFromEnd(TEXT("_C"));
		if (Name != TEXT("Enemy"))
		{
			Name.RemoveFromStart(TEXT("Enemy_"));
		}
		return FText::FromString(Name.Replace(TEXT("_"), TEXT(" ")));
	}
}

TArray<TSubclassOf<AEnemyCharacter>> BalanceKillTable::FindEnemyClasses()
{
	const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	TSet<FTopLevelAssetPath> Names;
	Registry.GetDerivedClassNames({ AEnemyCharacter::StaticClass()->GetClassPathName() }, {}, Names);
	TArray<TSubclassOf<AEnemyCharacter>> Classes;
	for (const FTopLevelAssetPath& Name : Names)
	{
		if (Name.GetPackageName().ToString().StartsWith(TEXT("/Game/")))
		{
			UClass* Class = LoadClass<AEnemyCharacter>(nullptr, *Name.ToString());
			const UBlueprint* Blueprint = Class ? Cast<UBlueprint>(Class->ClassGeneratedBy) : nullptr;
			// A loaded blueprint also has a skeleton class: only the real one counts.
			if (Blueprint && Blueprint->GeneratedClass == Class)
			{
				Classes.Add(Class);
			}
		}
	}
	Classes.Sort([](const TSubclassOf<AEnemyCharacter>& A, const TSubclassOf<AEnemyCharacter>& B) { return A->GetName() < B->GetName(); });
	return Classes;
}

TArray<FBalanceKillRow> BalanceKillTable::Make(const TConstArrayView<TSubclassOf<AEnemyCharacter>> Classes, const int32 Level,
	const FBalanceSetupStats& Setup, const int32 Pellets)
{
	TArray<FBalanceKillRow> Rows;
	for (const TSubclassOf<AEnemyCharacter>& Class : Classes)
	{
		if (!Class)
		{
			continue;
		}
		const FBalanceEnemy Enemy = BalanceEnemies::Resolve(Class, Level);
		FBalanceKillRow& Row = Rows.AddDefaulted_GetRef();
		Row.Enemy = BalanceKillTablePrivate::GetName(*Class.Get());
		Row.Health = Enemy.Health;
		if (Setup.Weapon.IsSet())
		{
			const FBalanceWeapon& Weapon = *Setup.Weapon;
			const int32 Hitting = Pellets > 0 ? Pellets : Weapon.NumProjectiles;
			const FBalanceShotHits Body = FBalanceShotHits::Make(Weapon, Hitting, 0);
			// The pellets that miss the head hit the body.
			const FBalanceShotHits Head = FBalanceShotHits::Make(Weapon, Weapon.NumProjectiles, Hitting);
			Row.Body = BalanceKill::GetShots(Weapon, Setup.Bonuses, Enemy, Body);
			Row.BodyTime = BalanceKill::GetTime(Weapon, Setup.Bonuses, Enemy, Body);
			Row.Head = BalanceKill::GetShots(Weapon, Setup.Bonuses, Enemy, Head);
			Row.HeadTime = BalanceKill::GetTime(Weapon, Setup.Bonuses, Enemy, Head);
		}
		if (Setup.Grenade.IsSet())
		{
			Row.Grenades = BalanceKill::GetGrenades(*Setup.Grenade, Setup.Bonuses, Enemy);
		}
	}
	return Rows;
}
