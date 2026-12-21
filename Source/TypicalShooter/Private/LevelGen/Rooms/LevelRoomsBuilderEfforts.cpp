// ALevelRoomsBuilder: the efforts of the picked prefabs go into the layout (TileStates R12, R14), on every machine alike.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "LevelGen/States/TileStateInfo.h"

void ALevelRoomsBuilder::ReadEfforts()
{
	for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
	{
		if (const UClass* Class = PickMechanism(Index))
		{
			Layout.Mechanisms[Index].Effort = TileStates::Describe(Class).Effort;
		}
	}
	int32 TriggerIndex = 0;
	for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
	{
		FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
		const EArenaTriggerKind Kind = ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind);
		TArray<int32> Efforts;
		if (Kind == EArenaTriggerKind::Mechanism)
		{
			for (const FLevelMechanismSpot& Spot : Layout.Mechanisms)
			{
				if (Spot.Puzzle == Index)
				{
					Efforts.Add(Spot.Effort);
				}
			}
		}
		else if (PuzzleTriggerSpots.IsValidIndex(Index))
		{
			// The order SetUpPuzzles spawns them in.
			for (int32 Trigger = 0; Trigger < PuzzleTriggerSpots[Index].Num(); ++Trigger)
			{
				if (const UClass* Class = PickTrigger(Kind, Puzzle.Block, TriggerIndex))
				{
					Efforts.Add(TileStates::Describe(Class).Effort);
					++TriggerIndex;
				}
			}
		}
		Puzzle.Spec.TriggerEffort = Efforts.IsEmpty() ? Puzzle.Spec.TriggerEffort : FMath::Max(Efforts);
	}
	for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
	{
		const UClass* Class = Layout.Doors[Index].State == ELevelDoorState::RewardRoomWall ? PickDoor(Index) : nullptr;
		if (Class)
		{
			Layout.Doors[Index].DestructibleEffort = Class->GetDefaultObject<ALevelDoor>()->DestructibleEffort;
		}
	}
}
