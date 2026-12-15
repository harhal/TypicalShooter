// Tests for the prefab of a piece (LevelTiles R3, BiomeSettings R7): a tile of the room style's set; railings and grates
// fall back to the grey ones, other roles without a tile to nothing.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "GameFramework/Actor.h"
#include "LevelGen/GreyBox/LevelGreyTile.h"
#include "LevelGen/GreyBox/LevelGreyEdge.h"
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
	// A railing is a wall tile, a grate a floor tile: the prefab turns into them from its context (BiomeSettings T2b).
	TestEqual(TEXT("a railing takes the wall tile"), Get(MakePiece(ELevelRoomPieceKind::Railing)), ALevelGreyTile::StaticClass());
	TestEqual(TEXT("a grate takes the floor tile"), Get(MakePiece(ELevelRoomPieceKind::Grate)), AActor::StaticClass());
	TestEqual(TEXT("without a set the railing is the grey wall"), LevelRoomPiecePrefabs::GetPrefab(nullptr, MakePiece(ELevelRoomPieceKind::Railing), 3).Get(),
		ALevelGreyEdge::StaticClass());
	TestEqual(TEXT("without a set the grate is the grey floor"), LevelRoomPiecePrefabs::GetPrefab(nullptr, MakePiece(ELevelRoomPieceKind::Grate), 3).Get(),
		ALevelGreyTile::StaticClass());
	TestNull(TEXT("no ramp tile: nothing"), Get(MakePiece(ELevelRoomPieceKind::Ramp)));
	TestNull(TEXT("no set: nothing for a floor"), LevelRoomPiecePrefabs::GetPrefab(nullptr, MakePiece(ELevelRoomPieceKind::Floor), 3).Get());
	return true;
}

#endif
