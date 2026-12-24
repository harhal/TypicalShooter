// Doors for the door API tests (NoConstantsInCode R7a).

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelDoorTestActors.generated.h"

/** Writes down the events a door's blueprint gets. */
UCLASS(NotPlaceable, NotBlueprintable, HideDropdown)
class ALevelDoorTestListener : public ALevelDoor
{
	GENERATED_BODY()

public:
	ALevelDoorTestListener()
	{
		CastChecked<UBoxComponent>(GetDefaultSubobjectByName(TEXT("Doorway")))->SetBoxExtent(FVector(10.0, 100.0, 150.0));
		FindComponentByClass<USphereComponent>()->SetSphereRadius(350.f);
	}

	/** "open", "shut", "state 2", "destructible"; those of a door just appearing with "!". */
	TArray<FString> Events;

	virtual void OnOpenChanged_Implementation(const bool bNowOpen, const bool bInstant) override { Add(bNowOpen ? TEXT("open") : TEXT("shut"), bInstant); }
	virtual void OnTileStateChanged_Implementation(const ETileState NewState, const bool bInstant) override { Add(FString::Printf(TEXT("state %d"), static_cast<int32>(NewState)), bInstant); }
	virtual void OnBecameDestructible_Implementation() override { Add(TEXT("destructible"), false); }

private:
	void Add(const FString& Event, const bool bInstant) { Events.Add(Event + (bInstant ? TEXT("!") : TEXT(""))); }
};
