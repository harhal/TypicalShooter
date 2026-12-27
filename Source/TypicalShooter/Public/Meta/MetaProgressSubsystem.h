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

	FMetaProgressChangedDelegate& GetChangedDelegate() { return ChangedDelegate; }

	/** The game instance's subsystem, or nullptr outside a game. */
	static UMetaProgressSubsystem* Get(const UObject* WorldContext);

private:
	void Save() const;

	UPROPERTY(Transient)
	TObjectPtr<UMetaProgressSaveGame> Progress;

	FString SlotName;
	FMetaProgressChangedDelegate ChangedDelegate;
};
