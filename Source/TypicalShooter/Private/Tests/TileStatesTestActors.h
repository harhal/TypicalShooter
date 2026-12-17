// Actors for the TileStates tests.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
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
