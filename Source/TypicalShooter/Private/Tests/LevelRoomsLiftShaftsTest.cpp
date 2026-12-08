// Tests for lifts as an alternative to stair ramps: which stairs become lift shafts and their pieces (LevelStructures R2a).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomLifts.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

namespace LevelRoomsLiftShaftsTest
{
	bool HasPiece(const TArray<FLevelRoomPiece>& Pieces, const ELevelRoomPieceKind Kind, const FLevelCell& Cell)
	{
		return Pieces.ContainsByPredicate([Kind, &Cell](const FLevelRoomPiece& Piece) { return Piece.Kind == Kind && Piece.Cell == Cell; });
	}

	int32 CountLifts(const FLevelRoomLayout& Layout)
	{
		return Layout.Doors.FilterByPredicate([](const FLevelDoor& Door) { return Door.bLift; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsLiftShaftsTest, "TypicalShooter.LevelRooms.Build.LiftShafts", LevelRoomsTest::Flags)
bool FLevelRoomsLiftShaftsTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsLiftShaftsTest;
	FLevelRoomsParams AllLifts = LevelRoomsTest::MakeParams();
	AllLifts.LiftShare = 1.f;
	FLevelRoomsParams NoLifts = LevelRoomsTest::MakeParams();
	NoLifts.LiftShare = 0.f;
	int32 Shafts = 0, Lifts = 0, Stairs = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(AllLifts, Seed, 10, Layout))
		{
			continue;
		}
		const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
		for (const FLevelDoor& Door : Layout.Doors)
		{
			const FString Where = FString::Printf(TEXT("Seed %d, %s"), Seed, *Door.Cell.ToString());
			if (!LevelCells::IsVertical(Door.Dir))
			{
				TestFalse(Where + TEXT(": a face door is never a lift"), Door.bLift);
				continue;
			}
			TestTrue(Where + TEXT(": share 1 - every stairs is a lift"), Door.bLift);
			const FLevelCell Lower = Door.Dir == ELevelCellDir::Up ? Door.Cell : Door.GetOtherCell();
			const FLevelCell Upper = LevelCells::GetNeighbor(Lower, ELevelCellDir::Up);
			TestFalse(Where + TEXT(": a lift shaft has no ramp"), HasPiece(Pieces, ELevelRoomPieceKind::Ramp, Lower));
			TestFalse(Where + TEXT(": a lift shaft has no chamfers below"), HasPiece(Pieces, ELevelRoomPieceKind::Chamfer, Lower));
			TestFalse(Where + TEXT(": a lift shaft has no chamfers above"), HasPiece(Pieces, ELevelRoomPieceKind::Chamfer, Upper));
			TestTrue(Where + TEXT(": the shaft's bottom floor stays"), HasPiece(Pieces, ELevelRoomPieceKind::Floor, Lower));
			TestFalse(Where + TEXT(": the shaft is open above"), HasPiece(Pieces, ELevelRoomPieceKind::Floor, Upper));
			++Shafts;
		}

		FLevelRoomLayout Plain;
		LevelRooms::Generate(NoLifts, Seed, 10, Plain);
		TestEqual(FString::Printf(TEXT("Seed %d: share 0 - no lifts"), Seed), CountLifts(Plain), 0);
		TestEqual(FString::Printf(TEXT("Seed %d: the lift share does not change the plan"), Seed), Plain.Doors.Num(), Layout.Doors.Num());

		FLevelRoomLayout Mixed;
		LevelRooms::Generate(LevelRoomsTest::MakeParams(), Seed, 10, Mixed);
		FLevelRoomLayout Again = Mixed;
		LevelRooms::AssignLifts(Again, LevelRoomsTest::MakeParams().LiftShare);
		TestEqual(FString::Printf(TEXT("Seed %d: lifts by the level seed"), Seed), CountLifts(Again), CountLifts(Mixed));
		Lifts += CountLifts(Mixed);
		Stairs += Mixed.Doors.FilterByPredicate([](const FLevelDoor& Door) { return LevelCells::IsVertical(Door.Dir); }).Num();
	}
	TestTrue(TEXT("Some levels have lift shafts"), Shafts > 0);
	TestTrue(TEXT("Default share: both lifts and ramps"), Lifts > 0 && Lifts < Stairs);
	return true;
}

#endif
