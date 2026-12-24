// Tests for chamfer pieces in corridor and stair cells (LevelStructures R1, R2).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/AllOf.h"
#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

namespace LevelRoomsChamfersTest
{
	/** Faces of Cell open to its own block or with a horizontal door. */
	int32 OpenFaces(const FLevelRoomLayout& Layout, const int32 Block, const FLevelCell& Cell)
	{
		int32 Mask = 0;
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			const ELevelCellDir Dir = LevelCells::FromIndex(Index);
			const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
			const bool bDoor = Layout.Doors.ContainsByPredicate([&](const FLevelDoor& Door)
			{
				return (Door.Cell == Cell && Door.Dir == Dir) || (Door.Cell == Other && Door.GetOtherCell() == Cell);
			});
			// A railing face over a tall room stays open too (LevelStructures R12).
			const bool bOverlook = Layout.Overlooks.ContainsByPredicate([&](const FLevelOverlook& Overlook) { return Overlook.Cell == Cell && Overlook.Dir == Dir; });
			Mask |= (bDoor || bOverlook || Layout.GetBlockAt(Other) == Block) ? 1 << Index : 0;
		}
		return Mask;
	}

	/** Stairs through Cell: the ramp's uphill face and whether Cell is the lower (ramp) end. */
	bool FindStairs(const TArray<FLevelRoomPiece>& Pieces, const FLevelCell& Cell, int32& OutAxis, bool& bOutLower)
	{
		for (const FLevelRoomPiece& Piece : Pieces)
		{
			if (Piece.Kind == ELevelRoomPieceKind::Ramp && (Piece.Cell == Cell || LevelCells::GetNeighbor(Piece.Cell, ELevelCellDir::Up) == Cell))
			{
				OutAxis = static_cast<int32>(Piece.Dir);
				bOutLower = Piece.Cell == Cell;
				return true;
			}
		}
		return false;
	}

	bool SameChamfers(const TArray<FLevelChamfer>& Expected, const TArray<const FLevelRoomPiece*>& Found)
	{
		return Expected.Num() == Found.Num() && Algo::AllOf(Expected, [&Found](const FLevelChamfer& Chamfer)
		{
			return Found.ContainsByPredicate([&Chamfer](const FLevelRoomPiece* Piece)
			{
				return Piece->Chamfer.Start.Equals(Chamfer.Start, 1e-4) && Piece->Chamfer.End.Equals(Chamfer.End, 1e-4);
			});
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsChamfersTest, "TypicalShooter.LevelRooms.Build.Chamfers", LevelRoomsTest::Flags)
bool FLevelRoomsChamfersTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsChamfersTest;
	int32 Chamfered = 0, StairCells = 0;
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(LevelRoomsTest::MakeParams(), Seed, 10, Layout))
		{
			continue;
		}
		const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
		TMap<FLevelCell, TArray<const FLevelRoomPiece*>> ByCell;
		for (const FLevelRoomPiece& Piece : Pieces)
		{
			if (Piece.Kind == ELevelRoomPieceKind::Chamfer)
			{
				ByCell.FindOrAdd(Piece.Cell).Add(&Piece);
			}
		}
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			for (const FLevelCell& Cell : Layout.Blocks[Block].Cells)
			{
				const TArray<const FLevelRoomPiece*> Found = ByCell.FindRef(Cell);
				const FString Where = FString::Printf(TEXT("Seed %d, %s"), Seed, *Cell.ToString());
				int32 Axis = 0;
				bool bLower = false;
				if (!Layout.Blocks[Block].IsCorridor())
				{
					TestTrue(Where + TEXT(": no chamfers outside corridors"), Found.IsEmpty());
				}
				else if (FindStairs(Pieces, Cell, Axis, bLower))
				{
					++StairCells;
					const int32 AxisMask = (1 << Axis) | (1 << ((Axis + 3) % HexFaces::Num));
					const TArray<FLevelChamfer> Expected = bLower ? LevelCorridorOutline::GetChamfers(AxisMask) : TArray<FLevelChamfer>();
					TestTrue(Where + TEXT(": a stair cell is a strip along the ramp, walled in its lower cell only"), SameChamfers(Expected, Found));
					TestTrue(Where + TEXT(": stair chamfers are two layers high"), Algo::AllOf(Found, [](const FLevelRoomPiece* Piece) { return Piece->Layers == 2; }));
				}
				else
				{
					TestTrue(Where + TEXT(": chamfers cut the corners outside the open faces"),
						SameChamfers(LevelCorridorOutline::GetChamfers(OpenFaces(Layout, Block, Cell)), Found));
					TestTrue(Where + TEXT(": corridor chamfers are one layer high"), Algo::AllOf(Found, [](const FLevelRoomPiece* Piece) { return Piece->Layers == 1; }));
					Chamfered += Found.Num();
				}
			}
		}
	}
	TestTrue(TEXT("Corridors have chamfers"), Chamfered > 20);

	// Placement: the wall's middle, +X to the walkable side, never scaled (ChamferKinds R3); a stack goes up a layer at a time (R4).
	const FLevelRoomGeometry Geometry{800.f, 600.f};
	const FLevelCell Cell(1, -1, 1);
	const FLevelChamfer Chamfer{LevelCorridorOutline::GetCorner(0), LevelCorridorOutline::GetCorner(2)};
	const FTransform Transform = Geometry.GetChamferTransform(Cell, Chamfer, 0);
	const double Circumradius = 800.0 / UE_SQRT_3;
	const FVector2D Middle = (Chamfer.Start + Chamfer.End) * 0.5 * Circumradius;
	TestTrue(TEXT("Chamfer at its middle on the cell's floor"),
		Transform.GetLocation().Equals(Geometry.GetCellLocation(Cell) + FVector(Middle.X, Middle.Y, 0.0), 0.1));
	TestTrue(TEXT("Chamfer faces the walkable side (towards the cell centre here)"),
		Transform.GetUnitAxis(EAxis::X).Equals(-FVector(Middle.X, Middle.Y, 0.0).GetSafeNormal(), 1e-3));
	TestTrue(TEXT("Chamfer is placed as it is: no scale"), Transform.GetScale3D().Equals(FVector::OneVector, 1e-6));
	const FTransform Upper = Geometry.GetChamferTransform(Cell, Chamfer, 1);
	TestTrue(TEXT("Chamfer of the next layer stands one layer higher"),
		Upper.GetLocation().Equals(Transform.GetLocation() + FVector(0.0, 0.0, Geometry.LayerHeight), 0.1));
	TestTrue(TEXT("... turned the same way, unscaled too"), Upper.GetRotation().Equals(Transform.GetRotation(), 1e-6) && Upper.GetScale3D().Equals(FVector::OneVector, 1e-6));
	TestTrue(TEXT("Some levels have stairs"), StairCells > 0);
	return true;
}

#endif
