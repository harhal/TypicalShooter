// Tests for big arenas over two layers: a terrace over part of the arena, a ramp up to it (LevelGenerationRules A5).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

namespace LevelRoomsTwoLayerArenaTest
{
	/** Cells of Cells reached from Start through faces, staying in Cells. */
	TSet<FLevelCell> FloodFaces(const TArray<FLevelCell>& Cells, const FLevelCell& Start)
	{
		TSet<FLevelCell> Reached{Start};
		TArray<FLevelCell> Open{Start};
		while (!Open.IsEmpty())
		{
			const FLevelCell Cell = Open.Pop();
			for (int32 Face = 0; Face < HexFaces::Num; ++Face)
			{
				const FLevelCell Next = LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face));
				if (Cells.Contains(Next) && !Reached.Contains(Next))
				{
					Reached.Add(Next);
					Open.Add(Next);
				}
			}
		}
		return Reached;
	}

	bool HasPiece(const TArray<FLevelRoomPiece>& Pieces, const ELevelRoomPieceKind Kind, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		return Pieces.ContainsByPredicate([&](const FLevelRoomPiece& Piece) { return Piece.Kind == Kind && Piece.Cell == Cell && Piece.Dir == Dir; });
	}

	/** Plan checks of one two layer arena; counts its terrace railings into Railings. */
	void CheckArena(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const int32 Id, const TArray<FLevelRoomPiece>& Pieces, int32& Railings)
	{
		const FLevelBlock& Arena = Layout.Blocks[Id];
		const FString Where = FString::Printf(TEXT("Seed %d arena %d"), Layout.Seed, Id);
		Test.TestEqual(Where + TEXT(": one ramp"), Arena.Ramps.Num(), 1);
		const int32 Floor = Arena.Cells[0].Layer;
		const TArray<FLevelCell> Lower = Arena.Cells.FilterByPredicate([Floor](const FLevelCell& Cell) { return Cell.Layer == Floor; });
		const TArray<FLevelCell> Upper = Arena.Cells.FilterByPredicate([Floor](const FLevelCell& Cell) { return Cell.Layer == Floor + 1; });
		Test.TestEqual(Where + TEXT(": cells of two adjacent layers"), Lower.Num() + Upper.Num(), Arena.Cells.Num());
		Test.TestTrue(Where + TEXT(": a terrace"), !Upper.IsEmpty() && Upper.Num() < Lower.Num());
		Test.TestEqual(Where + TEXT(": the floor is joined"), FloodFaces(Lower, Lower[0]).Num(), Lower.Num());
		Test.TestEqual(Where + TEXT(": the terrace is joined"), FloodFaces(Upper, Upper[0]).Num(), Upper.Num());
		for (const FLevelCell& Cell : Lower)
		{
			const FLevelCell Up = LevelCells::GetNeighbor(Cell, ELevelCellDir::Up);
			Test.TestTrue(Where + TEXT(": over the floor the terrace or the arena's air"), Upper.Contains(Up) || Layout.GetAirBlockAt(Up) == Id);
		}
		for (const FLevelCell& Cell : Upper)
		{
			Test.TestTrue(Where + TEXT(": the terrace stands over the floor"), Lower.Contains(LevelCells::GetNeighbor(Cell, ELevelCellDir::Down)));
		}
		const FLevelRamp& Ramp = Arena.Ramps[0];
		const FLevelCell Top = LevelRooms::GetRampTop(Ramp);
		Test.TestTrue(Where + TEXT(": the ramp starts on the floor"), Lower.Contains(Ramp.Cell));
		Test.TestTrue(Where + TEXT(": with air over it"), Layout.GetAirBlockAt(LevelCells::GetNeighbor(Ramp.Cell, ELevelCellDir::Up)) == Id);
		Test.TestTrue(Where + TEXT(": walked onto from the floor"), Lower.Contains(LevelCells::GetNeighbor(Ramp.Cell, LevelCells::Opposite(Ramp.Uphill))));
		Test.TestTrue(Where + TEXT(": up onto the terrace"), Upper.Contains(Top));
		Test.TestFalse(Where + TEXT(": no door on the ramp"), Layout.HasDoorAt(Ramp.Cell));
		for (const FLevelCoverSpot& Cover : Layout.Covers)
		{
			Test.TestFalse(Where + TEXT(": no cover on the ramp"), LevelRooms::GetCoverCells(Cover).Contains(Ramp.Cell));
		}
		Test.TestTrue(Where + TEXT(": a ramp piece"), HasPiece(Pieces, ELevelRoomPieceKind::Ramp, Ramp.Cell, Ramp.Uphill));
		const ELevelCellDir Down = LevelCells::Opposite(Ramp.Uphill);
		Test.TestFalse(Where + TEXT(": the terrace is open to the ramp"),
			HasPiece(Pieces, ELevelRoomPieceKind::Wall, Top, Down) || HasPiece(Pieces, ELevelRoomPieceKind::Railing, Top, Down));
		for (const FLevelCell& Cell : Upper)
		{
			for (int32 Face = 0; Face < HexFaces::Num; ++Face)
			{
				const ELevelCellDir Dir = LevelCells::FromIndex(Face);
				if (Layout.GetAirBlockAt(LevelCells::GetNeighbor(Cell, Dir)) == Id)
				{
					Test.TestFalse(Where + TEXT(": no wall between the terrace and the arena's air"), HasPiece(Pieces, ELevelRoomPieceKind::Wall, Cell, Dir));
					Railings += HasPiece(Pieces, ELevelRoomPieceKind::Railing, Cell, Dir) ? 1 : 0;
				}
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsTwoLayerArenaPlanTest, "TypicalShooter.LevelRooms.TwoLayerArena.Plan", LevelRoomsTest::Flags)
bool FLevelRoomsTwoLayerArenaPlanTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsTwoLayerArenaTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::TwoLayer});
	int32 BigArenas = 0;
	int32 TwoLayer = 0;
	int32 Railings = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::GenerateWithCover(Params, Seed, 20, Layout))
		{
			continue;
		}
		const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
		for (const int32 Arena : Layout.BigArenas)
		{
			++BigArenas;
			if (!Layout.Blocks[Arena].Ramps.IsEmpty())
			{
				++TwoLayer;
				CheckArena(*this, Layout, Arena, Pieces, Railings);
			}
		}
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			TestTrue(TEXT("Only big arenas get ramps"), Block.Ramps.IsEmpty() || Block.Kind == ELevelRoomKind::BigArena);
		}
	}
	AddInfo(FString::Printf(TEXT("%d of %d big arenas over two layers"), TwoLayer, BigArenas));
	TestTrue(TEXT("With two layer styles most big arenas are two layers"), TwoLayer * 2 >= BigArenas);
	TestTrue(TEXT("Terraces have railings"), Railings > 0);

	LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::OneLayer});
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (LevelRoomsTest::GenerateWithCover(Params, Seed, 20, Layout))
		{
			for (const int32 Arena : Layout.BigArenas)
			{
				TestTrue(TEXT("Share 0: one layer arenas"), Layout.Blocks[Arena].Ramps.IsEmpty());
			}
		}
	}
	return true;
}

namespace LevelRoomsTwoLayerArenaTest
{
	/** Layer of Arena's cell at its first door to a block of zone Zone; INDEX_NONE if none. */
	int32 FindDoorLayer(const FLevelRoomLayout& Layout, const int32 Arena, const int32 Zone)
	{
		for (const int32 Index : Layout.GetDoorsOf(Arena))
		{
			const FLevelDoor& Door = Layout.Doors[Index];
			const int32 Other = Door.BlockA == Arena ? Door.BlockB : Door.BlockA;
			if (Layout.Blocks[Other].Zone == Zone && Layout.Blocks[Other].IsCorridor())
			{
				return (Door.BlockA == Arena ? Door.Cell : Door.GetOtherCell()).Layer;
			}
		}
		return INDEX_NONE;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsTwoLayerArenaExitTest, "TypicalShooter.LevelRooms.TwoLayerArena.Exit", LevelRoomsTest::Flags)
bool FLevelRoomsTwoLayerArenaExitTest::RunTest(const FString& Parameters)
{
	// The next zone leaves a two layer arena from the layer it was not entered on (LevelGenerationRules A5).
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::TwoLayer});
	int32 TwoLayer = 0;
	int32 OtherLayer = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::GenerateWithCover(Params, Seed, 20, Layout))
		{
			continue;
		}
		for (const int32 Arena : Layout.BigArenas)
		{
			if (Layout.Blocks[Arena].Ramps.IsEmpty())
			{
				continue;
			}
			const int32 Zone = Layout.Blocks[Arena].Zone;
			const int32 In = LevelRoomsTwoLayerArenaTest::FindDoorLayer(Layout, Arena, Zone);
			const int32 Out = LevelRoomsTwoLayerArenaTest::FindDoorLayer(Layout, Arena, Zone + 1);
			TestTrue(FString::Printf(TEXT("Seed %d arena %d: entered and left through corridors"), Seed, Arena), In != INDEX_NONE && Out != INDEX_NONE);
			++TwoLayer;
			OtherLayer += In != Out ? 1 : 0;
		}
	}
	AddInfo(FString::Printf(TEXT("%d of %d two layer arenas left from the other layer"), OtherLayer, TwoLayer));
	TestTrue(TEXT("Two layer arenas were made"), TwoLayer > 0);
	TestTrue(TEXT("Most are left from the layer they were not entered on"), OtherLayer * 4 >= TwoLayer * 3);
	return true;
}

#endif
