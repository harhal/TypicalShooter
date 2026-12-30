// Loot table: how many items, of which templates and rarities, a source of loot gives (LootGeneration R5).

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "InventoryItemManifest.h"
#include "Loot/LootRange.h"
#include "LootTable.generated.h"

class UItemDefinition;
class ULootRarity;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootTemplateEntry
{
	GENERATED_BODY()

	/** An item asset, or a template of the old power grid. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<const UItemDefinition> Template = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = 0))
	float Weight = 1.f;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootRarityEntry
{
	GENERATED_BODY()

	/** Pick weight at a loot level (X = level, Y = weight); an empty curve = weight 1 at every level. */
	float GetWeight(int32 Level) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TObjectPtr<const ULootRarity> Rarity = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FRuntimeFloatCurve WeightByLevel;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULootTable : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * Item manifests for a loot level; the same (table, level, seed, rarity) always gives the same items. ForcedRarity:
	 * every item gets Rarities[ForcedRarity] (clamped to the last entry: a quality rank, LevelRooms R10) instead of a
	 * weighted pick; INDEX_NONE = picked by weight. ClosedRoles (LootAreas): an item with no other role is left out, the
	 * others take its weight; with nothing left the items come from ULootSettings::FallbackTable.
	 */
	TArray<FInventoryItemManifest> Roll(int32 Level, int32 Seed, int32 ForcedRarity = INDEX_NONE,
		const FGameplayTagContainer& ClosedRoles = FGameplayTagContainer()) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	FLootIntRange ItemCount = FLootIntRange(1, 1);

	/** Junk items of random kinds after the rolled ones (LevelStructures R7), from their own stream: the rolled items
	 * stay the same whatever the count. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	FLootIntRange JunkCount = FLootIntRange(0, 0);

	/** Picked by weight for every item; repeats allowed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	TArray<FLootTemplateEntry> Templates;

	/** Picked by level-dependent weight for every item; empty = items without rarity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot")
	TArray<FLootRarityEntry> Rarities;

private:
	TArray<FInventoryItemManifest> RollItems(int32 Level, int32 Seed, int32 ForcedRarity, const FGameplayTagContainer& ClosedRoles) const;
	void AddJunk(int32 Seed, TArray<FInventoryItemManifest>& Items) const;
};
