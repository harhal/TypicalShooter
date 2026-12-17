// Actors for the TileStates tests.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "TileStatesTestActors.generated.h"

/** A prefab with a native state component. */
UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ATileStatesTestObject : public AActor
{
	GENERATED_BODY()

public:
	ATileStatesTestObject()
	{
		State = CreateDefaultSubobject<ULevelStateComponent>(TEXT("State"));
		State->SupportedStates = TileStates::MakeStates({ETileState::Sealed});
		State->Effort = 2;
	}

	UPROPERTY()
	TObjectPtr<ULevelStateComponent> State;
};

/** A door no fight can seal. */
UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ATileStatesTestUnsealableDoor : public ALevelDoor
{
	GENERATED_BODY()

public:
	ATileStatesTestUnsealableDoor()
	{
		GetStates()->SupportedStates = TileStates::MakeStates({ETileState::Broken, ETileState::AwaitingPower});
	}
};

/** A mechanism no fight can seal. */
UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ATileStatesTestUnsealableMechanism : public ALevelMechanism
{
	GENERATED_BODY()

public:
	ATileStatesTestUnsealableMechanism(const FObjectInitializer& ObjectInitializer)
		: Super(ObjectInitializer)
	{
		GetStates()->SupportedStates = TileStates::MakeStates({ETileState::Broken, ETileState::AwaitingPower});
	}
};
