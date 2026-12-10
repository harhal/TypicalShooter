// Tests for matching level tiles to pieces (LevelTiles R1): role of a piece, room kind and height filters.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelTilesMatchTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelTile* MakeTile(const ELevelTileRole Role, const TArray<ELevelRoomKind>& RoomKinds = {}, const int32 Layers = 0)
	{
		ULevelTile* Tile = NewObject<ULevelTile>();
		Tile->Role = Role;
		Tile->RoomKinds = RoomKinds;
		Tile->Layers = Layers;
		return Tile;
	}

	FLevelRoomPiece MakePiece(const ELevelRoomPieceKind Kind, const ELevelRoomKind RoomKind = ELevelRoomKind::Normal)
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
	TestEqual(TEXT("grate"), LevelTiles::GetRole(MakePiece(ELevelRoomPieceKind::Grate)), ELevelTileRole::Grate);
	FLevelRoomPiece DoorStripe = MakePiece(ELevelRoomPieceKind::Stripe, ELevelRoomKind::Corridor);
	TestEqual(TEXT("stripe"), LevelTiles::GetRole(DoorStripe), ELevelTileRole::Stripe);
	DoorStripe.Door = 3;
	TestEqual(TEXT("stripe to a door"), LevelTiles::GetRole(DoorStripe), ELevelTileRole::DoorStripe);

	FLevelRoomPiece Chamfer = MakePiece(ELevelRoomPieceKind::Chamfer, ELevelRoomKind::Corridor);
	Chamfer.Layers = 2;
	const FLevelTileQuery Query = LevelTiles::MakeQuery(Chamfer);
	TestEqual(TEXT("query role"), Query.Role, ELevelTileRole::Chamfer);
	TestEqual(TEXT("query room kind"), Query.RoomKind, ELevelRoomKind::Corridor);
	TestEqual(TEXT("query layers"), Query.Layers, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesMatchesRoleTest, "TypicalShooter.LevelTiles.MatchesRole", LevelTilesMatchTest::Flags)
bool FLevelTilesMatchesRoleTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesMatchTest;
	const FLevelTileQuery Wall = LevelTiles::MakeQuery(MakePiece(ELevelRoomPieceKind::Wall));
	TestTrue(TEXT("a wall tile fits a wall"), LevelTiles::Matches(*MakeTile(ELevelTileRole::Wall), Wall));
	TestFalse(TEXT("a doorway tile does not"), LevelTiles::Matches(*MakeTile(ELevelTileRole::Doorway), Wall));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesMatchesRoomKindsTest, "TypicalShooter.LevelTiles.MatchesRoomKinds", LevelTilesMatchTest::Flags)
bool FLevelTilesMatchesRoomKindsTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesMatchTest;
	const FLevelTileQuery ArenaFloor = LevelTiles::MakeQuery(MakePiece(ELevelRoomPieceKind::Floor, ELevelRoomKind::BigArena));
	TestTrue(TEXT("no filter = any room"), LevelTiles::Matches(*MakeTile(ELevelTileRole::Floor), ArenaFloor));
	TestTrue(TEXT("listed kind"), LevelTiles::Matches(
		*MakeTile(ELevelTileRole::Floor, {ELevelRoomKind::SmallArena, ELevelRoomKind::BigArena}), ArenaFloor));
	TestFalse(TEXT("other kinds only"), LevelTiles::Matches(*MakeTile(ELevelTileRole::Floor, {ELevelRoomKind::Shop}), ArenaFloor));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesMatchesLayersTest, "TypicalShooter.LevelTiles.MatchesLayers", LevelTilesMatchTest::Flags)
bool FLevelTilesMatchesLayersTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesMatchTest;
	FLevelRoomPiece Chamfer = MakePiece(ELevelRoomPieceKind::Chamfer, ELevelRoomKind::Corridor);
	Chamfer.Layers = 2;
	const FLevelTileQuery Tall = LevelTiles::MakeQuery(Chamfer);
	TestTrue(TEXT("0 = any height"), LevelTiles::Matches(*MakeTile(ELevelTileRole::Chamfer), Tall));
	TestTrue(TEXT("same height"), LevelTiles::Matches(*MakeTile(ELevelTileRole::Chamfer, {}, 2), Tall));
	TestFalse(TEXT("other height"), LevelTiles::Matches(*MakeTile(ELevelTileRole::Chamfer, {}, 1), Tall));
	return true;
}

#endif
