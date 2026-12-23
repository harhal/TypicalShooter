// The items the game hands out by itself (Project Settings -> Game -> Game Items, RemoveGenerators R5): a mechanism's
// battery or soul, the shop's batteries and soul, loot junk. Each one is a UItemDefinition asset edited by hand.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InventoryItemManifest.h"
#include "GameItemSettings.generated.h"

class UItemDefinition;
enum class EJunkKind : uint8;
struct FRandomStream;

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

	/** Junk loot drops (each with an FJunk_ItemFragment), picked evenly; order matters for seeded loot. */
	UPROPERTY(Config, EditAnywhere, Category = "Shop")
	TArray<TSoftObjectPtr<UItemDefinition>> Junk;
};

namespace GameItems
{
	/** The definition's manifest; empty (and an error in the log) if it is not set or missing. */
	TYPICALSHOOTER_API FInventoryItemManifest Make(const TSoftObjectPtr<UItemDefinition>& Definition);
	TYPICALSHOOTER_API FInventoryItemManifest MakeBattery();
	TYPICALSHOOTER_API FInventoryItemManifest MakeSoul();
	/** The junk definition of Kind; empty (and an error) if UGameItemSettings::Junk has none. */
	TYPICALSHOOTER_API FInventoryItemManifest MakeJunk(EJunkKind Kind);
	/** One of UGameItemSettings::Junk, evenly; one roll of Random. */
	TYPICALSHOOTER_API FInventoryItemManifest PickJunk(FRandomStream& Random);
}
