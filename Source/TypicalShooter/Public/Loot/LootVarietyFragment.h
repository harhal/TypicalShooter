// Item fragment of an item asset: how the copies found as loot differ from each other (ItemUpgrades R29). The other fragments
// describe the typical item. Generated items do not have it: it is spent on the roll.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemFragment.h"
#include "Loot/LootModifierPool.h"
#include "Loot/LootRange.h"
#include "LootVarietyFragment.generated.h"

/** One roll for every number of a property the item has: its own, its rules' and what it gives. Conditions stay. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootPropertyVariety
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (Categories = "Item.Property"))
	FGameplayTag Property;

	/** Share of the typical number, 1 = as it is. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	FLootFloatRange Share = FLootFloatRange(1.f, 1.f);
};

/** Ports an item may have, to pick from by weight. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootPortLayout
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (TitleProperty = "Role"))
	TArray<FItemPort> Ports;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (ClampMin = 0))
	float Weight = 1.f;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootVariety_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (TitleProperty = "Property"))
	TArray<FLootPropertyVariety> Numbers;

	/** Instead of the item's own ports; empty = always the item's own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TArray<FLootPortLayout> PortLayouts;

	/** Modifiers the slots of the item's rarity pick from; empty = the rarity changes nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (TitleProperty = "Modifier"))
	TArray<FLootModifierEntry> Modifiers;

#if WITH_EDITOR
	virtual void FindProblems(const FInventoryItemManifest& Item, TArray<FString>& Out) const override;
#endif
};
