// Tests for the corridor floor stripes in the piece list (LevelRooms R22): along every corridor, into its doors.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

namespace LevelRoomsStripesTest
{
	/** Horizontal door on the face of Cell towards Dir, from either side. */
	int32 FindDoor(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
		return Layout.Doors.IndexOfByPredicate([&](const FLevelDoor& Door)
		{
			return !LevelCells::IsVertical(Door.Dir) && ((Door.Cell == Cell && Door.Dir == Dir) || (Door.Cell == Other && Door.GetOtherCell() == Cell));
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCorridorStripesTest, "TypicalShooter.LevelRooms.Build.CorridorStripes", LevelRoomsTest::Flags)
bool FLevelRoomsCorridorStripesTest::RunTest(const FString& Parameters)
{
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	int32 Along = 0, ToDoors = 0;
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		TMap<TPair<FLevelCell, ELevelCellDir>, int32> Stripes;
		for (const FLevelRoomPiece& Piece : LevelRoomPieces::Collect(Layout))
		{
			if (Piece.Kind == ELevelRoomPieceKind::Stripe)
			{
				TestFalse(FString::Printf(TEXT("Seed %d: one stripe per cell face"), Seed), Stripes.Contains(MakeTuple(Piece.Cell, Piece.Dir)));
				Stripes.Add(MakeTuple(Piece.Cell, Piece.Dir), Piece.Door);
			}
		}
		int32 Expected = 0;
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			const bool bCorridor = Layout.Blocks[Block].Kind == ELevelRoomKind::Corridor;
			for (const FLevelCell& Cell : Layout.Blocks[Block].Cells)
			{
				for (int32 Index = 0; Index < HexFaces::Num; ++Index)
				{
					const ELevelCellDir Dir = LevelCells::FromIndex(Index);
					const int32 Door = LevelRoomsStripesTest::FindDoor(Layout, Cell, Dir);
					const bool bAlong = Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, Dir)) == Block;
					const bool bWanted = bCorridor && !Layout.IsStairCell(Cell) && (bAlong || Door != INDEX_NONE);
					const int32* Found = Stripes.Find(MakeTuple(Cell, Dir));
					if (!TestEqual(FString::Printf(TEXT("Seed %d: stripe in %s towards %d"), Seed, *Cell.ToString(), Index), Found != nullptr, bWanted) || !Found)
					{
						continue;
					}
					TestEqual(FString::Printf(TEXT("Seed %d: a stripe to a door knows it"), Seed), *Found, bAlong ? INDEX_NONE : Door);
					++Expected;
					(bAlong ? Along : ToDoors) += 1;
				}
			}
		}
		TestEqual(FString::Printf(TEXT("Seed %d: no other stripes"), Seed), Stripes.Num(), Expected);
	}
	TestTrue(TEXT("Stripes along corridors"), Along > 0);
	TestTrue(TEXT("Stripes into doors"), ToDoors > 0);
	return true;
}

#endif
