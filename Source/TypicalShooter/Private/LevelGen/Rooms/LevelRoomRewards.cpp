#include "LevelGen/Rooms/LevelRoomRewards.h"

#include "LevelGen/Rooms/LevelRoomDoorStates.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"

namespace LevelRoomRewardsImpl
{
	struct FRolls
	{
		bool bUpgraded = false;
		bool bSecret = false;
		bool bElevator = false;
		int32 UpgradedStep = 0;
		int32 SecretStep = 0;
		int32 ElevatorStep = 0;
	};

	FRolls Roll(const FLevelRoomsParams& Params, const bool bBig, FRandomStream& Random)
	{
		const FLevelArenaBonusChances& Chances = bBig ? Params.BigArenaBonuses : Params.SmallArenaBonuses;
		FRolls Rolls;
		Rolls.bUpgraded = Random.FRand() < Chances.UpgradedReward;
		Rolls.bSecret = Random.FRand() < Chances.SecretRoom;
		Rolls.bElevator = Random.FRand() < Chances.BonusElevator;
		Rolls.UpgradedStep = Params.BonusQualityStep.Roll(Random);
		Rolls.SecretStep = Params.BonusQualityStep.Roll(Random);
		Rolls.ElevatorStep = Params.ElevatorQualityStep.Roll(Random);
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

	void AddReward(FLevelRoomLayout& Layout, const FLevelCell& Cell, const int32 Arena, const ELevelRewardKind Kind, const int32 Quality)
	{
		Layout.Rewards.Add({Cell, Arena, Kind, Quality});
	}

	void AddElevatorMechanisms(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Arena, const int32 Elevator,
		const int32 Step, TArray<FLevelCell>& Spots, const FLevelCell& Fallback, FRandomStream& Random)
	{
		const TArray<int32>& ByStep = Params.ElevatorMechanismsByStep;
		const int32 Wanted = ByStep.IsEmpty() ? 1 : FMath::Max(1, ByStep[FMath::Clamp(Step, 0, ByStep.Num() - 1)]);
		for (int32 Index = 0; Index < Wanted && (Index == 0 || !Spots.IsEmpty()); ++Index)
		{
			FLevelMechanismSpot& Mechanism = Layout.Mechanisms.AddDefaulted_GetRef();
			Mechanism.Cell = Spots.IsEmpty() ? Fallback : Spots[0];
			Mechanism.Elevator = Elevator;
			Mechanism.KeyBlock = LevelRooms::PickKeyBlock(Layout, Layout.Blocks[Arena].Zone, Random);
			if (!Spots.IsEmpty())
			{
				Spots.RemoveAt(0);
			}
		}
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
			AddReward(Layout, Spots[0], Arena, ELevelRewardKind::Upgraded, Quality + Rolls.UpgradedStep);
			Spots.RemoveAt(0);
		}
		if (Rolls.bSecret)
		{
			const int32 Secret = AttachDeadEnd(Layout, Arena, ELevelRoomKind::Secret, ELevelDoorState::Secret, Random);
			if (Secret != INDEX_NONE)
			{
				AddReward(Layout, Layout.Blocks[Secret].Cells[0], Arena, ELevelRewardKind::Secret, Quality + Rolls.SecretStep);
			}
		}
		if (Rolls.bElevator)
		{
			const int32 Elevator = AttachDeadEnd(Layout, Arena, ELevelRoomKind::BonusElevator, ELevelDoorState::Elevator, Random);
			if (Elevator != INDEX_NONE)
			{
				const int32 ElevatorQuality = Quality + Rolls.ElevatorStep;
				Layout.BonusElevators.Add({Elevator, Arena, ElevatorQuality, Rolls.ElevatorStep >= Params.ElevatorExtraWaveStep});
				AddReward(Layout, Layout.Blocks[Elevator].Cells[0], Arena, ELevelRewardKind::Elevator, ElevatorQuality);
				AddElevatorMechanisms(Layout, Params, Arena, Elevator, Rolls.ElevatorStep, Spots, BaseCell, Random);
			}
		}
	}
}

namespace LevelRooms
{
	void PlaceArenaRewards(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, FRandomStream& Random)
	{
		const int32 BlockCount = Layout.Blocks.Num();
		for (int32 Arena = 0; Arena < BlockCount; ++Arena)
		{
			if (Layout.Blocks[Arena].IsArena() && !Layout.Blocks[Arena].Cells.IsEmpty())
			{
				LevelRoomRewardsImpl::PlaceForArena(Layout, Params, Arena, Random);
			}
		}
	}
}
