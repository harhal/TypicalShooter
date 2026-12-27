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

	/** A puzzle that opens a way or powers a mechanism: no mechanisms among its triggers, they would be a second way to the same. */
	int32 AddAccessPuzzle(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Block, FRandomStream& Random)
	{
		FArenaPuzzleSpec Spec = RollPuzzle(Layout, Params, ELevelRewardKind::RewardRoom, Block, Random);
		if (ArenaPuzzles::GetTriggerKind(Spec.Kind) == EArenaTriggerKind::Mechanism)
		{
			Spec.Kind = EArenaPuzzleKind::DestroyAllObjects;
		}
		const int32 Index = Layout.Puzzles.AddDefaulted();
		Layout.Puzzles[Index].Block = Block;
		Layout.Puzzles[Index].Spec = Spec;
		return Index;
	}

	FLevelMechanismSpot& AddMechanism(FLevelRoomLayout& Layout, const FLevelCell& Cell, const int32 Door)
	{
		FLevelMechanismSpot& Mechanism = Layout.Mechanisms.AddDefaulted_GetRef();
		Mechanism.Cell = Cell;
		Mechanism.Door = Door;
		Mechanism.bHolds = true;
		return Mechanism;
	}

	/** The door's cell on Block's side. */
	FLevelCell GetSide(const FLevelRoomLayout& Layout, const int32 Door, const int32 Block)
	{
		const FLevelDoor& Item = Layout.Doors[Door];
		return Item.BlockA == Block ? Item.Cell : Item.GetOtherCell();
	}

	/** The door's own cell is on the side the player comes from: the lower zone. */
	void PowerBypass(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Door, FRandomStream& Random)
	{
		Layout.Doors[Door].State = ELevelDoorState::Mechanism;
		if (Random.FRand() < Params.Power.BypassMechanismShare)
		{
			AddMechanism(Layout, Layout.Doors[Door].Cell, Door);
			return;
		}
		const int32 Puzzle = AddAccessPuzzle(Layout, Params, Layout.Doors[Door].BlockA, Random);
		Layout.Puzzles[Puzzle].Door = Door;
	}

	void AddRewardPuzzle(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Reward, const int32 Elevator, FRandomStream& Random)
	{
		const FLevelRewardSpot Spot = Layout.Rewards[Reward];
		const FArenaPuzzleSpec Puzzle = RollPuzzle(Layout, Params, Spot.Kind, Spot.Block, Random);
		TArray<FLevelCell> Spots = LevelRoomCells::RankFree(Layout, Spot.Block, Random);
		AddPuzzle(Layout, Params, Reward, Puzzle, Elevator, Spots, GetBaseCell(Layout, Spot.Block), Random);
		for (FLevelBonusElevator& Item : Layout.BonusElevators)
		{
			Item.Quality = Item.Block == Elevator ? Layout.Rewards[Reward].Quality : Item.Quality;
		}
	}

	void PowerReward(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Reward, FRandomStream& Random)
	{
		const FLevelRewardSpot& Spot = Layout.Rewards[Reward];
		const int32 Room = Layout.GetBlockAt(Spot.Cell);
		const int32 Elevator = Spot.Kind == ELevelRewardKind::Elevator ? Room : INDEX_NONE;
		if (Spot.Kind != ELevelRewardKind::Upgraded && Random.FRand() < Params.Power.RewardMechanismShare)
		{
			const int32 Door = Layout.FindDoor(Room, Spot.Block);
			AddMechanism(Layout, GetSide(Layout, Door, Spot.Block), Door).Elevator = Elevator;
			return;
		}
		AddRewardPuzzle(Layout, Params, Reward, Elevator, Random);
	}

	/** Only a door between two blocks of one layer that nothing locks; the shafts' doors stay as they are. */
	bool IsPlainDoor(const FLevelRoomLayout& Layout, const FLevelDoor& Door)
	{
		const bool bPlain = Door.State == ELevelDoorState::Open || Door.State == ELevelDoorState::Unlocked;
		return bPlain && !LevelCells::IsVertical(Door.Dir) && !Door.Joins(Layout.Entrance) && !Door.Joins(Layout.MainExit);
	}

	/** The players come back from the boss arena to the main exit with the key card (BossArena R3): the doors of its zone never shut. */
	bool IsWayBack(const FLevelRoomLayout& Layout, const FLevelDoor& Door)
	{
		const int32 LastZone = Layout.Blocks[Layout.BossArena].Zone;
		return Layout.Blocks[Door.BlockA].Zone == LastZone && Layout.Blocks[Door.BlockB].Zone == LastZone;
	}

	void PowerMainRoute(FLevelRoomLayout& Layout, const float Share, FRandomStream& Random)
	{
		for (int32 Index = 1; Index < Layout.MainRoute.Num(); ++Index)
		{
			const int32 Door = Layout.FindDoor(Layout.MainRoute[Index - 1], Layout.MainRoute[Index]);
			if (IsPlainDoor(Layout, Layout.Doors[Door]) && !IsWayBack(Layout, Layout.Doors[Door]) && Random.FRand() < Share)
			{
				// Behind the door: taking the element shuts only the way back (TileStates R30a).
				Layout.Doors[Door].State = ELevelDoorState::Unlocked;
				Layout.Doors[Door].bHeldOpen = true;
				AddMechanism(Layout, GetSide(Layout, Door, Layout.MainRoute[Index]), Door);
			}
		}
	}

	/** Base rewards and the boss's come with their fight. */
	bool TakesSource(const ELevelRewardKind Kind)
	{
		return Kind != ELevelRewardKind::Base && Kind != ELevelRewardKind::Boss;
	}

	/** A source of a branch: no trigger of a puzzle, not at a door of the main route. */
	bool IsOnBranch(const FLevelRoomLayout& Layout, const FLevelMechanismSpot& Spot)
	{
		return Spot.Puzzle == INDEX_NONE && !Layout.Doors[Spot.Door].bHeldOpen;
	}
}

void LevelRooms::PlacePower(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
{
	using namespace LevelRoomPowerImpl;
	PowerMainRoute(Layout, Params.Power.MainRouteShare, Random);
	for (int32 Door = 0; Door < Layout.Doors.Num(); ++Door)
	{
		if (Layout.Doors[Door].bBypass && Random.FRand() < Params.Power.BranchShare)
		{
			PowerBypass(Layout, Params, Door, Random);
		}
	}
	for (int32 Reward = 0; Reward < Layout.Rewards.Num(); ++Reward)
	{
		if (TakesSource(Layout.Rewards[Reward].Kind) && Random.FRand() < Params.Power.BranchShare)
		{
			PowerReward(Layout, Params, Reward, Random);
		}
	}
}

void LevelRooms::RemoveElements(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
{
	for (FLevelMechanismSpot& Spot : Layout.Mechanisms)
	{
		if (LevelRoomPowerImpl::IsOnBranch(Layout, Spot) && Random.FRand() < Params.Power.EmptyShare)
		{
			Spot.bHolds = false;
		}
	}
}

void LevelRooms::UnpowerMechanisms(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
{
	for (FLevelMechanismSpot& Spot : Layout.Mechanisms)
	{
		if (LevelRoomPowerImpl::IsOnBranch(Layout, Spot) && Random.FRand() < Params.Power.UnpoweredShare)
		{
			Spot.PoweredBy = LevelRoomPowerImpl::AddAccessPuzzle(Layout, Params, Layout.GetBlockAt(Spot.Cell), Random);
		}
	}
}
