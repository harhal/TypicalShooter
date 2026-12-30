// What the player keeps between runs (GameLoop R6): stored locally per player in a save slot.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "GameplayTagContainer.h"
#include "MetaProgressSaveGame.generated.h"

UCLASS()
class TYPICALSHOOTER_API UMetaProgressSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Meta currency for the lobby shop; nothing awards it yet. */
	UPROPERTY(SaveGame)
	int32 MetaCurrency = 0;

	/** What already happened in the story (ChapterEnding R4). */
	UPROPERTY(SaveGame)
	FGameplayTagContainer StoryEvents;

	/** Inventory areas opened for good besides the starting ones (ItemUpgrades R27): slot indices of the inventory's layout. */
	UPROPERTY(SaveGame)
	TArray<int32> InventoryAreas;

	/** Upgrades of the slots' base power (ItemUpgrades R46), by slot index; a missing slot has none. */
	UPROPERTY(SaveGame)
	TArray<int32> SlotLevels;
};
