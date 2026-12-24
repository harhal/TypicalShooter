// What a piece of a level asks of a tile (LevelTiles R1): its role, room kind and height.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelTilesMatchTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLevelRoomPiece MakePiece(const ELevelRoomPieceKind Kind, const ELevelRoomKind RoomKind = ELevelRoomKind::Corridor)
	{
		FLevelRoomPiece Piece;
		Piece.Kind = Kind;
		Piece.RoomKind = RoomKind;
		return Piece;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesRoleOfPieceTest, "TypicalShooter.LevelTiles.RoleOfPiece", LevelTilesMatchTest::Flags)
bool FLevelTilesRoleOfPieceTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesMatchTest;
	TestEqual(TEXT("floor"), LevelTiles::GetRole(MakePiece(ELevelRoomPieceKind::Floor)), ELevelTileRole::Floor);
	TestEqual(TEXT("wall"), LevelTiles::GetRole(MakePiece(ELevelRoomPieceKind::Wall)), ELevelTileRole::Wall);
	TestEqual(TEXT("grate"), LevelTiles::GetRole(MakePiece(ELevelRoomPieceKind::Grate)), ELevelTileRole::Floor);
	FLevelRoomPiece Chamfer = MakePiece(ELevelRoomPieceKind::Chamfer, ELevelRoomKind::Corridor);
	Chamfer.Layers = 2;
	const FLevelTileQuery Query = LevelTiles::MakeQuery(Chamfer);
	TestEqual(TEXT("query role"), Query.Role, ELevelTileRole::ChamferCorner);
	FLevelRoomPiece Half = Chamfer;
	Half.Chamfer.Kind = ELevelChamferKind::Half;
	TestEqual(TEXT("a half cut has its own role"), LevelTiles::GetRole(Half), ELevelTileRole::ChamferHalf);
	TestEqual(TEXT("... and its query"), LevelTiles::MakeQuery(Half).Role, ELevelTileRole::ChamferHalf);
	TestEqual(TEXT("query room kind"), Query.RoomKind, ELevelRoomKind::Corridor);
	TestEqual(TEXT("query layers"), Query.Layers, 2);
	return true;
}

#endif
