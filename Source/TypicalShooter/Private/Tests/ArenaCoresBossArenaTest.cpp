// Tests of putting the boss arena into the plan first (ArenaCores R1, R3, R13, R14).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/AllOf.h"
#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelRoomBossPlace.h"
#include "LevelGen/Rooms/LevelRoomShafts.h"
#include "Tests/LevelRoomsTestFixture.h"

namespace ArenaCoresBossArenaTest
{
	/** A hex of 19 cells, three pillars in it. */
	FLevelArenaStyleOption MakeStyle(const ELevelRoomHeight Height = ELevelRoomHeight::OneLayer)
	{
		FLevelArenaCoreOption Core;
		Core.Entry = 2;
		Core.Weight = 1.f;
		const FHhAxialCoord Middle(0, 0);
		for (int32 Q = -2; Q <= 2; ++Q)
		{
			for (int32 R = -2; R <= 2; ++R)
			{
				const FHhAxialCoord Offset(Q, R);
				if (UHhGridFunctions::GetHexDistance(Offset, Middle) <= 2)
				{
					const bool bPillar = Offset == FHhAxialCoord(1, 0) || Offset == FHhAxialCoord(-1, 1) || Offset == FHhAxialCoord(0, -1);
					Core.Cells.Add({Offset, bPillar ? ELevelTileCellRole::Cover : ELevelTileCellRole::Free});
				}
			}
		}
		FLevelArenaStyleOption Style;
		Style.Height = Height;
		Style.Cores = {Core};
		return Style;
	}

	FLevelRoomLayout MakeEntrance(const FLevelRoomsParams& Params, const FHhAxialCoord& Hex)
	{
		FLevelRoomLayout Layout;
		Layout.Space.Radius = Params.Radius;
		Layout.Space.LayerCount = Params.LayerCount;
		Layout.Entrance = Layout.AddBlock(ELevelRoomKind::Entrance, LevelRooms::MakeShaftColumn(Layout, Hex), 0);
		return Layout;
	}

	/** The best any place of the core could do. */
	int32 FindBestDistance(const FLevelRoomLayout& Layout, const TArray<FLevelTileCell>& Core)
	{
		int32 Best = INDEX_NONE;
		for (const FLevelCell& Anchor : Layout.Space.GetCells())
		{
			TArray<FLevelCell> Cells;
			for (const FLevelPlacedTileCell& Placed : LevelTileCells::Place(Core, Anchor, 0))
			{
				Cells.Add(Placed.Cell);
			}
			if (Algo::AllOf(Cells, [&Layout](const FLevelCell& Cell) { return Layout.IsFree(Cell); }))
			{
				Best = FMath::Max(Best, LevelRooms::GetDistanceToEntrance(Layout, Cells));
			}
		}
		return Best;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresBossArenaFarthestTest, "TypicalShooter.ArenaCores.BossArena.FarthestFromTheEntrance", LevelRoomsTest::Flags)
bool FArenaCoresBossArenaFarthestTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresBossArenaTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.BossArenaStyle = MakeStyle();
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		const FString What = FString::Printf(TEXT("Seed %d: "), Seed);
		FLevelRoomLayout Layout = MakeEntrance(Params, FHhAxialCoord(Seed % Params.Radius, 0));
		const int32 Best = FindBestDistance(Layout, Params.BossArenaStyle.Cores[0].Cells);
		FRandomStream Random(Seed);
		const int32 Arena = LevelRooms::PlaceBossArena(Layout, Params, Random);
		if (!TestTrue(What + TEXT("placed"), Arena != INDEX_NONE))
		{
			return false;
		}
		const FLevelBlock& Block = Layout.Blocks[Arena];
		TestEqual(What + TEXT("nowhere farther"), LevelRooms::GetDistanceToEntrance(Layout, Block.Cells), Best);
		TestEqual(What + TEXT("the core's cells"), Block.Cells.Num(), 19);
		TestEqual(What + TEXT("its pillars block the way"), Block.Blocking.Num(), 3);
		TestEqual(What + TEXT("the core is remembered"), Block.Core.Entry, 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresBossArenaPlanTest, "TypicalShooter.ArenaCores.BossArena.WholeLevel", LevelRoomsTest::Flags)
bool FArenaCoresBossArenaPlanTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresBossArenaTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.BossArenaStyle = MakeStyle();
	int32 Built = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
		{
			continue;
		}
		++Built;
		const FString What = FString::Printf(TEXT("Seed %d: "), Seed);
		TestEqual(What + TEXT("right after the entrance"), Layout.BossArena, Layout.Entrance + 1);
		TestEqual(What + TEXT("the core's shape"), Layout.Blocks[Layout.BossArena].Cells.Num(), 19);
		TestTrue(What + TEXT("the main route ends there"), !Layout.MainRoute.IsEmpty() && Layout.MainRoute.Last() == Layout.BossArena);
		for (const int32 Door : Layout.GetDoorsOf(Layout.BossArena))
		{
			TestFalse(What + TEXT("its doors are on passable cells"),
				Layout.IsBlockingCell(Layout.Doors[Door].Cell) || Layout.IsBlockingCell(Layout.Doors[Door].GetOtherCell()));
		}
	}
	TestTrue(FString::Printf(TEXT("Most seeds fit (%d)"), Built), Built * 4 >= LevelRoomsTest::SeedCount * 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresBossArenaTallTest, "TypicalShooter.ArenaCores.BossArena.TallTakesItsAir", LevelRoomsTest::Flags)
bool FArenaCoresBossArenaTallTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresBossArenaTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.BossArenaStyle = MakeStyle(ELevelRoomHeight::Tall);
	Params.BossArenaHeight = ELevelRoomHeight::Tall;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout = MakeEntrance(Params, FHhAxialCoord(0, 0));
		FRandomStream Random(Seed);
		const int32 Arena = LevelRooms::PlaceBossArena(Layout, Params, Random);
		TestTrue(FString::Printf(TEXT("Seed %d: the air is the arena's from the start"), Seed),
			Arena != INDEX_NONE && Layout.Blocks[Arena].Air.Num() == Layout.Blocks[Arena].Cells.Num());
	}
	return true;
}

#endif
