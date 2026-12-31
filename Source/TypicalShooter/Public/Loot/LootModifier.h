// Loot modifier: what the rarity of an item adds to it (ItemUpgrades R30) (LootGeneration R3).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Loot/LootItemAddition.h"
#include "LootModifier.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULootModifier : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Rarity slots take only modifiers of exactly their tier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (ClampMin = 1))
	int32 Tier = 1;

	/** Category; a slot takes modifiers whose tag matches its own (Loot.Modifier.Attack.Fire fits Loot.Modifier.Attack). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loot", meta = (Categories = "Loot.Modifier"))
	FGameplayTag Tag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ShowOnlyInnerProperties))
	FLootItemAddition Addition;

	/** Line added to the item description; placeholders are the numbers of Addition by property, {Damage}, {Cooling}, ... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (MultiLine = true))
	FText DescriptionLine;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
