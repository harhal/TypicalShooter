// Recycling stations of two kinds for the level's tests (the tests give them their types), and the chamfer they stand in.

#pragma once

#include "CoreMinimal.h"
#include "LevelTileTestActors.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"
#include "Recycling/RecyclingStation.h"
#include "TestStations.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class ATestScrapStation : public ARecyclingStation
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class ATestOtherStation : public ARecyclingStation
{
	GENERATED_BODY()
};

/** A corner chamfer with nothing but a station's slot. */
UCLASS(NotBlueprintable, HideDropdown)
class ATestStationChamfer : public ALevelTileActor
{
	GENERATED_BODY()

public:
	ATestStationChamfer()
	{
		TileRole = ELevelTileRole::ChamferCorner;
		ULevelSlotComponent* Slot = CreateDefaultSubobject<ULevelSlotComponent>(TEXT("Station"));
		Slot->SetupAttachment(RootComponent);
		Slot->SetRelativeLocation(GetSlotPlace());
		Slot->Kinds = ULevelSlotComponent::MakeKinds({ELevelSlotKind::Station});
	}

	static FVector GetSlotPlace() { return FVector(-20.0, 10.0, 0.0); }
};
