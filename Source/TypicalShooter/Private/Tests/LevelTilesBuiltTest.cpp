// Tests for a level built from a biome's tile set (LevelTiles R3): tiles replace the biome's fields, filtered tiles win,
// niches come from the set, the same level picks the same tiles.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/GreyBox/LevelGreyChamfer.h"
#include "LevelGen/GreyBox/LevelGreyEdge.h"
#include "LevelGen/GreyBox/LevelGreyNiche.h"
#include "LevelGen/GreyBox/LevelGreyRamp.h"
#include "LevelGen/GreyBox/LevelGreyStripe.h"
#include "LevelGen/Rooms/LevelCorridorDecor.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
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
		Tile->RoomKinds = RoomKinds;
		Set.Tiles.Add(Tile);
		return Tile;
	}

	/** Every old field a plain static mesh actor; chamfers grey, niches only in TileSet. */
	ULevelBiome* MakeBiome(const ULevelTileSet* TileSet)
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		const TSoftClassPtr<AActor> Plain(AStaticMeshActor::StaticClass());
		Biome->Rooms.Floor = Biome->Rooms.Ramp = Biome->Rooms.Wall = Biome->Rooms.Doorway = Plain;
		Biome->Rooms.Stripe = Biome->Rooms.DoorStripe = Plain;
		Biome->Rooms.Chamfer = TSoftClassPtr<AActor>(ALevelGreyChamfer::StaticClass());
		Biome->Rooms.CorridorDecorShare = 1.f;
		Biome->Rooms.TileSet = TileSet;
		return Biome;
	}

	ALevelRoomsBuilder* Build(UWorld& World, const ULevelBiome* Biome)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->bGenerateOnBeginPlay = true;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	template <typename T>
	int32 Count(UWorld& World)
	{
		int32 Result = 0;
		for (TActorIterator<T> It(&World); It; ++It)
		{
			Result += IsValid(*It) && It->GetClass() == T::StaticClass() ? 1 : 0;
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
		for (TActorIterator<ALevelGreyBox> It(&World); It; ++It)
		{
			if (It->IsA<ALevelGreyEdge>() || It->IsA<ALevelGreyStripe>())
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
	AddTile(*Set, ELevelTileRole::Wall, ALevelGreyEdge::StaticClass());
	AddTile(*Set, ELevelTileRole::Floor, ALevelGreyRamp::StaticClass(), {ELevelRoomKind::BigArena});
	AddTile(*Set, ELevelTileRole::Niche, ALevelGreyNiche::StaticClass());
	const ULevelBiome* Biome = MakeBiome(Set);
	ALevelRoomsBuilder* Builder = Build(World, Biome);

	const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Builder->GetLayout());
	TestTrue(TEXT("The level has walls"), CountPieces(Pieces, ELevelRoomPieceKind::Wall) > 10);
	TestEqual(TEXT("Every wall from the wall tile"), Count<ALevelGreyEdge>(World), CountPieces(Pieces, ELevelRoomPieceKind::Wall));
	TestEqual(TEXT("Big arena floors from the arena floor tile, others from the biome"), Count<ALevelGreyRamp>(World),
		CountPieces(Pieces, ELevelRoomPieceKind::Floor, ELevelRoomKind::BigArena));

	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const TArray<FLevelCorridorDecorSlot> Slots = LevelCorridorDecor::PickSlots(Pieces, Builder->GetLayout().Seed,
		FLevelPieceSpawner::MakeCorridorDecorRoll(Biome->Rooms, Geometry.TileSize / UE_SQRT_3));
	TestTrue(TEXT("Niche tiles alone give decor slots"), Slots.Num() > 5);
	TestEqual(TEXT("A niche tile in every slot"), Count<ALevelGreyNiche>(World), Slots.Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesBuiltSameTilesTest, "TypicalShooter.LevelTiles.BuiltSameTiles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesBuiltSameTilesTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesBuiltTest;
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	AddTile(*Set, ELevelTileRole::Wall, ALevelGreyEdge::StaticClass());
	AddTile(*Set, ELevelTileRole::Wall, ALevelGreyStripe::StaticClass());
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
