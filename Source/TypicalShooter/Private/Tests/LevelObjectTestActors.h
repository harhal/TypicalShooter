// Puzzle triggers, mechanisms, covers, shop offers, elevator cabs and exits for the tests of their blueprints' API (NoConstantsInCode R7c-R7h).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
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

/** The same for a cover: "shape", "broken". Its slab is 200 x 40 x 100, its pillar 60 across. */
UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ALevelObjectTestCover : public ALevelCover
{
	GENERATED_BODY()

public:
	ALevelObjectTestCover()
	{
		Length = 200.f;
		Thickness = 40.f;
		FullHeight = HalfHeight = PillarHeight = 100.f;
		PillarSize = 60.f;
	}

	TArray<FString> Events;

	virtual void OnShapeChanged_Implementation() override { Events.Add(TEXT("shape")); }
	virtual void OnBroken_Implementation(const bool bInstant) override { Events.Add(bInstant ? TEXT("broken!") : TEXT("broken")); }
};

/** The same for a shop offer: "sold", "state 2". */
UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ALevelObjectTestOffer : public ALevelShopOffer
{
	GENERATED_BODY()

public:
	ALevelObjectTestOffer(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer) {}

	TArray<FString> Events;

	virtual void OnSold_Implementation(const bool bInstant) override { Events.Add(bInstant ? TEXT("sold!") : TEXT("sold")); }
	virtual void OnTileStateChanged_Implementation(const ETileState NewState, const bool bInstant) override { Events.Add(FString::Printf(TEXT("state %d%s"), static_cast<int32>(NewState), bInstant ? TEXT("!") : TEXT(""))); }
};

/** The same for an elevator cab: "rides", "rests", "face". Its rides are 1 s for 100 cm. */
UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ALevelObjectTestCab : public ALevelElevatorCab
{
	GENERATED_BODY()

public:
	ALevelObjectTestCab()
	{
		Speed = 100.f;
		MinRideDuration = 0.5f;
	}

	TArray<FString> Events;

	virtual void OnRideChanged_Implementation(const bool bNowRiding, const bool bInstant) override { Events.Add(FString(bNowRiding ? TEXT("rides") : TEXT("rests")) + (bInstant ? TEXT("!") : TEXT(""))); }
	virtual void OnDoorFaceChanged_Implementation() override { Events.Add(TEXT("face")); }
};

/** The same for an exit: "used", "destination", "waits", "leaves", "state 2". */
UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ALevelObjectTestExit : public ALevelExit
{
	GENERATED_BODY()

public:
	/** Using it does not lead out: its graph decides otherwise. */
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
	virtual void OnDestinationChanged_Implementation() override { Events.Add(TEXT("destination")); }
	virtual void OnWaitingChanged_Implementation(const bool bNowWaiting, const bool bInstant) override { Events.Add(FString(bNowWaiting ? TEXT("waits") : TEXT("leaves")) + (bInstant ? TEXT("!") : TEXT(""))); }
	virtual void OnTileStateChanged_Implementation(const ETileState NewState, const bool bInstant) override { Events.Add(FString::Printf(TEXT("state %d%s"), static_cast<int32>(NewState), bInstant ? TEXT("!") : TEXT(""))); }
};
