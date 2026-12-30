// A saved setup of the balance lab and the fight it is tried in (BalanceLab R1, R3, R0a, R17). Edited by hand; editor only.

#pragma once

#include "BalanceLab/BalanceEncounter.h"
#include "BalanceLab/BalanceSetup.h"
#include "CoreMinimal.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Engine/DataAsset.h"
#include "BalancePreset.generated.h"

class ATypicalShooterCharacter;
class ULevelEncounter;
class UItemDefinition;
class ULootRarity;

/** An item of a preset: rolled from an item asset like loot, else a fixed manifest. */
USTRUCT()
struct FBalancePresetItem
{
	GENERATED_BODY()

	/** Rolled anew for every loot level with the same Seed. */
	UPROPERTY(EditAnywhere, Category = "Item")
	TObjectPtr<UItemDefinition> Template;

	UPROPERTY(EditAnywhere, Category = "Item", meta = (EditCondition = "Template != nullptr"))
	TObjectPtr<ULootRarity> Rarity;

	UPROPERTY(EditAnywhere, Category = "Item", meta = (EditCondition = "Template != nullptr"))
	int32 Seed = 0;

	/** Without a Template: the item itself, the same on every loot level. */
	UPROPERTY(EditAnywhere, Category = "Item", meta = (EditCondition = "Template == nullptr"))
	FInventoryItemManifest Manifest;

	UPROPERTY(EditAnywhere, Category = "Item")
	FHhAxialCoord Location;

	/** Clockwise 60-degree steps. */
	UPROPERTY(EditAnywhere, Category = "Item", meta = (ClampMin = 0, ClampMax = 5))
	int32 Rotation = 0;
};

UCLASS()
class TYPICALSHOOTEREDITOR_API UBalancePreset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Setup", meta = (MultiLine = true))
	FText Note;

	/** Gives the health and, with bUseStartingItems, the items. */
	UPROPERTY(EditAnywhere, Category = "Setup")
	TSubclassOf<ATypicalShooterCharacter> Character;

	/** The items the character starts with, read from it each time. */
	UPROPERTY(EditAnywhere, Category = "Setup")
	bool bUseStartingItems = false;

	/** On top of the starting items: one in a taken cell replaces the starting item. */
	UPROPERTY(EditAnywhere, Category = "Setup")
	TArray<FBalancePresetItem> Items;

	UPROPERTY(EditAnywhere, Category = "Setup", meta = (ClampMin = 1, ClampMax = 100))
	int32 LootLevel = 1;

	/** Cells of the inventory: a hexagon of this radius. */
	UPROPERTY(EditAnywhere, Category = "Setup", meta = (ClampMin = 0, ClampMax = 8))
	int32 GridRadius = 0;

	/** Waves are rolled from it for the enemy level, as an arena does; unset = Waves. */
	UPROPERTY(EditAnywhere, Category = "Fight")
	TObjectPtr<ULevelEncounter> Encounter;

	UPROPERTY(EditAnywhere, Category = "Fight", meta = (EditCondition = "Encounter != nullptr"))
	int32 EncounterSeed = 0;

	UPROPERTY(EditAnywhere, Category = "Fight", meta = (EditCondition = "Encounter == nullptr"))
	TArray<FEnemyWave> Waves;

	UPROPERTY(EditAnywhere, Category = "Fight", meta = (ClampMin = 1, ClampMax = 100))
	int32 EnemyLevel = 1;

	/** The setup with its templates rolled at AtLootLevel. */
	TArray<FBalanceSetupItem> MakeItems(int32 AtLootLevel) const;
	/** Has items that change with the loot level (R3). */
	bool DependsOnLootLevel() const;
	/** Of the character; without one the settings' (UBalanceLabSettings). */
	float GetPlayerHealth() const;
	FBalanceEncounter MakeEncounter(int32 AtEnemyLevel) const;

	/** What is wrong with the preset, empty = usable. */
	TArray<FString> FindProblems() const;

	virtual bool IsEditorOnly() const override { return true; }
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
};
