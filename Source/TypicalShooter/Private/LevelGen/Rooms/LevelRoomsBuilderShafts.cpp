// ALevelRoomsBuilder: the cabs of the elevator shafts (LevelGenerationRules A2, A3).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelRoomShafts.h"
#include "LevelGen/Tiles/LevelTileRole.h"

namespace LevelRoomsBuilderShafts
{
	/** Face of Shaft's cell its door is on; INDEX_NONE if it has no door. */
	int32 GetDoorFace(const FLevelRoomLayout& Layout, const int32 Shaft)
	{
		const TArray<int32> ShaftDoors = Layout.GetDoorsOf(Shaft);
		if (ShaftDoors.IsEmpty())
		{
			return INDEX_NONE;
		}
		const FLevelDoor& Door = Layout.Doors[ShaftDoors[0]];
		return static_cast<int32>(Door.BlockA == Shaft ? Door.Dir : LevelCells::Opposite(Door.Dir));
	}
}

void ALevelRoomsBuilder::SetUpElevatorCabs()
{
	TArray<int32> Shafts = {Layout.Entrance, Layout.MainExit};
	for (const FLevelBonusElevator& Elevator : Layout.BonusElevators)
	{
		Shafts.Add(Elevator.Block);
	}
	for (const int32 Shaft : Shafts)
	{
		if (!Layout.Blocks.IsValidIndex(Shaft))
		{
			continue;
		}
		const FLevelCell Cell = Layout.GetElevatorCell(Shaft);
		const float FarHeight = (LevelRooms::GetShaftFarLayer(Layout, Shaft) - Cell.Layer) * Geometry.LayerHeight;
		if (Shaft == Layout.Entrance && IsValid(CarriedCab))
		{
			// The previous exit's cab: the level was built around it while it rides (A4a, A4b).
			ElevatorCabs.Add(CarriedCab);
			continue;
		}
		const FTransform Transform(Geometry.GetCellLocation(Cell));
		UClass* Class = PickActorTile(ELevelTileRole::ElevatorCab, GetRoomStyle(Shaft), Shaft);
		if (!Class)
		{
			ElevatorCabs.Add(nullptr); // the cabs' order is the exits' one
			continue;
		}
		ALevelElevatorCab* Cab = GetWorld()->SpawnActorDeferred<ALevelElevatorCab>(Class, Transform, this);
		Cab->DoorFace = LevelRoomsBuilderShafts::GetDoorFace(Layout, Shaft);
		Cab->FinishSpawning(Transform);
		if (Shaft == Layout.Entrance)
		{
			// The players arrive: the cab comes from the far end of the shaft (A3).
			Cab->StartRide(FarHeight, 0.f);
		}
		else if (Shaft != Layout.MainExit)
		{
			// A bonus elevator's cab waits for its puzzle at the far end, then brings the boss (A3a).
			Cab->RestAt(FarHeight);
		}
		ElevatorCabs.Add(Cab);
	}
}

int32 ALevelRoomsBuilder::GetExitShaft(const int32 ExitIndex) const
{
	return ExitIndex == 0 ? Layout.MainExit
		: Layout.BonusElevators.IsValidIndex(ExitIndex - 1) ? Layout.BonusElevators[ExitIndex - 1].Block : INDEX_NONE;
}

bool ALevelRoomsBuilder::AreAllPlayersAtExit(const int32 ExitIndex) const
{
	const int32 Shaft = GetExitShaft(ExitIndex);
	if (!Layout.Blocks.IsValidIndex(Shaft))
	{
		return true;
	}
	const FLevelCell Door = Layout.GetElevatorCell(Shaft);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* Pawn = It->IsValid() ? (*It)->GetPawn() : nullptr;
		if (Pawn && Geometry.FindCell(Pawn->GetActorLocation()) != Door)
		{
			return false;
		}
	}
	return true;
}

void ALevelRoomsBuilder::TryDepartPendingExit()
{
	ALevelExit* Exit = Exits.IsValidIndex(PendingExit) ? Exits[PendingExit].Get() : nullptr;
	// A fight may have sealed the exit meanwhile (TileStates R22).
	if (!AreAllPlayersAtExit(PendingExit) || (IsValid(Exit) && !Exit->IsOpen()))
	{
		if (IsValid(Exit))
		{
			Exit->SetWaiting(true);
		}
		GetWorldTimerManager().SetTimer(DepartureTimer, this, &ALevelRoomsBuilder::TryDepartPendingExit, ULevelGenSettings::Get().PlayerCheckInterval);
		return;
	}
	if (IsValid(Exit))
	{
		Exit->SetWaiting(false);
	}
	// The exit's cab rides off; the next level is built around it half way (LevelGenerationRules A3, A3a, A4b).
	const float RideTime = DepartExitCab(PendingExit);
	if (RideTime > 0.f)
	{
		GetWorldTimerManager().SetTimer(DepartureTimer, this, &ALevelRoomsBuilder::TravelThroughPendingExit, RideTime * ULevelGenSettings::Get().RebuildRideShare);
		return;
	}
	// Not inside the exit's own broadcast: the rebuild destroys the exit.
	GetWorldTimerManager().SetTimerForNextTick(this, &ALevelRoomsBuilder::TravelThroughPendingExit);
}

float ALevelRoomsBuilder::DepartExitCab(const int32 ExitIndex)
{
	// Exits: the main one, then one per bonus elevator; cabs: the entrance's first.
	const int32 Shaft = GetExitShaft(ExitIndex);
	ALevelElevatorCab* Cab = ElevatorCabs.IsValidIndex(ExitIndex + 1) ? ElevatorCabs[ExitIndex + 1].Get() : nullptr;
	if (!IsValid(Cab) || !Layout.Blocks.IsValidIndex(Shaft))
	{
		return 0.f;
	}
	const int32 DoorLayer = Layout.GetElevatorCell(Shaft).Layer;
	Cab->StartRide(Cab->GetRideOffset(), (LevelRooms::GetShaftFarLayer(Layout, Shaft) - DoorLayer) * Geometry.LayerHeight);
	return Cab->GetRideDuration();
}
