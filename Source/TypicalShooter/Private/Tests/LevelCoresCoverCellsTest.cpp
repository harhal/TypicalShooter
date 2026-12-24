// Solid / Cover cells of a room core (CoreEditor R2): nobody walks through them, a core never cuts its arena apart, its
// Cover cells count towards the arena's cover share.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelCoresTestFixture.h"
#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Rooms/LevelRoomCores.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelRoomsTestFixture.h"

namespace LevelCoresCoverCellsTest
{
	bool Generate(const int32 Seed, FLevelRoomLayout& Layout)
	{
		return LevelRooms::Generate(LevelRoomsTest::MakeParams(), Seed, 10, Layout);
	}

	/** Arena cells walkers may stand on: no ramps or stairs. */
	TArray<FLevelCell> GetFloor(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		return Layout.Blocks[Arena].Cells.FilterByPredicate([&Layout](const FLevelCell& Cell) { return !Layout.IsRampCell(Cell) && !Layout.IsStairCell(Cell); });
	}

	/** Two cells of Arena that are no neighbours, if it has them. */
	bool FindApart(const FLevelRoomLayout& Layout, const int32 Arena, FLevelCell& A, FLevelCell& B)
	{
		const TArray<FLevelCell> Floor = GetFloor(Layout, Arena);
		for (const FLevelCell& First : Floor)
		{
			for (const FLevelCell& Second : Floor)
			{
				if (First.Layer == Second.Layer && UHhGridFunctions::GetHexDistance(First.Hex, Second.Hex) > 1)
				{
					A = First;
					B = Second;
					return true;
				}
			}
		}
		return false;
	}

	int32 CountCoverIn(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		return Layout.Covers.FilterByPredicate([&Layout, Arena](const FLevelCoverSpot& Spot) { return Layout.GetBlockAt(Spot.Cell) == Arena; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresCoverCellsTest, "TypicalShooter.LevelCores.CoverCells", LevelRoomsTest::Flags)
bool FLevelCoresCoverCellsTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoresCoverCellsTest;

	// Blocked cells are walked neither through nor to.
	{
		FLevelRoomLayout Layout;
		TestTrue(TEXT("Seed 1 generates"), Generate(1, Layout));
		int32 Checked = 0;
		for (int32 Arena = 0; Arena < Layout.Blocks.Num(); ++Arena)
		{
			FLevelCell A, B;
			if (!Layout.Blocks[Arena].IsArena() || Layout.Blocks[Arena].Ramps.Num() > 0 || !FindApart(Layout, Arena, A, B))
			{
				continue;
			}
			++Checked;
			TestTrue(TEXT("Nothing blocked: walkable"), LevelRooms::IsArenaWalkable(Layout, Arena));
			TSet<FLevelCell> AllBut(Layout.Blocks[Arena].Cells);
			AllBut.Remove(A);
			AllBut.Remove(B);
			TestFalse(TEXT("Two cells apart, the rest blocked: cut"), LevelRooms::IsArenaWalkable(Layout, Arena, AllBut));
			AllBut.Add(B);
			TestTrue(TEXT("One cell left: walkable"), LevelRooms::IsArenaWalkable(Layout, Arena, AllBut));
			TestTrue(TEXT("All blocked: walkable"), LevelRooms::IsArenaWalkable(Layout, Arena, TSet<FLevelCell>(Layout.Blocks[Arena].Cells)));
		}
		TestTrue(TEXT("Some arenas checked"), Checked > 0);
	}

	// A wall of three Solid cells never cuts an arena apart.
	{
		ALevelCoreTileActor* Wall = NewObject<ALevelCoreTileActor>();
		Wall->Cells = LevelCoresTest::MakeSolid({FHhAxialCoord(-1, 0), FHhAxialCoord(0, 0), FHhAxialCoord(1, 0)});
		const TArray<const ALevelCoreTileActor*> Cores = {Wall};
		int32 InArenas = 0;
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!Generate(Seed, Layout))
			{
				continue;
			}
			TArray<TArray<FLevelCoreCandidate>> Candidates;
			Candidates.Init({{0, 1.f}}, Layout.Blocks.Num());
			for (const FLevelCorePlacement& Placement : LevelRoomCores::Place(Layout, Cores, Candidates, FLevelCoreChances::All(1.f), Seed))
			{
				if (Layout.Blocks[Placement.Block].IsArena())
				{
					++InArenas;
					TestTrue(FString::Printf(TEXT("Seed %d block %d: the arena stays walkable"), Seed, Placement.Block),
						LevelRooms::IsArenaWalkable(Layout, Placement.Block, TSet<FLevelCell>(Placement.GetBlockingCells())));
				}
			}
		}
		TestTrue(TEXT("Walls stand in some arenas"), InArenas > 0);
	}

	// A core's Cover cells are part of the arena's cover share.
	{
		const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
		FLevelRoomLayout Layout;
		TestTrue(TEXT("Seed 2 generates"), Generate(2, Layout));
		int32 Checked = 0;
		for (int32 Arena = 0; Arena < Layout.Blocks.Num(); ++Arena)
		{
			const TArray<FLevelCell> Floor = Layout.Blocks[Arena].IsArena() ? GetFloor(Layout, Arena) : TArray<FLevelCell>();
			const int32 Cells = Layout.Blocks[Arena].Cells.Num();
			const int32 Target = FMath::Max(FMath::RoundToInt(Params.Cover.PerCell * Cells), FMath::CeilToInt(Params.Cover.MinPerCell * Cells));
			if (Floor.Num() < 4 || Target < 2)
			{
				continue;
			}
			++Checked;
			// Every floor cell but one is core cover: the share is reached before any piece.
			FLevelCellOccupancy Occupancy = LevelCellOccupancy::ClaimStructure(Layout);
			TArray<FLevelCell> CoreCover = Floor;
			CoreCover.Pop();
			Occupancy.Claim(CoreCover, ELevelTileRole::Core);
			Occupancy.MarkBlocked(CoreCover, true);
			TestEqual(TEXT("Counted as cover"), Occupancy.CountCover(Layout.Blocks[Arena].Cells), CoreCover.Num());
			LevelRooms::PlaceCover(Layout, Params.Cover, Occupancy);
			TestTrue(FString::Printf(TEXT("Block %d: no more cover than the share leaves"), Arena),
				CountCoverIn(Layout, Arena) <= FMath::Max(0, Target - CoreCover.Num()));
		}
		TestTrue(TEXT("Some arenas checked"), Checked > 0);
	}
	return true;
}

#endif
