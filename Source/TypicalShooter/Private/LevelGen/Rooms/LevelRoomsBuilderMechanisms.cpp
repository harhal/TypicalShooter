// ALevelRoomsBuilder: mechanisms (LevelRooms R12) in the slots of their doors and of the tiles (BiomeSettings R19). Placed on
// every machine (the rewards' rarity counts them), spawned on the server. No slot, no complication: the place works without
// its source (TileStates R31).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/States/LevelStateComponent.h"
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
	const UClass* Class = PickDoor(Spot.Door);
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
		const int32 Index = Layout.Mechanisms.Add(Spot);
		if (FindDoorMechanismPlace(Spot, Place) && PickMechanism(Index))
		{
			MechanismPlaces.Add(Place);
			continue;
		}
		Layout.Mechanisms.RemoveAt(Index);
		UE_LOG(LogTypicalShooter, Warning, TEXT("Level mechanisms: no mechanism slot or object at door %d, it works without one"), Spot.Door);
		if (Layout.Puzzles.IsValidIndex(Spot.PoweredBy))
		{
			Layout.Puzzles[Spot.PoweredBy].Spec.TriggerCount = 0;
		}
		OpenWithoutPower(Spot.Door);
	}
}

void ALevelRoomsBuilder::OpenWithoutPower(const int32 Door)
{
	FLevelDoor& Item = Layout.Doors[Door];
	Item.State = Item.State == ELevelDoorState::Mechanism ? ELevelDoorState::Unlocked : Item.State;
	Item.bHeldOpen = false;
}

void ALevelRoomsBuilder::DropPuzzlesWithoutTriggers()
{
	for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
	{
		FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
		const ELevelSlotKind Kind = LevelSlotObjects::FromTrigger(ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind));
		if (!PuzzleTriggerSpots[Index].IsEmpty() && PickSlotObject(Kind, GetRoomStyle(Puzzle.Block), 0))
		{
			continue;
		}
		PuzzleTriggerSpots[Index].Reset();
		Puzzle.Spec.TriggerCount = 0;
		if (Layout.Doors.IsValidIndex(Puzzle.Door))
		{
			OpenWithoutPower(Puzzle.Door);
		}
		for (FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			Mechanism.PoweredBy = Mechanism.PoweredBy == Index ? INDEX_NONE : Mechanism.PoweredBy;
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
		const FLevelRewardSpot* Reward = Layout.Rewards.IsValidIndex(Puzzle.Reward) ? &Layout.Rewards[Puzzle.Reward] : nullptr;
		for (const FTransform& Place : PuzzleTriggerSpots[Index])
		{
			FLevelMechanismSpot& Spot = Layout.Mechanisms.AddDefaulted_GetRef();
			Spot.Cell = Geometry.FindCell(Place.GetLocation() + FVector(0.0, 0.0, 1.0));
			Spot.Elevator = Reward && Reward->Kind == ELevelRewardKind::Elevator ? Layout.GetBlockAt(Reward->Cell) : INDEX_NONE;
			Spot.Puzzle = Index;
			MechanismPlaces.Add(Place);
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
	const FLevelMechanismSpot& Spot = Layout.Mechanisms[Index];
	if (Spot.bHolds)
	{
		Mechanism->InsertElement();
	}
	// An elevator's is linked to the elevator (LinkMechanisms).
	const int32 Door = Spot.Elevator == INDEX_NONE ? Spot.Door : INDEX_NONE;
	if (Doors.IsValidIndex(Door) && IsValid(Doors[Door]))
	{
		Doors[Door]->GetStates()->AddSource(Mechanism->GetStates());
	}
	return Mechanism;
}

void ALevelRoomsBuilder::LinkMechanisms()
{
	for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
	{
		const FLevelMechanismSpot& Spot = Layout.Mechanisms[Index];
		ALevelMechanism* Mechanism = Mechanisms[Index];
		if (!Mechanism || Spot.Puzzle != INDEX_NONE)
		{
			continue;
		}
		if (const ALevelBonusElevator* Elevator = FindBonusElevator(Spot.Elevator))
		{
			Elevator->GetStates()->AddSource(Mechanism->GetStates());
		}
		if (Puzzles.IsValidIndex(Spot.PoweredBy) && Puzzles[Spot.PoweredBy])
		{
			Mechanism->GetStates()->AddSource(Puzzles[Spot.PoweredBy]->GetStates());
		}
	}
}
