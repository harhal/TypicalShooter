// Puzzle triggers and mechanisms for the tests of their blueprints' API (NoConstantsInCode R7c, R7d).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelObjectTestActors.generated.h"

/** Writes down the events a trigger's blueprint gets: "counted", "reset", "state 2", "used"; those of one just appearing with "!". */
UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ALevelObjectTestTrigger : public AArenaButtonTrigger
{
	GENERATED_BODY()

public:
	/** Using it does not count: its graph decides otherwise. */
	bool bIgnoresUse = false;

	TArray<FString> Events;

	virtual void OnUsed_Implementation() override
	{
		Events.Add(TEXT("used"));
		if (!bIgnoresUse)
		{
			Super::OnUsed_Implementation();
		}
	}
	virtual void OnCountedChanged_Implementation(const bool bNowCounted, const bool bInstant) override { Events.Add(FString(bNowCounted ? TEXT("counted") : TEXT("reset")) + (bInstant ? TEXT("!") : TEXT(""))); }
	virtual void OnTileStateChanged_Implementation(const ETileState NewState, const bool bInstant) override { Events.Add(FString::Printf(TEXT("state %d%s"), static_cast<int32>(NewState), bInstant ? TEXT("!") : TEXT(""))); }
};

/** The same for a mechanism: "powering", "idle", "state 2". */
UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ALevelObjectTestMechanism : public ALevelMechanism
{
	GENERATED_BODY()

public:
	ALevelObjectTestMechanism(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer) {}

	TArray<FString> Events;

	virtual void OnPoweringChanged_Implementation(const bool bNowPowering, const bool bInstant) override { Events.Add(FString(bNowPowering ? TEXT("powering") : TEXT("idle")) + (bInstant ? TEXT("!") : TEXT(""))); }
	virtual void OnTileStateChanged_Implementation(const ETileState NewState, const bool bInstant) override { Events.Add(FString::Printf(TEXT("state %d%s"), static_cast<int32>(NewState), bInstant ? TEXT("!") : TEXT(""))); }
};
