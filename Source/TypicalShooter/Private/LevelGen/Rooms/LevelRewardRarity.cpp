#include "LevelGen/Rooms/LevelRewardRarity.h"

#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "PowerGrid/PowerGridFragment.h"

namespace LevelRewardRarityImpl
{
	int32 GetBaseQuality(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Block)
	{
		return Layout.Blocks[Block].Kind == ELevelRoomKind::SmallArena ? Params.SmallArenaQuality : Params.BigArenaQuality;
	}

	/** The puzzle of Reward, INDEX_NONE if none. */
	int32 FindPuzzleOf(const FLevelRoomLayout& Layout, const int32 Reward)
	{
		return Layout.Puzzles.IndexOfByPredicate([Reward](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Reward == Reward; });
	}

	/** Own step of a puzzle; a bonus elevator's boss waits below, so it counts as a boss (ArenaPuzzles R10). */
	int32 GetPuzzleStep(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 PuzzleIndex)
	{
		if (!Layout.Puzzles.IsValidIndex(PuzzleIndex))
		{
			return 0;
		}
		const FLevelArenaPuzzle& Puzzle = Layout.Puzzles[PuzzleIndex];
		const bool bElevator = Layout.Rewards[Puzzle.Reward].Kind == ELevelRewardKind::Elevator;
		return ArenaPuzzles::GetRewardStep(Puzzle.Spec.Kind, bElevator ? EArenaPuzzleFollowUp::Boss : Puzzle.Spec.FollowUp, Params.RaritySteps.Puzzle);
	}

	/** The puzzle whose reward room is behind Door, INDEX_NONE if none. */
	int32 FindRoomPuzzle(const FLevelRoomLayout& Layout, const FLevelDoor& Door)
	{
		return Layout.Puzzles.IndexOfByPredicate([&](const FLevelArenaPuzzle& Puzzle)
		{
			const FLevelRewardSpot& Reward = Layout.Rewards[Puzzle.Reward];
			return Reward.Kind == ELevelRewardKind::Secret && Door.Joins(Puzzle.Block) && Door.Joins(Layout.GetBlockAt(Reward.Cell));
		});
	}

	/** Steps of the mechanisms launching a bonus elevator besides its puzzle's own. */
	int32 GetElevatorMechanismSteps(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Elevator, const EPowerSourceRefill Resource)
	{
		int32 Steps = 0;
		for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			Steps += Mechanism.Elevator == Elevator && Mechanism.Puzzle == INDEX_NONE ? LevelRewardRarity::GetMechanismStep(Params, Mechanism.Resource.Get(Resource)) : 0;
		}
		return Steps;
	}
}

int32 LevelRewardRarity::GetMechanismStep(const FLevelRoomsParams& Params, const EPowerSourceRefill Resource)
{
	switch (Resource)
	{
	case EPowerSourceRefill::Soul: return Params.RaritySteps.SoulMechanism;
	case EPowerSourceRefill::Battery: return Params.RaritySteps.BatteryMechanism;
	default: return 0;
	}
}

int32 LevelRewardRarity::GetDoorStep(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 DoorIndex, const EPowerSourceRefill Resource)
{
	using namespace LevelRewardRarityImpl;
	const FLevelDoor& Door = Layout.Doors[DoorIndex];
	if (Door.State == ELevelDoorState::Mechanism)
	{
		const FLevelMechanismSpot* Mechanism = Layout.Mechanisms.FindByPredicate([DoorIndex](const FLevelMechanismSpot& Spot) { return Spot.Door == DoorIndex; });
		return GetMechanismStep(Params, Mechanism ? Mechanism->Resource.Get(Resource) : Resource);
	}
	const int32 Puzzle = Door.State == ELevelDoorState::Secret ? FindRoomPuzzle(Layout, Door) : INDEX_NONE;
	if (Puzzle == INDEX_NONE)
	{
		return 0;
	}
	const FArenaPuzzleSpec& Spec = Layout.Puzzles[Puzzle].Spec;
	return ArenaPuzzles::HasNoTriggers(Spec) ? Params.RaritySteps.DestructibleWall : GetPuzzleStep(Layout, Params, Puzzle);
}

TMap<int32, int32> LevelRewardRarity::FindEasiestSteps(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const EPowerSourceRefill Resource)
{
	TMap<int32, int32> Steps;
	if (!Layout.Blocks.IsValidIndex(Layout.Entrance))
	{
		return Steps;
	}
	// Dijkstra over blocks: few blocks, so the open set is a plain array.
	Steps.Add(Layout.Entrance, 0);
	TSet<int32> Done;
	TArray<int32> Open{Layout.Entrance};
	while (!Open.IsEmpty())
	{
		int32 Best = 0;
		for (int32 Index = 1; Index < Open.Num(); ++Index)
		{
			Best = Steps[Open[Index]] < Steps[Open[Best]] ? Index : Best;
		}
		const int32 Block = Open[Best];
		Open.RemoveAtSwap(Best);
		Done.Add(Block);
		for (const int32 DoorIndex : Layout.GetDoorsOf(Block))
		{
			const FLevelDoor& Door = Layout.Doors[DoorIndex];
			const int32 Next = Door.GetOtherBlock(Block);
			if (!Door.IsConnection() || Done.Contains(Next))
			{
				continue;
			}
			const int32 Cost = Steps[Block] + GetDoorStep(Layout, Params, DoorIndex, Resource);
			int32* Known = Steps.Find(Next);
			if (!Known || Cost < *Known)
			{
				Steps.Add(Next, Cost);
				Open.AddUnique(Next);
			}
		}
	}
	return Steps;
}

int32 LevelRewardRarity::GetQuality(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 RewardIndex,
	const TMap<int32, int32>& Steps, const EPowerSourceRefill Resource)
{
	using namespace LevelRewardRarityImpl;
	const FLevelRewardSpot& Reward = Layout.Rewards[RewardIndex];
	const int32 Base = GetBaseQuality(Layout, Params, Reward.Block);
	switch (Reward.Kind)
	{
	case ELevelRewardKind::Secret:
		// Its room's wall (the puzzle or a wall to shoot through) is on the way.
		return Base + Steps.FindRef(Layout.GetBlockAt(Reward.Cell), Steps.FindRef(Reward.Block));
	case ELevelRewardKind::Elevator:
	{
		const int32 Elevator = Layout.BonusElevators.IndexOfByPredicate([&](const FLevelBonusElevator& Spot)
		{
			return Spot.Block == Layout.GetBlockAt(Reward.Cell);
		});
		return Base + Steps.FindRef(Reward.Block) + GetPuzzleStep(Layout, Params, FindPuzzleOf(Layout, RewardIndex))
			+ GetElevatorMechanismSteps(Layout, Params, Elevator, Resource);
	}
	default:
		return Base + Steps.FindRef(Reward.Block) + GetPuzzleStep(Layout, Params, FindPuzzleOf(Layout, RewardIndex));
	}
}

void LevelRewardRarity::Apply(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const EPowerSourceRefill Resource)
{
	const TMap<int32, int32> Steps = FindEasiestSteps(Layout, Params, Resource);
	for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
	{
		Layout.Rewards[Index].Quality = GetQuality(Layout, Params, Index, Steps, Resource);
	}
	for (FLevelBonusElevator& Elevator : Layout.BonusElevators)
	{
		const int32 Reward = Layout.Rewards.IndexOfByPredicate([&](const FLevelRewardSpot& Spot)
		{
			return Spot.Kind == ELevelRewardKind::Elevator && Layout.GetBlockAt(Spot.Cell) == Elevator.Block;
		});
		Elevator.Quality = Layout.Rewards.IsValidIndex(Reward) ? Layout.Rewards[Reward].Quality : Elevator.Quality;
	}
}
