// Tests for the prefab of a piece (LevelTiles R3, BiomeSettings R7): a tile of the room style's set; railings and grates
// fall back to the grey ones, other roles without a tile to nothing.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "GameFramework/Actor.h"
#include "LevelGen/GreyBox/LevelGreyTile.h"
#include "LevelGen/Rooms/LevelGrate.h"
#include "LevelGen/Rooms/LevelRailing.h"
#include "LevelGen/Rooms/LevelGrate.h"
#include "LevelGen/Rooms/LevelRailing.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"

namespace LevelTilesBiomePrefabTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLevelRoomPiece MakePiece(const ELevelRoomPieceKind Kind, const ELevelRoomKind RoomKind = ELevelRoomKind::Corridor, const int32 Door = INDEX_NONE)
	{
		FLevelRoomPiece Piece;
		Piece.Kind = Kind;
		Piece.RoomKind = RoomKind;
		Piece.Door = Door;
		return Piece;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesBiomePrefabTest, "TypicalShooter.LevelTiles.BiomePrefab", LevelTilesBiomePrefabTest::Flags)
bool FLevelTilesBiomePrefabTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesBiomePrefabTest;
	using namespace LevelBiomeTest;
	const TSoftClassPtr<AActor> Plain(AActor::StaticClass());
	const TSoftClassPtr<AActor> Grey(ALevelGreyTile::StaticClass());
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	Set->AddTile(MakeTile(ELevelTileRole::Floor, Plain));
	Set->AddTile(MakeTile(ELevelTileRole::Wall, Grey));
	Set->AddTile(MakeTile(ELevelTileRole::Cover, Plain));
	Set->AddTile(MakeTile(ELevelTileRole::Cover, Grey));

	const auto Get = [Set](const FLevelRoomPiece& Piece) { return LevelRoomPiecePrefabs::GetPrefab(Set, Piece, 3).Get(); };
	TestEqual(TEXT("floor"), Get(MakePiece(ELevelRoomPieceKind::Floor)), AActor::StaticClass());
	TestEqual(TEXT("room kind does not filter a tile"), Get(MakePiece(ELevelRoomPieceKind::Floor, ELevelRoomKind::BigArena)), AActor::StaticClass());
	TestEqual(TEXT("wall"), Get(MakePiece(ELevelRoomPieceKind::Wall)), ALevelGreyTile::StaticClass());
	TestEqual(TEXT("railing defaults to the grey one"), Get(MakePiece(ELevelRoomPieceKind::Railing)), ALevelRailing::StaticClass());
	TestEqual(TEXT("grate defaults to the grey one"), Get(MakePiece(ELevelRoomPieceKind::Grate)), ALevelGrate::StaticClass());
	ULevelTile* Railing = MakeTile(ELevelTileRole::Wall, TSoftClassPtr<AActor>(ALevelRailing::StaticClass()));
	ULevelTile* OrdinaryWall = MakeTile(ELevelTileRole::Wall, TSoftClassPtr<AActor>(ALevelGreyTile::StaticClass()));
	ULevelTile* Grate = MakeTile(ELevelTileRole::Floor, TSoftClassPtr<AActor>(ALevelGrate::StaticClass()));
	ULevelTile* OrdinaryFloor = MakeTile(ELevelTileRole::Floor, TSoftClassPtr<AActor>(ALevelGreyTile::StaticClass()));
	Set->AddTile(Railing);
	Set->AddTile(OrdinaryWall);
	Set->AddTile(Grate);
	Set->AddTile(OrdinaryFloor);
	TestEqual(TEXT("a wall piece never picks the railing special case"), Get(MakePiece(ELevelRoomPieceKind::Wall)), ALevelGreyTile::StaticClass());
	TestEqual(TEXT("railing role resolves to its dedicated actor"), Get(MakePiece(ELevelRoomPieceKind::Railing)), ALevelRailing::StaticClass());
	TestEqual(TEXT("a floor piece excludes grate-only geometry"), Get(MakePiece(ELevelRoomPieceKind::Floor)), ALevelGreyTile::StaticClass());
	TestEqual(TEXT("grate piece resolves to dedicated actor"), Get(MakePiece(ELevelRoomPieceKind::Grate)), ALevelGrate::StaticClass());
	TestNull(TEXT("no ramp tile: nothing"), Get(MakePiece(ELevelRoomPieceKind::Ramp)));
	TestNull(TEXT("no set: nothing for a floor"), LevelRoomPiecePrefabs::GetPrefab(nullptr, MakePiece(ELevelRoomPieceKind::Floor), 3).Get());
	return true;
}

#endif
