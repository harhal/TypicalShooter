#include "LevelGen/Rooms/LevelRewardRarity.h"

#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"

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

	/** 0 without triggers: there is nothing to solve (TileStates R31). */
	int32 GetPuzzleEffort(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Puzzle)
	{
		const bool bSolvable = Layout.Puzzles.IsValidIndex(Puzzle) && !ArenaPuzzles::HasNoTriggers(Layout.Puzzles[Puzzle].Spec);
		return bSolvable ? ArenaPuzzles::GetEffort(Layout.Puzzles[Puzzle].Spec, Params.PuzzleEfforts) : 0;
	}

	/** The puzzle whose reward room is behind Door, INDEX_NONE if none. */
	int32 FindRoomPuzzle(const FLevelRoomLayout& Layout, const FLevelDoor& Door)
	{
		return Layout.Puzzles.IndexOfByPredicate([&](const FLevelArenaPuzzle& Puzzle)
		{
			if (!Layout.Rewards.IsValidIndex(Puzzle.Reward))
			{
				return false;
			}
			const FLevelRewardSpot& Reward = Layout.Rewards[Puzzle.Reward];
			return Reward.Kind == ELevelRewardKind::RewardRoom && Door.Joins(Puzzle.Block) && Door.Joins(Layout.GetBlockAt(Reward.Cell));
		});
	}

	/** Nothing to do with its element inside, else bring one; without power its puzzle comes first. */
	int32 GetMechanismEffort(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const FLevelMechanismSpot& Mechanism)
	{
		return Mechanism.bHolds ? 0 : Mechanism.Effort + GetPuzzleEffort(Layout, Params, Mechanism.PoweredBy);
	}

	/** Efforts of the mechanisms calling a bonus elevator (its block) besides its puzzle's own. */
	int32 GetElevatorMechanismEfforts(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Elevator)
	{
		int32 Efforts = 0;
		for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			Efforts += Mechanism.Elevator == Elevator && Mechanism.Puzzle == INDEX_NONE ? GetMechanismEffort(Layout, Params, Mechanism) : 0;
		}
		return Efforts;
	}
}

int32 LevelRewardRarity::GetDoorEffort(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 DoorIndex)
{
	using namespace LevelRewardRarityImpl;
	const FLevelDoor& Door = Layout.Doors[DoorIndex];
	const FLevelMechanismSpot* Mechanism = Layout.Mechanisms.FindByPredicate([DoorIndex](const FLevelMechanismSpot& Spot) { return Spot.Door == DoorIndex; });
	if (Mechanism)
	{
		return GetMechanismEffort(Layout, Params, *Mechanism);
	}
	if (Door.State != ELevelDoorState::RewardRoomWall)
	{
		return GetPuzzleEffort(Layout, Params, Layout.Puzzles.IndexOfByPredicate([DoorIndex](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Door == DoorIndex; }));
	}
	const int32 Puzzle = FindRoomPuzzle(Layout, Door);
	const bool bShotThrough = Puzzle == INDEX_NONE || ArenaPuzzles::HasNoTriggers(Layout.Puzzles[Puzzle].Spec);
	return bShotThrough ? Door.DestructibleEffort : GetPuzzleEffort(Layout, Params, Puzzle);
}

TMap<int32, int32> LevelRewardRarity::FindEasiestEfforts(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params)
{
	TMap<int32, int32> Efforts;
	if (!Layout.Blocks.IsValidIndex(Layout.Entrance))
	{
		return Efforts;
	}
	// Dijkstra over blocks: few blocks, so the open set is a plain array.
	Efforts.Add(Layout.Entrance, 0);
	TSet<int32> Done;
	TArray<int32> Open{Layout.Entrance};
	while (!Open.IsEmpty())
	{
		int32 Best = 0;
		for (int32 Index = 1; Index < Open.Num(); ++Index)
		{
			Best = Efforts[Open[Index]] < Efforts[Open[Best]] ? Index : Best;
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
			const int32 Cost = Efforts[Block] + GetDoorEffort(Layout, Params, DoorIndex);
			int32* Known = Efforts.Find(Next);
			if (!Known || Cost < *Known)
			{
				Efforts.Add(Next, Cost);
				Open.AddUnique(Next);
			}
		}
	}
	return Efforts;
}

int32 LevelRewardRarity::GetQuality(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 RewardIndex,
	const TMap<int32, int32>& Efforts)
{
	using namespace LevelRewardRarityImpl;
	const FLevelRewardSpot& Reward = Layout.Rewards[RewardIndex];
	const int32 Base = GetBaseQuality(Layout, Params, Reward.Block);
	switch (Reward.Kind)
	{
	case ELevelRewardKind::RewardRoom:
		// Its room's wall (the puzzle or a wall to shoot through) is on the way.
		return Base + Efforts.FindRef(Layout.GetBlockAt(Reward.Cell), Efforts.FindRef(Reward.Block));
	case ELevelRewardKind::Elevator:
		// Called by its puzzle or mechanisms, then its boss is to be beaten (TileStates R15).
		return Base + Efforts.FindRef(Reward.Block) + GetPuzzleEffort(Layout, Params, FindPuzzleOf(Layout, RewardIndex))
			+ GetElevatorMechanismEfforts(Layout, Params, Layout.GetBlockAt(Reward.Cell)) + Params.PuzzleEfforts.Boss;
	case ELevelRewardKind::Boss:
		return Base + Efforts.FindRef(Reward.Block) + Params.PuzzleEfforts.Boss;
	default:
		return Base + Efforts.FindRef(Reward.Block) + GetPuzzleEffort(Layout, Params, FindPuzzleOf(Layout, RewardIndex));
	}
}

void LevelRewardRarity::Apply(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params)
{
	const TMap<int32, int32> Efforts = FindEasiestEfforts(Layout, Params);
	for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
	{
		Layout.Rewards[Index].Quality = GetQuality(Layout, Params, Index, Efforts);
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
