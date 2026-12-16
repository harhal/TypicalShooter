#include "LevelGen/Rooms/LevelRoomRewards.h"

#include "LevelGen/Rooms/LevelRoomDoorStates.h"
#include "LevelGen/Rooms/LevelRoomShafts.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleRoll.h"
#include "TypicalShooter.h"

namespace LevelRoomRewardsImpl
{
	struct FRolls
	{
		bool bUpgraded = false;
		FArenaPuzzleSpec UpgradedPuzzle;
	};

	FRolls Roll(const FLevelRoomsParams& Params, const bool bBig, FRandomStream& Random)
	{
		const FLevelArenaBonusChances& Chances = bBig ? Params.BigArenaBonuses : Params.SmallArenaBonuses;
		FRolls Rolls;
		Rolls.bUpgraded = Random.FRand() < Chances.UpgradedReward;
		Rolls.UpgradedPuzzle = ArenaPuzzles::Roll(Params.Puzzles, ELevelRewardKind::Upgraded, Random);
		return Rolls;
	}

	bool IsDoorCell(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		return Layout.Doors.ContainsByPredicate([&Cell](const FLevelDoor& Door) { return Door.Cell == Cell || Door.GetOtherCell() == Cell; });
	}

	/** The arena's cells for rewards and mechanisms: inner cells first, cells at doors last, ties in random order. */
	TArray<FLevelCell> RankCells(const FLevelRoomLayout& Layout, const int32 Arena, FRandomStream& Random)
	{
		TArray<FLevelCell> Cells = Layout.Blocks[Arena].Cells;
		for (int32 Index = Cells.Num() - 1; Index > 0; --Index)
		{
			Cells.Swap(Index, Random.RandRange(0, Index));
		}
		// Nothing stands on a two layer arena's ramp (LevelGenerationRules A5).
		Cells.RemoveAll([&Layout](const FLevelCell& Cell) { return Layout.IsRampCell(Cell); });
		auto Score = [&Layout, Arena](const FLevelCell& Cell)
		{
			int32 Inner = 0;
			for (const FLevelCell& Neighbor : LevelCells::GetFaceNeighbors(Cell))
			{
				Inner += Layout.GetBlockAt(Neighbor) == Arena ? 1 : 0;
			}
			return Inner - (IsDoorCell(Layout, Cell) ? HexFaces::Num + 1 : 0);
		};
		Cells.StableSort([&Score](const FLevelCell& A, const FLevelCell& B) { return Score(A) > Score(B); });
		return Cells;
	}

	/** A one cell room of Kind on a free cell next to the arena, joined by a door in State; INDEX_NONE if no cell is free. */
	int32 AttachDeadEnd(FLevelRoomLayout& Layout, const int32 Arena, const ELevelRoomKind Kind, const ELevelDoorState State, FRandomStream& Random)
	{
		const int32 Block = LevelRooms::AttachBlock(Layout, Arena, Kind, 1, 1, Layout.Blocks[Arena].Zone, State, ELevelAttachDirs::Faces, Random);
		if (Block != INDEX_NONE)
		{
			Layout.Blocks[Block].Owner = Arena;
		}
		return Block;
	}

	int32 AddReward(FLevelRoomLayout& Layout, const FLevelCell& Cell, const int32 Arena, const ELevelRewardKind Kind, const int32 Quality)
	{
		return Layout.Rewards.Add({Cell, Arena, Kind, Quality});
	}

	/** Rarity of a reward behind Puzzle; a bonus elevator's boss waits below, so it counts as a boss (ArenaPuzzles R10). */
	int32 PuzzleQuality(const FLevelRoomsParams& Params, const int32 Base, const FArenaPuzzleSpec& Puzzle, const ELevelRewardKind Kind)
	{
		const EArenaPuzzleFollowUp FollowUp = Kind == ELevelRewardKind::Elevator ? EArenaPuzzleFollowUp::Boss : Puzzle.FollowUp;
		return Base + ArenaPuzzles::GetRewardStep(Puzzle.Kind, FollowUp, Params.RaritySteps.Puzzle); // the loot table clamps to its highest rarity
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
			Mechanism.KeyBlock = LevelRooms::PickKeyBlock(Layout, Layout.Blocks[Puzzle.Block].Zone, Random);
			if (!Spots.IsEmpty())
			{
				Spots.RemoveAt(0);
			}
		}
		Puzzle.Spec.TriggerCount = Placed;
	}

	/** The puzzle opening Reward; its triggers other than mechanisms are placed
	 * into tile slots by the builder (PuzzleSlots R7). */
	void AddPuzzle(FLevelRoomLayout& Layout, const int32 Reward, const FArenaPuzzleSpec& Spec, const int32 Elevator,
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
	}

	bool IsButtonPuzzle(const FArenaPuzzleSpec& Spec)
	{
		return ArenaPuzzles::GetTriggerKind(Spec.Kind) == EArenaTriggerKind::Button;
	}

	bool HasButtonPuzzle(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		return Layout.Puzzles.ContainsByPredicate([Arena](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Block == Arena && IsButtonPuzzle(Puzzle.Spec); });
	}

	void PlaceForArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Arena, FRandomStream& Random)
	{
		const bool bBig = Layout.Blocks[Arena].Kind == ELevelRoomKind::BigArena;
		const int32 Quality = bBig ? Params.BigArenaQuality : Params.SmallArenaQuality;
		const FRolls Rolls = Roll(Params, bBig, Random);
		TArray<FLevelCell> Spots = RankCells(Layout, Arena, Random);
		const FLevelCell BaseCell = Spots[0];
		AddReward(Layout, BaseCell, Arena, ELevelRewardKind::Base, Quality);
		Spots.RemoveAt(0);
		if (Rolls.bUpgraded && !Spots.IsEmpty())
		{
			const int32 Reward = AddReward(Layout, Spots[0], Arena, ELevelRewardKind::Upgraded,
				PuzzleQuality(Params, Quality, Rolls.UpgradedPuzzle, ELevelRewardKind::Upgraded));
			Spots.RemoveAt(0);
			AddPuzzle(Layout, Reward, Rolls.UpgradedPuzzle, INDEX_NONE, Spots, BaseCell, Random);
		}
	}

	/** The arena's ranked cells without rewards and mechanisms on them. */
	TArray<FLevelCell> FreeSpots(const FLevelRoomLayout& Layout, const int32 Arena, FRandomStream& Random)
	{
		TArray<FLevelCell> Spots = RankCells(Layout, Arena, Random);
		Spots.RemoveAll([&Layout](const FLevelCell& Cell)
		{
			return Layout.Rewards.ContainsByPredicate([&Cell](const FLevelRewardSpot& Spot) { return Spot.Cell == Cell; })
				|| Layout.Mechanisms.ContainsByPredicate([&Cell](const FLevelMechanismSpot& Spot) { return Spot.Cell == Cell; });
		});
		return Spots;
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

	/** Base reward quality of a block: a small arena's, else a big arena's (corridors / normal rooms too). */
	int32 GetBaseQuality(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Block)
	{
		return Layout.Blocks[Block].Kind == ELevelRoomKind::SmallArena ? Params.SmallArenaQuality : Params.BigArenaQuality;
	}

	/** A bonus elevator shaft next to Arena with its reward and puzzle; false if no free column touches the arena. */
	bool PlaceElevator(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Arena, FRandomStream& Random)
	{
		const FArenaPuzzleSpec Puzzle = RollPuzzle(Layout, Params, ELevelRewardKind::Elevator, Arena, Random);
		const int32 Elevator = LevelRooms::AttachShaft(Layout, Arena, ELevelRoomKind::BonusElevator, Layout.Blocks[Arena].Zone,
			ELevelDoorState::Elevator, Random);
		if (Elevator == INDEX_NONE)
		{
			return false;
		}
		Layout.Blocks[Elevator].Owner = Arena;
		const int32 Quality = PuzzleQuality(Params, GetBaseQuality(Layout, Params, Arena), Puzzle, ELevelRewardKind::Elevator);
		Layout.BonusElevators.Add({Elevator, Arena, Quality});
		const int32 Reward = AddReward(Layout, Layout.GetElevatorCell(Elevator), Arena, ELevelRewardKind::Elevator, Quality);
		TArray<FLevelCell> Spots = FreeSpots(Layout, Arena, Random);
		AddPuzzle(Layout, Reward, Puzzle, Elevator, Spots, GetBaseCell(Layout, Arena), Random);
		return true;
	}

	/** A reward room (one free cell next to Host, Secret door) with its reward and puzzle, both the host's; false if no cell
	 *  is free. */
	bool PlaceRewardRoom(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Host, FRandomStream& Random)
	{
		const FArenaPuzzleSpec Puzzle = RollPuzzle(Layout, Params, ELevelRewardKind::Secret, Host, Random);
		const int32 Room = AttachDeadEnd(Layout, Host, ELevelRoomKind::Secret, ELevelDoorState::Secret, Random);
		if (Room == INDEX_NONE)
		{
			return false;
		}
		const int32 Reward = AddReward(Layout, Layout.Blocks[Room].Cells[0], Host, ELevelRewardKind::Secret,
			PuzzleQuality(Params, GetBaseQuality(Layout, Params, Host), Puzzle, ELevelRewardKind::Secret));
		TArray<FLevelCell> Spots = FreeSpots(Layout, Host, Random);
		AddPuzzle(Layout, Reward, Puzzle, INDEX_NONE, Spots, GetBaseCell(Layout, Host), Random);
		return true;
	}

	/** Blocks taking reward rooms in turns; a block without a free cell next to it drops out. */
	struct FHostTurns
	{
		TArray<int32> Order;
		int32 Next = 0;

		bool TryPlace(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
		{
			while (!Order.IsEmpty())
			{
				Next %= Order.Num();
				if (PlaceRewardRoom(Layout, Params, Order[Next], Random))
				{
					++Next;
					return true;
				}
				Order.RemoveAt(Next);
			}
			return false;
		}
	};

	TArray<int32> GetSideHosts(const FLevelRoomLayout& Layout)
	{
		TArray<int32> Hosts;
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			const ELevelRoomKind Kind = Layout.Blocks[Block].Kind;
			// Reward rooms off corridors; arenas get theirs from the arena rewards (BiomeSettings R10).
			if (Kind == ELevelRoomKind::Corridor && !Layout.Blocks[Block].Cells.IsEmpty())
			{
				Hosts.Add(Block);
			}
		}
		return Hosts;
	}

	TArray<int32> Shuffled(TArray<int32> Order, FRandomStream& Random)
	{
		for (int32 Index = Order.Num() - 1; Index > 0; --Index)
		{
			Order.Swap(Index, Random.RandRange(0, Index));
		}
		return Order;
	}

	/** RewardRoomCount reward rooms (A6, A7): each off a corridor / normal room with SideRewardRoomShare, else off an arena
	 *  (the other kind when one has no room); blocks of a kind take turns in random order. */
	void PlaceRewardRooms(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const TArray<int32>& Arenas, FRandomStream& Random)
	{
		const int32 Wanted = Params.RewardRoomCount.Roll(Random);
		FHostTurns ArenaTurns{Shuffled(Arenas, Random)};
		FHostTurns SideTurns{Shuffled(GetSideHosts(Layout), Random)};
		int32 Placed = 0;
		for (; Placed < Wanted; ++Placed)
		{
			const bool bSide = Random.FRand() < Params.SideRewardRoomShare;
			FHostTurns& First = bSide ? SideTurns : ArenaTurns;
			FHostTurns& Second = bSide ? ArenaTurns : SideTurns;
			if (!First.TryPlace(Layout, Params, Random) && !Second.TryPlace(Layout, Params, Random))
			{
				break;
			}
		}
		if (Placed < Wanted)
		{
			UE_LOG(LogTypicalShooter, Log, TEXT("Room level seed %d: %d of %d reward rooms fit"), Layout.Seed, Placed, Wanted);
		}
	}

	/** BonusElevatorCount elevators at arenas in random order, at most one per arena (LevelGenerationRules A6). */
	void PlaceElevators(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const TArray<int32>& Arenas, FRandomStream& Random)
	{
		const int32 Wanted = Params.BonusElevatorCount.Roll(Random);
		const TArray<int32> Order = Shuffled(Arenas, Random);
		int32 Placed = 0;
		for (int32 Index = 0; Index < Order.Num() && Placed < Wanted; ++Index)
		{
			Placed += PlaceElevator(Layout, Params, Order[Index], Random) ? 1 : 0;
		}
		if (Placed < Wanted)
		{
			// Log, not Warning: a short level is valid, and automation treats warnings as failures.
			UE_LOG(LogTypicalShooter, Log, TEXT("Room level seed %d: %d of %d bonus elevators fit"), Layout.Seed, Placed, Wanted);
		}
	}
}

namespace LevelRooms
{
	void PlaceArenaRewards(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		TArray<int32> Arenas;
		const int32 BlockCount = Layout.Blocks.Num();
		for (int32 Arena = 0; Arena < BlockCount; ++Arena)
		{
			if (Layout.Blocks[Arena].IsArena() && !Layout.Blocks[Arena].Cells.IsEmpty())
			{
				Arenas.Add(Arena);
				LevelRoomRewardsImpl::PlaceForArena(Layout, Params, Arena, Random);
			}
		}
		LevelRoomRewardsImpl::PlaceElevators(Layout, Params, Arenas, Random);
		LevelRoomRewardsImpl::PlaceRewardRooms(Layout, Params, Arenas, Random);
	}
}
