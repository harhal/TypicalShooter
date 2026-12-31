// The items the game hands out by itself (Project Settings -> Game -> Game Items, RemoveGenerators R5): a mechanism's
// battery or soul, the shop's batteries and soul, loot junk. Each one is a UItemDefinition asset edited by hand.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "InventoryItemManifest.h"
#include "GameItemSettings.generated.h"

class UItemDefinition;
struct FJunkKindOdds;
struct FRandomStream;

/** A kind of junk loot gives and shops ask for. */
USTRUCT()
struct TYPICALSHOOTER_API FJunkEntry
{
	GENERATED_BODY()

	/** With the tags Junk and Kind. */
	UPROPERTY(Config, EditAnywhere, Category = "Junk")
	TSoftObjectPtr<UItemDefinition> Item;

	/** The tag prices ask for it by. */
	UPROPERTY(Config, EditAnywhere, Category = "Junk", meta = (Categories = "Item.Kind"))
	FGameplayTag Kind;

	/** How often it is found and asked for. */
	UPROPERTY(Config, EditAnywhere, Category = "Junk", meta = (ClampMin = 0))
	float Weight = 1.f;

	/** At most one in a price and never alone in it. */
	UPROPERTY(Config, EditAnywhere, Category = "Junk")
	bool bRare = false;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Game Items"))
class TYPICALSHOOTER_API UGameItemSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** A charged battery: a mechanism's element, sold at the shop. */
	UPROPERTY(Config, EditAnywhere, Category = "Power")
	TSoftObjectPtr<UItemDefinition> Battery;

	/** A soul: a mechanism's element, sold at the shop. */
	UPROPERTY(Config, EditAnywhere, Category = "Power")
	TSoftObjectPtr<UItemDefinition> Soul;

	/** Junk loot drops, picked by weight; order matters for seeded loot. */
	UPROPERTY(Config, EditAnywhere, Category = "Shop")
	TArray<FJunkEntry> Junk;
};

namespace GameItems
{
	/** The definition's manifest; empty (and an error in the log) if it is not set or missing. */
	TYPICALSHOOTER_API FInventoryItemManifest Make(const TSoftObjectPtr<UItemDefinition>& Definition);
	TYPICALSHOOTER_API FInventoryItemManifest MakeBattery();
	TYPICALSHOOTER_API FInventoryItemManifest MakeSoul();
	/** The junk definition of Kind; empty (and an error) if UGameItemSettings::Junk has none. */
	TYPICALSHOOTER_API FInventoryItemManifest MakeJunk(const FGameplayTag& Kind);
	/** The kinds of UGameItemSettings::Junk, in its order. */
	TYPICALSHOOTER_API TArray<FJunkKindOdds> GetJunkOdds();
	/** Junk of one of those kinds, by weight; empty (and an error) if there are none. One roll of Random. */
	TYPICALSHOOTER_API FInventoryItemManifest PickJunk(FRandomStream& Random);
}
