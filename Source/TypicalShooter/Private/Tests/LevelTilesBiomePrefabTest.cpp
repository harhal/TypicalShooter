// Tests for the biome's prefab of a piece (LevelTiles R3: what the builder falls back to without a fitting tile).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/Actor.h"
#include "LevelGen/GreyBox/LevelGreyTile.h"
#include "LevelGen/Rooms/LevelGrate.h"
#include "LevelGen/Rooms/LevelRailing.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"

namespace LevelTilesBiomePrefabTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLevelRoomPiece MakePiece(const ELevelRoomPieceKind Kind, const ELevelRoomKind RoomKind = ELevelRoomKind::Normal, const int32 Door = INDEX_NONE)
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
	FLevelRoomsBiome Set;
	Set.Floor = AActor::StaticClass();
	FLevelRoomFloor ArenaFloor;
	ArenaFloor.Kind = ELevelRoomKind::BigArena;
	ArenaFloor.Prefab = ALevelGreyTile::StaticClass();
	Set.KindFloors.Add(ArenaFloor);
	Set.Wall = ALevelGreyTile::StaticClass();
	Set.Stripe = AActor::StaticClass();
	Set.DoorStripe = ALevelGreyTile::StaticClass();

	const auto Get = [&Set](const FLevelRoomPiece& Piece) { return LevelRoomPiecePrefabs::GetBiomePrefab(Set, Piece).Get(); };
	TestEqual(TEXT("floor"), Get(MakePiece(ELevelRoomPieceKind::Floor)), AActor::StaticClass());
	TestEqual(TEXT("arena floor"), Get(MakePiece(ELevelRoomPieceKind::Floor, ELevelRoomKind::BigArena)), ALevelGreyTile::StaticClass());
	TestEqual(TEXT("wall"), Get(MakePiece(ELevelRoomPieceKind::Wall)), ALevelGreyTile::StaticClass());
	TestEqual(TEXT("stripe"), Get(MakePiece(ELevelRoomPieceKind::Stripe, ELevelRoomKind::Corridor)), AActor::StaticClass());
	TestEqual(TEXT("door stripe"), Get(MakePiece(ELevelRoomPieceKind::Stripe, ELevelRoomKind::Corridor, 0)), ALevelGreyTile::StaticClass());
	TestEqual(TEXT("railing defaults to the grey one"), Get(MakePiece(ELevelRoomPieceKind::Railing)), ALevelRailing::StaticClass());
	TestEqual(TEXT("grate defaults to the grey one"), Get(MakePiece(ELevelRoomPieceKind::Grate)), ALevelGrate::StaticClass());
	TestNull(TEXT("unset ramp"), Get(MakePiece(ELevelRoomPieceKind::Ramp)));
	return true;
}

#endif
