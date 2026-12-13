// Tests for the static geometry of a layered level: cell placement and the piece list (LevelRooms R1, R13, R20).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsGeometryTest, "TypicalShooter.LevelRooms.Build.Geometry", LevelRoomsTest::Flags)
bool FLevelRoomsGeometryTest::RunTest(const FString& Parameters)
{
	const FLevelRoomGeometry Geometry{800.f, 600.f};
	TestTrue(TEXT("Layer 1 floor one layer up"), Geometry.GetCellLocation(FLevelCell(1, 0, 1)).Equals(FVector(800.f, 0.f, 600.f), 0.1f));
	const FTransform Face = Geometry.GetFaceTransform(FLevelCell(0, 0, 2), ELevelCellDir::Right);
	TestTrue(TEXT("Face in the middle of the side, on the floor"), Face.GetLocation().Equals(FVector(400.f, 0.f, 1200.f), 0.1f));
	TestTrue(TEXT("Face +X out of the cell"), Face.GetRotation().GetForwardVector().Equals(FVector::ForwardVector, 0.01f));
	for (const FLevelCell& Cell : {FLevelCell(0, 0, 0), FLevelCell(2, -1, 1), FLevelCell(-3, 2, 2)})
	{
		const FVector Standing = Geometry.GetCellLocation(Cell) + FVector(120.f, -80.f, 96.f);
		TestEqual(FString::Printf(TEXT("A pawn in %s is found in its cell"), *Cell.ToString()), Geometry.FindCell(Standing), Cell);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsPiecesTest, "TypicalShooter.LevelRooms.Build.Pieces", LevelRoomsTest::Flags)
bool FLevelRoomsPiecesTest::RunTest(const FString& Parameters)
{
	// A flat level of solid floors: tall rooms are checked by LevelRooms.Build.Vertical, grates by LevelRooms.Build.Grates.
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.TallRoomChance = 0.f;
	Params.GrateShare = 0.f;
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
		auto Count = [&Pieces](const ELevelRoomPieceKind Kind) { return Pieces.FilterByPredicate([Kind](const FLevelRoomPiece& Piece) { return Piece.Kind == Kind; }).Num(); };
		int32 Cells = 0;
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			Cells += Block.Cells.Num();
		}
		const int32 Stairs = Layout.Doors.FilterByPredicate([](const FLevelDoor& Door) { return LevelCells::IsVertical(Door.Dir); }).Num();
		int32 ShaftCellsAboveBottom = 0;
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			ShaftCellsAboveBottom += Block.IsShaft() ? Block.Cells.Num() - 1 : 0;
		}
		TestEqual(FString::Printf(TEXT("Seed %d: a floor per cell but the upper stair cells and a shaft's upper cells"), Seed),
			Count(ELevelRoomPieceKind::Floor), Cells - Stairs - ShaftCellsAboveBottom);
		const int32 Lifts = Layout.Doors.FilterByPredicate([](const FLevelDoor& Door) { return Door.bLift; }).Num();
		TestEqual(FString::Printf(TEXT("Seed %d: a ramp per stairs but lift shafts"), Seed), Count(ELevelRoomPieceKind::Ramp), Stairs - Lifts);
		TestEqual(FString::Printf(TEXT("Seed %d: a doorway per door on a face"), Seed), Count(ELevelRoomPieceKind::Doorway), Layout.Doors.Num() - Stairs);

		TSet<TPair<FLevelCell, FLevelCell>> Faces;
		for (const FLevelRoomPiece& Piece : Pieces)
		{
			if (Piece.Kind == ELevelRoomPieceKind::Ramp)
			{
				const FLevelCell Above = LevelCells::GetNeighbor(Piece.Cell, ELevelCellDir::Up);
				TestEqual(FString::Printf(TEXT("Seed %d: ramp rises into the upper corridor"), Seed),
					Layout.GetBlockAt(LevelCells::GetNeighbor(Above, Piece.Dir)), Layout.GetBlockAt(Above));
			}
			if (Piece.Kind != ELevelRoomPieceKind::Wall && Piece.Kind != ELevelRoomPieceKind::Doorway)
			{
				continue;
			}
			const FLevelCell Other = LevelCells::GetNeighbor(Piece.Cell, Piece.Dir);
			TestNotEqual(FString::Printf(TEXT("Seed %d: no piece inside a block"), Seed), Layout.GetBlockAt(Piece.Cell), Layout.GetBlockAt(Other));
			const TPair<FLevelCell, FLevelCell> Key = GetTypeHash(Piece.Cell) < GetTypeHash(Other) ? MakeTuple(Piece.Cell, Other) : MakeTuple(Other, Piece.Cell);
			TestFalse(FString::Printf(TEXT("Seed %d: one piece per face"), Seed), Faces.Contains(Key));
			Faces.Add(Key);
		}
		int32 VoidFaces = 0;
		int32 BetweenSides = 0;
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			for (const FLevelCell& Cell : Layout.Blocks[Id].Cells)
			{
				for (const FLevelCell& Neighbor : LevelCells::GetFaceNeighbors(Cell))
				{
					const int32 Other = Layout.GetBlockAt(Neighbor);
					VoidFaces += Other == INDEX_NONE ? 1 : 0;
					BetweenSides += Other != INDEX_NONE && Other != Id ? 1 : 0;
				}
			}
		}
		TestEqual(FString::Printf(TEXT("Seed %d: a piece on every face that is not inside a block"), Seed), Faces.Num(), VoidFaces + BetweenSides / 2);
	}
	return true;
}

#endif
