// The bench of the item editor (ItemUpgrades R32): items around a slot, counted by the game's own code. Without a world and
// widgets; never saved.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "InventoryItemManifest.h"
#include "ItemBuild/ItemBuildSolver.h"
#include "ItemBench.generated.h"

class UItemDefinition;
class ULootRarity;

USTRUCT()
struct FItemBenchItem
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<const UItemDefinition> Definition;

	UPROPERTY()
	FHhAxialCoord Location;

	/** Clockwise 60-degree steps. */
	UPROPERTY()
	int32 Rotation = 0;

	/** The copy that lies here: typical or rolled. */
	UPROPERTY()
	FInventoryItemManifest Manifest;
};

UCLASS()
class TYPICALSHOOTEREDITOR_API UItemBench : public UObject
{
	GENERATED_BODY()

public:
	/** Lays the edited item into the slot; one that only upgrades goes to a port of the first preset with a place for it. */
	void Start(const UItemDefinition& Edited);
	/** Replaces what lies there. */
	void Put(const FHhAxialCoord& Location, const UItemDefinition& Definition);
	void Remove(const FHhAxialCoord& Location);
	void Rotate(const FHhAxialCoord& Location);
	/** Makes the items anew from their assets and counts. */
	void Refresh();

	const FItemBenchItem* Find(const FHhAxialCoord& Location) const;
	/** The item is a part of the counted build. */
	bool IsWorking(const FHhAxialCoord& Location) const;

	/** The build of the slot (ItemUpgradeTree); empty if the item there has no place in a build. */
	const TArray<FItemUpgradeNode>& GetNodes() const { return Nodes; }
	/** Parallel to GetNodes. */
	const TArray<FItemBuildValues>& GetValues() const { return Values; }
	const FItemBenchItem& GetItem(const int32 Node) const { return Items[Nodes[Node].Item]; }

	/** Told after every count. */
	FSimpleMulticastDelegate OnCounted;

	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;

	/** Where the slot is. */
	static FHhAxialCoord GetSlot() { return FHhAxialCoord(0, 0); }

	/** Copies as they are found in the game instead of the typical ones. */
	UPROPERTY(EditAnywhere, Category = "Loot")
	bool bAsLoot = false;

	UPROPERTY(EditAnywhere, Category = "Loot", meta = (EditCondition = "bAsLoot", ClampMin = 1))
	int32 Level = 1;

	/** None = no modifiers. */
	UPROPERTY(EditAnywhere, Category = "Loot", meta = (EditCondition = "bAsLoot"))
	TObjectPtr<const ULootRarity> Rarity;

	UPROPERTY(EditAnywhere, Category = "Loot", meta = (EditCondition = "bAsLoot"))
	int32 Seed = 0;

private:
	UPROPERTY()
	TArray<FItemBenchItem> Items;

	/** Point into Items. */
	TArray<FItemUpgradeNode> Nodes;
	TArray<FItemBuildValues> Values;
};
