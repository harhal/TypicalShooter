// Random setups of the balance lab (BalanceLab R13-R15): items of a loot table laid out the way a sensible player would.

#pragma once

#include "BalanceLab/BalancePreset.h"
#include "CoreMinimal.h"
#include "BalanceRandomizer.generated.h"

class ULootTable;

UCLASS()
class TYPICALSHOOTEREDITOR_API UBalanceRandomizerSettings : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Random setups")
	TObjectPtr<ULootTable> LootTable;

	/** Rolled items, on top of the character's starting ones. */
	UPROPERTY(EditAnywhere, Category = "Random setups", meta = (ClampMin = 1, ClampMax = 40))
	int32 NumItems = 1;

	/** The same seed gives the same setups. */
	UPROPERTY(EditAnywhere, Category = "Random setups")
	int32 Seed = 1;

	/** Setups behind every point of the spread. */
	UPROPERTY(EditAnywhere, Category = "Random setups", meta = (ClampMin = 5, ClampMax = 200))
	int32 NumSetups = 1;
};

namespace BalanceRandomizer
{
	/** Count items of Table as assets to roll; junk is left out. Reads assets: game thread only. */
	TYPICALSHOOTEREDITOR_API TArray<FBalancePresetItem> RollItems(const ULootTable& Table, int32 Level, int32 Count, int32 Seed);

	/** How much a setup is worth to the player: the weapon's damage per second with reloads and crits, more with a working
	 *  grenade, shield and armor; 0 without a weapon. */
	TYPICALSHOOTEREDITOR_API float GetScore(const FBalanceSetupStats& Stats);

	/**
	 * The items to use with their cells and rotations: from the given places on, random moves that do not lower the score
	 * are kept. An approximation of a sensible player, not the optimum. SourceIndices = for every returned item its index in
	 * Items; those without room are left out. Any thread.
	 */
	TYPICALSHOOTEREDITOR_API TArray<FBalanceSetupItem> Arrange(TArray<FBalanceSetupItem> Items, int32 GridRadius, int32 Seed,
		TArray<int32>* SourceIndices = nullptr);

	/** Puts the items of the character first, where they lie, then Rolled into free cells: the input of Arrange. */
	TYPICALSHOOTEREDITOR_API TArray<FBalanceSetupItem> Gather(const UBalancePreset& Character, const TArray<FBalancePresetItem>& Rolled, int32 Level);

	/** Replaces Preset's items by a random setup at its loot level: rolled ones stay assets to roll, the starting ones are copied. */
	TYPICALSHOOTEREDITOR_API void RollInto(UBalancePreset& Preset, const ULootTable& Table, int32 NumItems, int32 Seed);
}
