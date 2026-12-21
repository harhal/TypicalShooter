// Loads the meta progress at game start and saves it on every change (GameLoop R6).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MetaProgressSubsystem.generated.h"

class UMetaProgressSaveGame;

DECLARE_MULTICAST_DELEGATE(FMetaProgressChangedDelegate);

UCLASS()
class TYPICALSHOOTER_API UMetaProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* DefaultSlotName = TEXT("MetaProgress");

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Reads Slot (defaults when it holds no save); later changes are written to it. */
	void Load(const FString& Slot);

	int32 GetMetaCurrency() const;
	/** Adds Amount (may be negative, never below 0) and saves. */
	void AddMetaCurrency(int32 Amount);

	FMetaProgressChangedDelegate& GetChangedDelegate() { return ChangedDelegate; }

	/** The game instance's subsystem, or nullptr outside a game. */
	static UMetaProgressSubsystem* Get(const UObject* WorldContext);

private:
	void Save() const;

	UPROPERTY(Transient)
	TObjectPtr<UMetaProgressSaveGame> Progress;

	FString SlotName = DefaultSlotName;
	FMetaProgressChangedDelegate ChangedDelegate;
};
