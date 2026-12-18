// Cover inside its cell (TileOccupancy R8): a slab runs through the cell's middle from corner to opposite corner, a corner's
// two walls from the middle to two corners; the walls cut the cell into two parts, and placement keeps every part of every
// arena cell reachable.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CoverWalkTestUtils.h"
#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomCover.h"

namespace TileOccupancyCoverWallsTest
{
	FLevelCoverSpot MakeSpot(const ELevelCoverKind Kind, const int32 Dir)
	{
		return {FLevelCell(FHhAxialCoord(0, 0), 1), LevelCells::FromIndex(Dir), Kind};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyCoverWallsSidesTest, "TypicalShooter.TileOccupancy.CoverWalls.Sides", LevelRoomsTest::Flags)
bool FTileOccupancyCoverWallsSidesTest::RunTest(const FString& Parameters)
{
	using namespace TileOccupancyCoverWallsTest;
	const FLevelCoverSpot Slab = MakeSpot(ELevelCoverKind::Full, 0);
	TestTrue(TEXT("A slab runs between opposite corners"), LevelRooms::GetCoverWallCorners(Slab) == TArray<int32>{0, 3});
	TestEqual(TEXT("and cuts its cell in two"), LevelRooms::GetCoverSideCount(Slab), 2);
	TestTrue(TEXT("Faces 1, 2, 3 on one side"), LevelRooms::GetCoverSide(Slab, 1) == LevelRooms::GetCoverSide(Slab, 2)
		&& LevelRooms::GetCoverSide(Slab, 2) == LevelRooms::GetCoverSide(Slab, 3));
	TestTrue(TEXT("Faces 4, 5, 0 on the other"), LevelRooms::GetCoverSide(Slab, 4) == LevelRooms::GetCoverSide(Slab, 5)
		&& LevelRooms::GetCoverSide(Slab, 5) == LevelRooms::GetCoverSide(Slab, 0)
		&& LevelRooms::GetCoverSide(Slab, 0) != LevelRooms::GetCoverSide(Slab, 1));
	TestTrue(TEXT("A slab turned once"), LevelRooms::GetCoverWallCorners(MakeSpot(ELevelCoverKind::Half, 1)) == TArray<int32>{1, 4});
	TestTrue(TEXT("and twice"), LevelRooms::GetCoverWallCorners(MakeSpot(ELevelCoverKind::DestructibleFull, 2)) == TArray<int32>{2, 5});

	const FLevelCoverSpot Corner = MakeSpot(ELevelCoverKind::Corner, 1);
	TestTrue(TEXT("A corner's walls run to the corners beside the one it opens towards"), LevelRooms::GetCoverWallCorners(Corner) == TArray<int32>{0, 2});
	TestEqual(TEXT("and cut its cell in two"), LevelRooms::GetCoverSideCount(Corner), 2);
	TestTrue(TEXT("Its inside opens through faces 1 and 2"), LevelRooms::GetCoverSide(Corner, 1) == LevelRooms::GetCoverSide(Corner, 2));
	for (const int32 Face : {3, 4, 5, 0})
	{
		TestTrue(FString::Printf(TEXT("Face %d is outside"), Face), LevelRooms::GetCoverSide(Corner, Face) != LevelRooms::GetCoverSide(Corner, 1));
	}
	TestTrue(TEXT("A corner at 0 wraps round"), LevelRooms::GetCoverWallCorners(MakeSpot(ELevelCoverKind::Corner, 0)) == TArray<int32>{1, 5});

	const FLevelCoverSpot Pillar = MakeSpot(ELevelCoverKind::Pillar, 0);
	TestTrue(TEXT("A pillar has no walls"), LevelRooms::GetCoverWallCorners(Pillar).IsEmpty());
	TestEqual(TEXT("and leaves its cell whole"), LevelRooms::GetCoverSideCount(Pillar), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyCoverWallsWalkableTest, "TypicalShooter.TileOccupancy.CoverWalls.Walkable", LevelRoomsTest::Flags)
bool FTileOccupancyCoverWallsWalkableTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Dense = LevelRoomsTest::MakeParams();
	// Many walls: the arenas are easy to cut apart.
	Dense.Cover.PerCell = Dense.Cover.MinPerCell = 0.6f;
	Dense.Cover.PillarWeight = 0.f;
	Dense.Cover.CornerWeight = 2.f;
	for (const TPair<const TCHAR*, const FLevelRoomsParams> Case : {TPair<const TCHAR*, const FLevelRoomsParams>(TEXT("Default"), LevelRoomsTest::MakeParams()),
		TPair<const TCHAR*, const FLevelRoomsParams>(TEXT("Dense"), Dense)})
	{
		int32 Arenas = 0;
		int32 Walls = 0;
		for (int32 Seed = 1; Seed <= 20; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRoomsTest::GenerateWithCover(Case.Value, Seed, 10, Layout))
			{
				continue;
			}
			for (const FLevelCoverSpot& Spot : Layout.Covers)
			{
				const FString Where = FString::Printf(TEXT("%s seed %d %s / %d"), Case.Key, Seed, *Spot.Cell.ToString(), int32(Spot.Dir));
				TestTrue(Where + TEXT(": inside its own cell"), LevelRooms::GetCoverCells(Spot) == TArray<FLevelCell>{Spot.Cell});
				if (!Spot.IsPillar() && !Spot.IsCorner())
				{
					TestTrue(Where + TEXT(": a slab is listed once per way (Dir 0 .. 2)"), static_cast<int32>(Spot.Dir) < 3);
				}
				Walls += Spot.IsPillar() ? 0 : 1;
			}
			for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
			{
				if (Layout.Blocks[Block].IsArena())
				{
					++Arenas;
					const FString Where = FString::Printf(TEXT("%s seed %d arena %d"), Case.Key, Seed, Block);
					TestTrue(Where + TEXT(": every side of every wall is reached"), CoverWalkTest::IsWalkable(Layout, Block));
					TestTrue(Where + TEXT(": and the generator agrees"), LevelRooms::IsArenaWalkable(Layout, Block));
				}
			}
		}
		AddInfo(FString::Printf(TEXT("%s: %d arenas, %d walls"), Case.Key, Arenas, Walls));
		TestTrue(FString::Printf(TEXT("%s: walls were placed"), Case.Key), Walls > 40);
	}
	return true;
}

#endif
