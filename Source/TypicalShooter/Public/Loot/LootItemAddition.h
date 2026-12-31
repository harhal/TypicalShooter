// What a rarity modifier adds to the item itself (ItemUpgrades R30): the same data an item is made of.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Loot/LootVarietyFragment.h"
#include "LootItemAddition.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLootItemAddition
{
	GENERATED_BODY()

	/** Added to the item's own number; a property the item does not have becomes its own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (TitleProperty = "Property"))
	TArray<FItemOwnProperty> Properties;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (Categories = "Damage.Trait,Item.Trait"))
	FGameplayTagContainer Traits;

	/** What the item gives itself in its slot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TArray<FItemBaseRule> Rules;

	/** What the item gives the base it upgrades. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot")
	TArray<FItemUpgradeContribution> Contributions;

	/** How the numbers above differ from one item to another. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loot", meta = (TitleProperty = "Property"))
	TArray<FLootPropertyVariety> Numbers;

	bool IsEmpty() const { return Properties.IsEmpty() && Traits.IsEmpty() && Rules.IsEmpty() && Contributions.IsEmpty(); }
};
