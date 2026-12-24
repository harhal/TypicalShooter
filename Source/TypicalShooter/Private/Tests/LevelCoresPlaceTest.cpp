// Tests for placing room cores in a generated level (LevelGenerationRules B1, B2): each room's candidates come from its
// style's tile set (BiomeSettings); here the test hands them out by room kind, as the styles would.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelCoresTestFixture.h"
#include "Algo/AllOf.h"
#include "LevelGen/Rooms/LevelRoomCores.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomShapes.h"
#include "CoreTestContent.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelRoomsTestFixture.h"

namespace LevelCoresPlaceTest
{
	ALevelCoreTileActor* MakeCore(const TArray<FHhAxialCoord>& Footprint, const bool bDoors, UClass* Class = ALevelCoreTileActor::StaticClass())
	{
		ALevelCoreTileActor* Core = NewObject<ALevelCoreTileActor>(GetTransientPackage(), Class);
		Core->Cells = LevelCoresTest::MakeSolid(Footprint);
		Core->bAllowsDoorCells = bDoors;
		return Core;
	}

	struct FCores
	{
		TArray<const ALevelCoreTileActor*> List;
		/** The room kinds whose style lists each core (empty = every style) and its weight there. */
		TArray<TArray<ELevelRoomKind>> Kinds;
		TArray<float> Weights;

		void Add(const TArray<ELevelRoomKind>& InKinds, const TArray<FHhAxialCoord>& Footprint, const bool bDoors, const float Weight = 1.f)
		{
			List.Add(MakeCore(Footprint, bDoors));
			Kinds.Add(InKinds);
			Weights.Add(Weight);
		}

		FCores()
		{
			const FHhAxialCoord O(0, 0);
			Add({ELevelRoomKind::BigArena}, {O, FHhAxialCoord(1, 0), FHhAxialCoord(1, -1)}, false);  // 0: hall
			Add({ELevelRoomKind::BigArena}, {O, FHhAxialCoord(1, 0)}, false);                        // 1: ritual
			Add({ELevelRoomKind::SmallArena}, {O, FHhAxialCoord(1, 0)}, false);                      // 2: accounting
			Add({ELevelRoomKind::Shop}, {}, true);                                                    // 3: counter
			Add({ELevelRoomKind::RewardRoom}, {}, true);                                                  // 4: pedestal
			// Its class's reward point spares the room's reward a tile (TileOccupancy R4).
			List[4] = MakeCore({}, true, CoreTestContent::GetPrefab(TEXT("Pedestal")));
			Add({ELevelRoomKind::BigArena}, {O}, false, 0.f);                                         // 5: weight 0
			Add({}, {O}, true);                                                                       // 6: every style
		}

		bool IsListedFor(const int32 Core, const ELevelRoomKind Kind) const
		{
			return Kinds[Core].IsEmpty() || Kinds[Core].Contains(Kind);
		}

		/** Every block's candidates: the cores its kind's style lists, corridors and shafts included (Place skips them). */
		TArray<TArray<FLevelCoreCandidate>> GetCandidates(const FLevelRoomLayout& Layout) const
		{
			TArray<TArray<FLevelCoreCandidate>> Result;
			for (const FLevelBlock& Block : Layout.Blocks)
			{
				TArray<FLevelCoreCandidate>& BlockCandidates = Result.AddDefaulted_GetRef();
				for (int32 Core = 0; Core < List.Num(); ++Core)
				{
					if (IsListedFor(Core, Block.Kind))
					{
						BlockCandidates.Add({Core, Weights[Core]});
					}
				}
			}
			return Result;
		}

		TArray<FLevelCorePlacement> Place(const FLevelRoomLayout& Layout, const float Chance, const int32 Seed) const
		{
			return LevelRoomCores::Place(Layout, List, GetCandidates(Layout), FLevelCoreChances::All(Chance), Seed);
		}
	};

	bool Generate(const int32 Seed, FLevelRoomLayout& Layout)
	{
		FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
		LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::OneLayer, ELevelRoomHeight::TwoLayer});
		return LevelRooms::Generate(Params, Seed, 10, Layout);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresPlaceTest, "TypicalShooter.LevelCores.Place", LevelRoomsTest::Flags)
bool FLevelCoresPlaceTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoresPlaceTest;
	const FCores Cores;
	int32 Rooms = 0;
	int32 Placed = 0;
	TSet<int32> UsedCores;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!TestTrue(FString::Printf(TEXT("Seed %d generates"), Seed), Generate(Seed, Layout)))
		{
			continue;
		}
		const TArray<FLevelCorePlacement> Placements = Cores.Place(Layout, 1.f, Seed);
		TSet<int32> Blocks;
		for (const FLevelCorePlacement& Placement : Placements)
		{
			const FString What = FString::Printf(TEXT("Seed %d block %d"), Seed, Placement.Block);
			const FLevelBlock& Block = Layout.Blocks[Placement.Block];
			const ALevelCoreTileActor& Core = *Cores.List[Placement.Core];
			UsedCores.Add(Placement.Core);
			TestFalse(What + TEXT(": one core per room"), Blocks.Contains(Placement.Block));
			Blocks.Add(Placement.Block);
			TestTrue(What + TEXT(": a core its style lists"), Cores.IsListedFor(Placement.Core, Block.Kind));
			if (Block.Kind == ELevelRoomKind::Shop)
			{
				const ELevelCellDir Back = LevelCells::FromIndex(Placement.Rotation);
				TestFalse(What + TEXT(": the shop's tile has its back at a wall"), Block.Cells.Contains(LevelCells::GetNeighbor(Placement.Anchor, Back)));
				for (const FLevelDoor& Door : Layout.Doors)
				{
					const FLevelCell Outside = Door.Cell == Placement.Anchor ? Door.GetOtherCell() : Door.Cell;
					const bool bHere = Door.Cell == Placement.Anchor || Door.GetOtherCell() == Placement.Anchor;
					for (const int32 Side : {-1, 0, 1})
					{
						TestFalse(What + TEXT(": ... away from the door"), bHere && LevelCells::GetNeighbor(Placement.Anchor, LevelCells::Turn(Back, Side)) == Outside);
					}
				}
			}
			TestTrue(What + TEXT(": cells = the footprint at its place"), Placement.Cells == Core.GetCells(Placement.Anchor, Placement.Rotation));
			TestTrue(What + TEXT(": footprint on the room's floor"), Algo::AllOf(Placement.Cells, [&](const FLevelCell& Cell)
			{
				return Layout.GetBlockAt(Cell) == Placement.Block && !Layout.IsRampCell(Cell) && !Layout.IsStairCell(Cell)
					&& Cell.Layer == Placement.Anchor.Layer && (Core.bAllowsDoorCells || !Layout.HasDoorAt(Cell));
			}));
		}
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			const ELevelRoomKind Kind = Layout.Blocks[Block].Kind;
			if (Layout.Blocks[Block].IsCorridor() || Layout.Blocks[Block].IsShaft())
			{
				TestFalse(FString::Printf(TEXT("Seed %d block %d: no core in corridors and shafts"), Seed, Block), Blocks.Contains(Block));
				continue;
			}
			++Rooms;
			Placed += Blocks.Contains(Block) ? 1 : 0;
			if (Kind == ELevelRoomKind::Shop || Kind == ELevelRoomKind::RewardRoom)
			{
				// A reward the core has no point for keeps a cell for its tile (TileOccupancy R4).
				const int32 Points = Kind == ELevelRoomKind::Shop ? 0 : 1;
				const int32 Rewards = Layout.Rewards.FilterByPredicate([&](const FLevelRewardSpot& Spot)
				{
					return Spot.Kind != ELevelRewardKind::Elevator && Layout.GetBlockAt(Spot.Cell) == Block;
				}).Num();
				const int32 Floor = Layout.Blocks[Block].Cells.FilterByPredicate([&](const FLevelCell& Cell)
				{
					return !Layout.IsRampCell(Cell) && !Layout.IsStairCell(Cell);
				}).Num();
				TestEqual(FString::Printf(TEXT("Seed %d block %d: a one cell core allowing doors fits when the reward tiles have their cells"), Seed, Block),
					Blocks.Contains(Block), Floor - 1 >= FMath::Max(0, Rewards - Points));
			}
		}

		TArray<FLevelCorePlacement> Again = Cores.Place(Layout, 1.f, Seed);
		TestTrue(FString::Printf(TEXT("Seed %d: same pick again"), Seed), Again.Num() == Placements.Num()
			&& Algo::AllOf(Placements, [&Again](const FLevelCorePlacement& P) { return Again.ContainsByPredicate([&P](const FLevelCorePlacement& A)
				{ return A.Block == P.Block && A.Core == P.Core && A.Anchor == P.Anchor && A.Rotation == P.Rotation; }); }));
		TestTrue(FString::Printf(TEXT("Seed %d: chance 0 = no cores but the shop's tile"), Seed),
			Algo::AllOf(Cores.Place(Layout, 0.f, Seed), [&Layout](const FLevelCorePlacement& P) { return Layout.Blocks[P.Block].Kind == ELevelRoomKind::Shop; }));
	}
	TestTrue(FString::Printf(TEXT("Most rooms get a core at chance 1 (%d of %d)"), Placed, Rooms), Placed * 4 >= Rooms * 3);
	for (const int32 Core : {0, 1, 2, 3, 4, 6})
	{
		TestTrue(FString::Printf(TEXT("Core %d is used"), Core), UsedCores.Contains(Core));
	}
	TestFalse(TEXT("A core of weight 0 never"), UsedCores.Contains(5));

	// No cores at all, or one too big for any room: rooms simply have none.
	FLevelRoomLayout Layout;
	Generate(3, Layout);
	TestTrue(TEXT("No cores: no placements"), LevelRoomCores::Place(Layout, {}, {}, FLevelCoreChances::All(1.f), 3).IsEmpty());
	TArray<FHhAxialCoord> Huge;
	for (int32 Q = -6; Q <= 6; ++Q)
	{
		Huge.Add(FHhAxialCoord(Q, 0));
	}
	const ALevelCoreTileActor* TooBig = MakeCore(Huge, true);
	TArray<TArray<FLevelCoreCandidate>> Everywhere;
	Everywhere.Init({{0, 1.f}}, Layout.Blocks.Num());
	TestTrue(TEXT("A core too big fits nowhere"), LevelRoomCores::Place(Layout, {TooBig}, Everywhere, FLevelCoreChances::All(1.f), 3).IsEmpty());
	return true;
}

#endif
