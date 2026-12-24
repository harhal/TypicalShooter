#include "BalanceLab/BalancePreset.h"

#include "Content/ProblemText.h"
#include "Enemies/EnemyCharacter.h"
#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelArenaWaves.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "Loot/LootGenerator.h"
#include "Loot/LootItemTemplate.h"
#include "Loot/LootRarity.h"
#include "Misc/DataValidation.h"
#include "Shooting/HealthComponent.h"
#include "TypicalShooterCharacter.h"

namespace BalancePresetPrivate
{
	FBalanceSetupItem MakeItem(const FBalancePresetItem& Item, const int32 LootLevel)
	{
		FBalanceSetupItem Result;
		Result.Manifest = Item.Template ? LootGenerator::Generate(*Item.Template, { LootLevel, Item.Seed, Item.Rarity }) : Item.Manifest;
		Result.Location = Item.Location;
		Result.Rotation = Item.Rotation;
		return Result;
	}

	bool HasEnemies(const FEnemyWave& Wave)
	{
		return Wave.Enemies.ContainsByPredicate([](const FEnemyWaveEntry& Entry) { return Entry.EnemyClass && Entry.Count > 0; });
	}
}

TArray<FBalanceSetupItem> UBalancePreset::MakeItems(const int32 AtLootLevel) const
{
	TArray<FBalanceSetupItem> Result;
	if (bUseStartingItems && Character)
	{
		for (const FStartingInventoryItem& Item : Character.GetDefaultObject()->GetStartingItems())
		{
			if (!Items.ContainsByPredicate([&Item](const FBalancePresetItem& Own) { return Own.Location == Item.Location; }))
			{
				Result.Add({ Item.Manifest, Item.Location });
			}
		}
	}
	for (const FBalancePresetItem& Item : Items)
	{
		Result.Add(BalancePresetPrivate::MakeItem(Item, AtLootLevel));
	}
	return Result;
}

bool UBalancePreset::DependsOnLootLevel() const
{
	return Items.ContainsByPredicate([](const FBalancePresetItem& Item) { return Item.Template != nullptr; });
}

float UBalancePreset::GetPlayerHealth() const
{
	const UHealthComponent* Health = Character ? Character.GetDefaultObject()->FindComponentByClass<UHealthComponent>() : nullptr;
	return Health ? Health->MaxHealth : FBalanceEncounterParams().PlayerHealth;
}

FBalanceEncounter UBalancePreset::MakeEncounter(const int32 AtEnemyLevel) const
{
	FBalanceEncounter Result;
	Result.Level = AtEnemyLevel;
	FRandomStream Stream(EncounterSeed);
	Result.Waves = Encounter ? LevelArenaWaves::Roll(*Encounter, AtEnemyLevel, Stream) : Waves;
	return Result;
}

TArray<FString> UBalancePreset::FindProblems() const
{
	TArray<FString> Problems;
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const FBalancePresetItem& Item = Items[Index];
		if (!Item.Template && Item.Manifest.Fragments.IsEmpty())
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Item %d has neither a template nor a manifest"), Index));
		}
		if (UHhGridFunctions::GetHexDistance(Item.Location, FHhAxialCoord(0, 0)) > GridRadius)
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Item %d lies outside the grid"), Index));
		}
		const int32 First = Items.IndexOfByPredicate([&Item](const FBalancePresetItem& Other) { return Other.Location == Item.Location; });
		if (First != Index)
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Items %d and %d lie in the same cell"), First, Index));
		}
	}
	if (bUseStartingItems && !Character)
	{
		Problems.Add(PROBLEM_TEXT(TEXT("Starting items need a Character")));
	}
	const bool bHasEnemies = Encounter ? !Encounter->Enemies.IsEmpty() : Waves.ContainsByPredicate(BalancePresetPrivate::HasEnemies);
	if (!bHasEnemies)
	{
		Problems.Add(PROBLEM_TEXT(TEXT("Nobody to fight: set an Encounter or Waves with enemies")));
	}
	return Problems;
}

EDataValidationResult UBalancePreset::IsDataValid(FDataValidationContext& Context) const
{
	const TArray<FString> Problems = FindProblems();
	for (const FString& Problem : Problems)
	{
		Context.AddError(FText::FromString(Problem));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Problems.IsEmpty() ? EDataValidationResult::Valid : EDataValidationResult::Invalid);
}
