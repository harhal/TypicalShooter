#include "LevelGen/Rooms/LevelRoomRewards.h"

#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelRoomCells.h"
#include "LevelGen/Rooms/LevelRoomShafts.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "TypicalShooter.h"

namespace LevelRoomRewardsImpl
{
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

	void PlaceForArena(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Arena, FRandomStream& Random)
	{
		const bool bBig = Layout.Blocks[Arena].Kind == ELevelRoomKind::BigArena;
		const int32 Quality = bBig ? Params.BigArenaQuality : Params.SmallArenaQuality;
		const bool bUpgraded = Random.FRand() < (bBig ? Params.BigArenaBonuses : Params.SmallArenaBonuses).UpgradedReward;
		const TArray<FLevelCell> Spots = LevelRoomCells::Rank(Layout, Arena, Random);
		AddReward(Layout, Spots[0], Arena, ELevelRewardKind::Base, Quality);
		if (bUpgraded && Spots.Num() > 1)
		{
			AddReward(Layout, Spots[1], Arena, ELevelRewardKind::Upgraded, Quality);
		}
	}

	/** Base reward quality of a block: a small arena's, else a big arena's (corridors / normal rooms too). */
	int32 GetBaseQuality(const FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Block)
	{
		return Layout.Blocks[Block].Kind == ELevelRoomKind::SmallArena ? Params.SmallArenaQuality : Params.BigArenaQuality;
	}

	/** A bonus elevator shaft next to Arena with its reward; false if no free column touches the arena. */
	bool PlaceElevator(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Arena, FRandomStream& Random)
	{
		const int32 Elevator = LevelRooms::AttachShaft(Layout, Arena, ELevelRoomKind::BonusElevator, Layout.Blocks[Arena].Zone,
			ELevelDoorState::Elevator, Random);
		if (Elevator == INDEX_NONE)
		{
			return false;
		}
		Layout.Blocks[Elevator].Owner = Arena;
		const int32 Quality = GetBaseQuality(Layout, Params, Arena);
		AddReward(Layout, Layout.GetElevatorCell(Elevator), Arena, ELevelRewardKind::Elevator, Quality);
		Layout.BonusElevators.Add({Elevator, Arena, Quality});
		return true;
	}

	/** A reward room (one free cell next to Host, RewardRoomWall door) with its reward, the host's; false if no cell
	 *  is free. */
	bool PlaceRewardRoom(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params, const int32 Host, FRandomStream& Random)
	{
		const int32 Room = AttachDeadEnd(Layout, Host, ELevelRoomKind::RewardRoom, ELevelDoorState::RewardRoomWall, Random);
		if (Room == INDEX_NONE)
		{
			return false;
		}
		AddReward(Layout, Layout.Blocks[Room].Cells[0], Host, ELevelRewardKind::RewardRoom, GetBaseQuality(Layout, Params, Host));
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
			// The boss arena has only its boss's (BossArena R2).
			if (Layout.Blocks[Arena].IsArena() && Arena != Layout.BossArena && !Layout.Blocks[Arena].Cells.IsEmpty())
			{
				Arenas.Add(Arena);
				LevelRoomRewardsImpl::PlaceForArena(Layout, Params, Arena, Random);
			}
		}
		LevelRoomRewardsImpl::PlaceElevators(Layout, Params, Arenas, Random);
		LevelRoomRewardsImpl::PlaceRewardRooms(Layout, Params, Arenas, Random);
		if (Layout.Blocks.IsValidIndex(Layout.BossArena))
		{
			FRandomStream BossRandom = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomBossReward);
			LevelRoomRewardsImpl::AddReward(Layout, LevelRoomCells::Rank(Layout, Layout.BossArena, BossRandom)[0], Layout.BossArena,
				ELevelRewardKind::Boss, Params.BigArenaQuality);
		}
	}
}
