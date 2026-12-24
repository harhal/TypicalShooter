// Tests for a level built from a biome's tile set (LevelTiles R3): role tiles replace biome fields and picks stay deterministic.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "ChamferTestContent.h"
#include "TileTestContent.h"
#include "EngineUtils.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelTilesBuiltTest
{
	ULevelTile* AddTile(ULevelTileSet& Set, const ELevelTileRole Role, UClass* Prefab, const TArray<ELevelRoomKind>& RoomKinds = {})
	{
		ULevelTile* Tile = NewObject<ULevelTile>();
		Tile->Role = Role;
		Tile->Prefab = Prefab;
		(void)RoomKinds;
		Set.AddTile(Tile);
		return Tile;
	}

	/** TileSet with plain static mesh actors for the base roles it lacks; chamfers grey. */
	ULevelBiome* MakeBiome(ULevelTileSet* TileSet)
	{
		ULevelBiome* Biome = LevelBiomeTest::MakeBiome();
		LevelBiomeTest::UseTileSet(*Biome, TileSet, {{ELevelTileRole::ChamferCorner, TSoftClassPtr<AActor>(ChamferTestContent::GetPlain())}, {ELevelTileRole::ChamferHalf, TSoftClassPtr<AActor>(ChamferTestContent::GetPlain())}});
		return Biome;
	}

	ALevelRoomsBuilder* Build(UWorld& World, const ULevelBiome* Biome)
	{
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(World);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->bGenerateOnBeginPlay = true;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	int32 Count(UWorld& World, const UClass* Class)
	{
		int32 Result = 0;
		for (TActorIterator<AActor> It(&World); It; ++It)
		{
			Result += IsValid(*It) && It->GetClass() == Class ? 1 : 0;
		}
		return Result;
	}

	int32 CountPieces(const TArray<FLevelRoomPiece>& Pieces, const ELevelRoomPieceKind Kind, const TOptional<ELevelRoomKind> RoomKind = {})
	{
		return Pieces.FilterByPredicate([&](const FLevelRoomPiece& Piece)
		{
			return Piece.Kind == Kind && (!RoomKind || Piece.RoomKind == *RoomKind);
		}).Num();
	}

	/** Class of every grey wall variant by location. */
	TMap<FIntVector, UClass*> GetWallClasses(UWorld& World)
	{
		TMap<FIntVector, UClass*> Result;
		for (TActorIterator<ALevelTilePrefabActor> It(&World); It; ++It)
		{
			if (It->IsA(TileTestContent::GetPrefab(ELevelTileRole::Wall)) || It->IsA(ChamferTestContent::GetPlain()))
			{
				const FVector Location = It->GetActorLocation();
				Result.Add(FIntVector(FMath::RoundToInt(Location.X), FMath::RoundToInt(Location.Y), FMath::RoundToInt(Location.Z)), It->GetClass());
			}
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesBuiltFromSetTest, "TypicalShooter.LevelTiles.BuiltFromSet",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesBuiltFromSetTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	AddTile(*Set, ELevelTileRole::Wall, TileTestContent::GetPrefab(ELevelTileRole::Wall));
	AddTile(*Set, ELevelTileRole::Floor, TileTestContent::GetPrefab(ELevelTileRole::Floor));
	const ULevelBiome* Biome = MakeBiome(Set);
	ALevelRoomsBuilder* Builder = Build(World, Biome);

	const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Builder->GetLayout());
	TestTrue(TEXT("The level has walls"), CountPieces(Pieces, ELevelRoomPieceKind::Wall) > 10);
	// Railings are wall tiles, grates floor tiles in their variant (BiomeSettings T2b).
	TestEqual(TEXT("Every wall from the wall tile"), Count(World, TileTestContent::GetPrefab(ELevelTileRole::Wall)),
		CountPieces(Pieces, ELevelRoomPieceKind::Wall) + CountPieces(Pieces, ELevelRoomPieceKind::Railing));
	TestEqual(TEXT("All floors use the floor role's prefab"), Count(World, TileTestContent::GetPrefab(ELevelTileRole::Floor)),
		CountPieces(Pieces, ELevelRoomPieceKind::Floor) + CountPieces(Pieces, ELevelRoomPieceKind::Grate));

	int32 Chamfers = 0;
	for (const FLevelRoomPiece& Piece : Pieces)
	{
		// A chamfer of N layers is a stack of N prefabs (ChamferKinds R4).
		Chamfers += Piece.Kind == ELevelRoomPieceKind::Chamfer ? Piece.Layers : 0;
	}
	TestEqual(TEXT("Chamfer pieces form the cut corners directly, a prefab per layer"), Count(World, ChamferTestContent::GetPlain()), Chamfers);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesBuiltSameTilesTest, "TypicalShooter.LevelTiles.BuiltSameTiles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesBuiltSameTilesTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesBuiltTest;
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	AddTile(*Set, ELevelTileRole::Wall, TileTestContent::GetPrefab(ELevelTileRole::Wall));
	AddTile(*Set, ELevelTileRole::Wall, ChamferTestContent::GetPlain());
	const ULevelBiome* Biome = MakeBiome(Set);

	TMap<FIntVector, UClass*> Builds[2];
	for (TMap<FIntVector, UClass*>& Walls : Builds)
	{
		ShootingTest::FWorldFixture Fixture(true);
		Build(*Fixture.World, Biome);
		Walls = GetWallClasses(*Fixture.World);
	}
	TestTrue(TEXT("The level has walls"), Builds[0].Num() > 10);
	TSet<UClass*> Variants;
	for (const TPair<FIntVector, UClass*>& Wall : Builds[0])
	{
		Variants.Add(Wall.Value);
		UClass* const* Other = Builds[1].Find(Wall.Key);
		TestTrue(FString::Printf(TEXT("Same wall tile at %s"), *Wall.Key.ToString()), Other && *Other == Wall.Value);
	}
	TestEqual(TEXT("Both variants used"), Variants.Num(), 2);
	return true;
}

#endif
