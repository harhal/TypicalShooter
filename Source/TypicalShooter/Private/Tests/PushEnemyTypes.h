// Every enemy blueprint of the game, for the content tests of pushes and stuns.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/IAssetRegistry.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/Blueprint.h"

namespace PushTest
{
	inline TArray<const AEnemyCharacter*> LoadEnemies()
	{
		FARFilter Filter;
		Filter.ClassPaths = {UBlueprint::StaticClass()->GetClassPathName()};
		Filter.PackagePaths = {TEXT("/Game/Enemies/Blueprints")};
		Filter.bRecursivePaths = true;
		TArray<FAssetData> Assets;
		IAssetRegistry::GetChecked().GetAssets(Filter, Assets);
		TArray<const AEnemyCharacter*> Enemies;
		for (const FAssetData& Asset : Assets)
		{
			const UBlueprint* Blueprint = Cast<UBlueprint>(Asset.GetAsset());
			if (Blueprint && Blueprint->GeneratedClass && Blueprint->GeneratedClass->IsChildOf<AEnemyCharacter>())
			{
				Enemies.Add(Blueprint->GeneratedClass->GetDefaultObject<AEnemyCharacter>());
			}
		}
		return Enemies;
	}
}

#endif
