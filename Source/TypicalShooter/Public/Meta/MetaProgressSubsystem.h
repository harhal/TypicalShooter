// Loads the meta progress at game start and saves it on every change (GameLoop R6).

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetaProgressSubsystem.generated.h"

class UMetaProgressSaveGame;

DECLARE_MULTICAST_DELEGATE(FMetaProgressChangedDelegate);

UCLASS()
class TYPICALSHOOTER_API UMetaProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Reads Slot (defaults when it holds no save); later changes are written to it. */
	void Load(const FString& Slot);

	int32 GetMetaCurrency() const;
	/** Adds Amount (may be negative, never below 0) and saves. */
	void AddMetaCurrency(int32 Amount);

	/** What already happened in the story (ChapterEnding R4). */
	FGameplayTagContainer GetStoryEvents() const;
	/** The event happened: saved at once; nothing changes if it already had. */
	void AddStoryEvent(FGameplayTag Event);

	/** Inventory areas opened for good besides the starting ones, in the order of opening (ItemUpgrades R27). */
	TArray<int32> GetInventoryAreas() const;
	/** Saved at once; nothing changes if the area is opened already. The run's inventory is UInventoryAreasComponent's business. */
	void AddInventoryArea(int32 Area);
	/** Closes them all again. */
	void ClearInventoryAreas();

	/** Upgrades of the slots' base power (ItemUpgrades R46), by slot index; a missing slot has none. */
	TArray<int32> GetSlotLevels() const;
	/** Saved at once; nothing changes if the slot has that level already. The run is USlotLevelsComponent's business. */
	void SetSlotLevel(int32 Slot, int32 Level);
	/** Every slot is as at the start again. */
	void ClearSlotLevels();

	FMetaProgressChangedDelegate& GetChangedDelegate() { return ChangedDelegate; }

	/** The game instance's subsystem, or nullptr outside a game. */
	static UMetaProgressSubsystem* Get(const UObject* WorldContext);

private:
	/** The progress to change; a new one if nothing was loaded. */
	UMetaProgressSaveGame& Edit();
	/** Writes the changed progress and tells about it. */
	void Commit();

	UPROPERTY(Transient)
	TObjectPtr<UMetaProgressSaveGame> Progress;

	FString SlotName;
	FMetaProgressChangedDelegate ChangedDelegate;
};
