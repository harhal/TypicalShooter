// Tests for the pieces of tall rooms and overlooks (LevelStructures R11, R12): no floor in the air, the air walled on
// its own layer (walls two layers high), railings on overlook faces, a corridor's chamfers leaving its railings free,
// and the builder spawning a railing actor per overlook.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "TileTestContent.h"
#include "EngineUtils.h"
#include "LevelRoomsTestFixture.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace LevelRoomsBuildVerticalTest
{
	int32 CountFacePieces(const TArray<FLevelRoomPiece>& Pieces, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
		return Pieces.FilterByPredicate([&](const FLevelRoomPiece& Piece)
		{
			const bool bFace = Piece.Kind == ELevelRoomPieceKind::Wall || Piece.Kind == ELevelRoomPieceKind::Railing
				|| Piece.Kind == ELevelRoomPieceKind::Doorway;
			return bFace && ((Piece.Cell == Cell && Piece.Dir == Dir) || (Piece.Cell == Other && Piece.Dir == LevelCells::Opposite(Dir)));
		}).Num();
	}

	void CheckAir(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces)
	{
		for (int32 Room = 0; Room < Layout.Blocks.Num(); ++Room)
		{
			for (const FLevelCell& Air : Layout.Blocks[Room].Air)
			{
				const FString Where = FString::Printf(TEXT("Seed %d, air %s"), Layout.Seed, *Air.ToString());
				Test.TestFalse(Where + TEXT(": only walls in the air"), Pieces.ContainsByPredicate([&Air](const FLevelRoomPiece& Piece)
				{
					return Piece.Cell == Air && Piece.Kind != ELevelRoomPieceKind::Wall;
				}));
				for (int32 Dir = 0; Dir < HexFaces::Num; ++Dir)
				{
					const ELevelCellDir Face = LevelCells::FromIndex(Dir);
					const bool bOwnAir = Layout.GetAirBlockAt(LevelCells::GetNeighbor(Air, Face)) == Room;
					Test.TestEqual(Where + TEXT(": one wall / railing on every face but to its own air"), CountFacePieces(Pieces, Air, Face), bOwnAir ? 0 : 1);
				}
			}
		}
	}

	void CheckRailings(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces)
	{
		const FString Where = FString::Printf(TEXT("Seed %d"), Layout.Seed);
		Test.TestEqual(Where + TEXT(": a railing per overlook"),
			Pieces.FilterByPredicate([](const FLevelRoomPiece& Piece) { return Piece.Kind == ELevelRoomPieceKind::Railing; }).Num(), Layout.Overlooks.Num());
		for (const FLevelOverlook& Overlook : Layout.Overlooks)
		{
			Test.TestTrue(Where + TEXT(": the railing on the overlook face"), Pieces.ContainsByPredicate([&Overlook](const FLevelRoomPiece& Piece)
			{
				return Piece.Kind == ELevelRoomPieceKind::Railing && Piece.Cell == Overlook.Cell && Piece.Dir == Overlook.Dir;
			}));
			if (!Layout.Blocks[Layout.GetBlockAt(Overlook.Cell)].IsCorridor())
			{
				continue;
			}
			int32 Mask = LevelRoomPieces::GetOpenFaces(Layout, Overlook.Cell);
			for (const FLevelOverlook& Other : Layout.Overlooks)
			{
				Mask |= Other.Cell == Overlook.Cell ? 1 << static_cast<int32>(Other.Dir) : 0;
			}
			Test.TestEqual(Where + TEXT(": a corridor's chamfers leave its railings open"),
				Pieces.FilterByPredicate([&Overlook](const FLevelRoomPiece& Piece) { return Piece.Kind == ELevelRoomPieceKind::Chamfer && Piece.Cell == Overlook.Cell; }).Num(),
				LevelCorridorOutline::GetChamfers(Mask).Num());
		}
	}

	ULevelBiome* MakeBiome()
	{
		// Grey walls: a wall tile turns into a railing over an overlook (BiomeSettings T2b).
		ULevelBiome* Biome = LevelBiomeTest::MakeBiome(LevelBiomeTest::MakeSet({{ELevelTileRole::Wall, TSoftClassPtr<AActor>(TileTestContent::GetPrefab(ELevelTileRole::Wall))}}));
		// Tall arenas from the style (BiomeSettings R10a).
		LevelBiomeTest::GetArenaStyle(*Biome).Height = ELevelRoomHeight::Tall;
		return Biome;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsBuildVerticalTest, "TypicalShooter.LevelRooms.Build.Vertical", LevelRoomsTest::Flags)
bool FLevelRoomsBuildVerticalTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsBuildVerticalTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::Tall});
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
			CheckAir(*this, Layout, Pieces);
			CheckRailings(*this, Layout, Pieces);
		}
	}

	ShootingTest::FWorldFixture Fixture(true);
	ALevelRoomsBuilder* Builder = nullptr;
	for (int32 Seed = 7; Seed < 7 + LevelRoomsTest::SeedCount; ++Seed) // the first seed whose level has overlooks
	{
		if (Builder)
		{
			Builder->Destroy();
		}
		Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = MakeBiome();
		Builder->Seed = Seed;
		Builder->bGenerateOnBeginPlay = true;
		Builder->FinishSpawning(FTransform::Identity);
		if (!Builder->GetLayout().Overlooks.IsEmpty())
		{
			break;
		}
	}
	int32 Railings = 0;
	for (const AActor* Piece : Builder->GetPieces())
	{
		const ALevelTilePrefabActor* Tile = Cast<ALevelTilePrefabActor>(Piece);
		Railings += IsValid(Tile) && Tile->GetTileContext().Variant == ELevelTileVariant::Overlook ? 1 : 0;
	}
	TestTrue(TEXT("The level has overlooks"), Builder->GetLayout().Overlooks.Num() > 0);
	// Overlooks and two layer arena terraces have railings: every railing piece is a wall tile in the Overlook variant.
	const int32 RailingPieces = LevelRoomPieces::Collect(Builder->GetLayout()).FilterByPredicate([](const FLevelRoomPiece& Piece)
	{
		return Piece.Kind == ELevelRoomPieceKind::Railing;
	}).Num();
	TestTrue(TEXT("A railing piece per overlook at least"), RailingPieces >= Builder->GetLayout().Overlooks.Num());
	TestEqual(TEXT("The builder spawns a wall tile as a railing per railing piece (BiomeSettings T2b)"), Railings, RailingPieces);
	return true;
}

#endif
