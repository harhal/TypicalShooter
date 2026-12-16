// ALevelRoomsBuilder: mechanisms (LevelRooms R12) in the slots of their doors and of the tiles (BiomeSettings R19). Placed on
// every machine (the rewards' rarity counts them), spawned on the server.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "TypicalShooter.h"

UClass* ALevelRoomsBuilder::PickMechanism(const int32 Index)
{
	return PickSlotObject(ELevelSlotKind::Mechanism, GetRoomStyle(Layout.GetBlockAt(Layout.Mechanisms[Index].Cell)), Index);
}

bool ALevelRoomsBuilder::FindDoorMechanismPlace(const FLevelMechanismSpot& Spot, FTransform& OutPlace)
{
	const FLevelDoor& Door = Layout.Doors[Spot.Door];
	const UClass* Class = PickActorTile(ELevelTileRole::Door, GetDoorStyle(Door), Spot.Door);
	if (!Class)
	{
		return false;
	}
	const FTransform DoorTransform = Geometry.GetFaceTransform(Door.Cell, Door.Dir);
	for (const FLevelTileSlot& Slot : LevelSlots::Collect(Class))
	{
		// The side the player comes from; a bit up: a slot lies on the floor.
		const FTransform Place = Slot.Transform * DoorTransform;
		if (Slot.Accepts(ELevelSlotKind::Mechanism) && Geometry.FindCell(Place.GetLocation() + FVector(0.0, 0.0, 1.0)) == Spot.Cell)
		{
			OutPlace = Place;
			return true;
		}
	}
	return false;
}

void ALevelRoomsBuilder::PlaceDoorMechanisms()
{
	const TArray<FLevelMechanismSpot> Rolled = MoveTemp(Layout.Mechanisms);
	Layout.Mechanisms.Reset();
	MechanismPlaces.Reset();
	for (const FLevelMechanismSpot& Spot : Rolled)
	{
		// A puzzle's mechanisms take slots with the other triggers (PlanPuzzleSlots).
		if (!Layout.Doors.IsValidIndex(Spot.Door))
		{
			continue;
		}
		FTransform Place;
		if (FindDoorMechanismPlace(Spot, Place))
		{
			Layout.Mechanisms.Add(Spot);
			MechanismPlaces.Add(Place);
		}
		else
		{
			// Nothing could open it.
			Layout.Doors[Spot.Door].State = ELevelDoorState::Broken;
			UE_LOG(LogTypicalShooter, Warning, TEXT("Level mechanisms: the door tile has no mechanism slot, bypass door %d is broken"), Spot.Door);
		}
	}
}

void ALevelRoomsBuilder::PlacePuzzleMechanisms()
{
	for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
	{
		const FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
		if (ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind) != EArenaTriggerKind::Mechanism)
		{
			continue;
		}
		const FLevelRewardSpot& Reward = Layout.Rewards[Puzzle.Reward];
		for (const FTransform& Place : PuzzleTriggerSpots[Index])
		{
			FLevelMechanismSpot& Spot = Layout.Mechanisms.AddDefaulted_GetRef();
			Spot.Cell = Geometry.FindCell(Place.GetLocation() + FVector(0.0, 0.0, 1.0));
			Spot.Elevator = Reward.Kind == ELevelRewardKind::Elevator ? Layout.GetBlockAt(Reward.Cell) : INDEX_NONE;
			Spot.Puzzle = Index;
			MechanismPlaces.Add(Place);
		}
	}
}

void ALevelRoomsBuilder::ReadMechanismResources()
{
	for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
	{
		if (const UClass* Class = PickMechanism(Index))
		{
			Layout.Mechanisms[Index].Resource = Class->GetDefaultObject<ALevelMechanism>()->Resource;
		}
	}
}

void ALevelRoomsBuilder::SetUpMechanisms()
{
	for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
	{
		Mechanisms.Add(SpawnMechanism(Index));
	}
}

ALevelMechanism* ALevelRoomsBuilder::SpawnMechanism(const int32 Index)
{
	UClass* Class = PickMechanism(Index);
	if (!Class)
	{
		return nullptr;
	}
	const FTransform Transform = MechanismPlaces[Index];
	ALevelMechanism* Mechanism = GetWorld()->SpawnActorDeferred<ALevelMechanism>(Class, Transform, this);
	Mechanism->FinishSpawning(Transform);
	Mechanism->GetActiveChangedDelegate().AddUObject(this, &ALevelRoomsBuilder::OnMechanismChanged);
	return Mechanism;
}

void ALevelRoomsBuilder::OnMechanismChanged(ALevelMechanism* Mechanism)
{
	const int32 Index = Mechanisms.IndexOfByKey(Mechanism);
	if (!Mechanism->IsActive() || !Layout.Mechanisms.IsValidIndex(Index))
	{
		return;
	}
	const int32 Door = Layout.Mechanisms[Index].Door;
	if (Doors.IsValidIndex(Door) && IsValid(Doors[Door]))
	{
		Doors[Door]->Unseal();
	}
}
