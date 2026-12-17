#include "LevelGen/Rooms/LevelRoomPower.h"

#include "LevelGen/Rooms/LevelRoomCells.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleRoll.h"

namespace LevelRoomPowerImpl
{
	/** Rarity of a reward behind Puzzle before the way to it is known (LevelRewardRarity); an elevator's boss waits below. */
	int32 PuzzleQuality(const FLevelRoomsParams& Params, const int32 Base, const FArenaPuzzleSpec& Puzzle, const ELevelRewardKind Kind)
	{
		return Base + ArenaPuzzles::GetEffort(Puzzle, Params.PuzzleEfforts) + (Kind == ELevelRewardKind::Elevator ? Params.PuzzleEfforts.Boss : 0);
	}

	/** PowerMechanisms: its mechanisms on the arena's free cells (the first may fall back to Fallback); count = placed. */
	void AddPuzzleMechanisms(FLevelRoomLayout& Layout, FLevelArenaPuzzle& Puzzle, const int32 PuzzleIndex, const int32 Elevator,
		TArray<FLevelCell>& Spots, const FLevelCell& Fallback, FRandomStream& Random)
	{
		const int32 Wanted = FMath::Max(1, Puzzle.Spec.TriggerCount);
		int32 Placed = 0;
		for (; Placed < Wanted && (Placed == 0 || !Spots.IsEmpty()); ++Placed)
		{
			FLevelMechanismSpot& Mechanism = Layout.Mechanisms.AddDefaulted_GetRef();
			Mechanism.Cell = Spots.IsEmpty() ? Fallback : Spots[0];
			Mechanism.Elevator = Elevator;
			Mechanism.Puzzle = PuzzleIndex;
			if (!Spots.IsEmpty())
			{
				Spots.RemoveAt(0);
			}
		}
		Puzzle.Spec.TriggerCount = Placed;
	}

	/** The puzzle opening Reward, whose rarity rises from its block's base by the triggers that fit; triggers other than
	 * mechanisms are placed into tile slots by the builder (PuzzleSlots R7). */
	void AddPuzzle(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Reward, const FArenaPuzzleSpec& Spec, const int32 Elevator,
		TArray<FLevelCell>& Spots, const FLevelCell& Fallback, FRandomStream& Random)
	{
		const int32 Index = Layout.Puzzles.AddDefaulted();
		FLevelArenaPuzzle& Puzzle = Layout.Puzzles[Index];
		Puzzle.Block = Layout.Rewards[Reward].Block;
		Puzzle.Reward = Reward;
		Puzzle.Spec = Spec;
		if (ArenaPuzzles::GetTriggerKind(Spec.Kind) == EArenaTriggerKind::Mechanism)
		{
			AddPuzzleMechanisms(Layout, Puzzle, Index, Elevator, Spots, Fallback, Random);
		}
		FLevelRewardSpot& Spot = Layout.Rewards[Reward];
		Spot.Quality = PuzzleQuality(Params, Spot.Quality, Puzzle.Spec, Spot.Kind);
	}

	bool IsButtonPuzzle(const FArenaPuzzleSpec& Spec)
	{
		return ArenaPuzzles::GetTriggerKind(Spec.Kind) == EArenaTriggerKind::Button;
	}

	bool HasButtonPuzzle(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		return Layout.Puzzles.ContainsByPredicate([Arena](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Block == Arena && IsButtonPuzzle(Puzzle.Spec); });
	}

	FLevelCell GetBaseCell(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		const FLevelRewardSpot* Base = Layout.Rewards.FindByPredicate([Arena](const FLevelRewardSpot& Spot)
		{
			return Spot.Block == Arena && Spot.Kind == ELevelRewardKind::Base;
		});
		return Base ? Base->Cell : Layout.Blocks[Arena].Cells[0];
	}

	/** At most one button puzzle per arena (ArenaPuzzles R12): a later one takes targets / destructibles. A host that is no arena
	 *  (a corridor) has no encounter and no spawn points: no follow-up fight (BiomeSettings R6a). */
	FArenaPuzzleSpec RollPuzzle(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const ELevelRewardKind Kind,
		const int32 Arena, FRandomStream& Random)
	{
		FArenaPuzzleSpec Puzzle = ArenaPuzzles::Roll(Params.Puzzles, Kind, Random);
		if (IsButtonPuzzle(Puzzle) && HasButtonPuzzle(Layout, Arena))
		{
			Puzzle.Kind = ArenaPuzzles::WithoutButtons(Puzzle.Kind, Arena);
		}
		if (!Layout.Blocks[Arena].IsArena())
		{
			Puzzle.FollowUp = EArenaPuzzleFollowUp::None;
		}
		return Puzzle;
	}

	/** The mechanism of a bypass stands on the side the player comes from: the lower zone, the door's own cell. */
	void PowerBypass(FLevelRoomLayout& Layout, const int32 Door)
	{
		Layout.Doors[Door].State = ELevelDoorState::Mechanism;
		FLevelMechanismSpot& Mechanism = Layout.Mechanisms.AddDefaulted_GetRef();
		Mechanism.Cell = Layout.Doors[Door].Cell;
		Mechanism.Door = Door;
	}

	void PowerReward(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Reward, FRandomStream& Random)
	{
		const FLevelRewardSpot Spot = Layout.Rewards[Reward];
		const int32 Elevator = Spot.Kind == ELevelRewardKind::Elevator ? Layout.GetBlockAt(Spot.Cell) : INDEX_NONE;
		const FArenaPuzzleSpec Puzzle = RollPuzzle(Layout, Params, Spot.Kind, Spot.Block, Random);
		TArray<FLevelCell> Spots = LevelRoomCells::RankFree(Layout, Spot.Block, Random);
		AddPuzzle(Layout, Params, Reward, Puzzle, Elevator, Spots, GetBaseCell(Layout, Spot.Block), Random);
		for (FLevelBonusElevator& Item : Layout.BonusElevators)
		{
			Item.Quality = Item.Block == Elevator ? Layout.Rewards[Reward].Quality : Item.Quality;
		}
	}
}

void LevelRooms::PlacePower(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
{
	using namespace LevelRoomPowerImpl;
	for (int32 Door = 0; Door < Layout.Doors.Num(); ++Door)
	{
		if (Layout.Doors[Door].bBypass)
		{
			PowerBypass(Layout, Door);
		}
	}
	for (int32 Reward = 0; Reward < Layout.Rewards.Num(); ++Reward)
	{
		if (Layout.Rewards[Reward].Kind != ELevelRewardKind::Base)
		{
			PowerReward(Layout, Params, Reward, Random);
		}
	}
}
