// Decor by the walls in every room and corridor, not only on arenas (LevelGenerationRules B11): rooms without a style take
// the biome's decor tiles, FLevelRoomsParams::UnstyledDecorPerCell per cell; never in a shaft, on a ramp or stair cell, in
// a corridor cell cut by a chamfer, or at a doorway.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "RunBuildTestFixture.h"
#include "Engine/TargetPoint.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsWallDecorTest, "TypicalShooter.LevelRooms.WallDecor", RunBuildTest::Flags)
bool FLevelRoomsWallDecorTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	ULevelTileSet* Set = NewObject<ULevelTileSet>(Biome);
	ULevelTile* Tile = NewObject<ULevelTile>(Set);
	Tile->Role = ELevelTileRole::Decor;
	Tile->Prefab = ATargetPoint::StaticClass();
	Set->Tiles.Add(Tile);
	Biome->Rooms.TileSet = Set;
	ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->bGenerateOnBeginPlay = false;
	Builder->Rooms = LevelRoomsTest::MakeParams();
	TestEqual(TEXT("Unstyled rooms: up to one decor per cell by default"), Builder->Rooms.UnstyledDecorPerCell.Max, 1);
	Builder->Rooms.UnstyledDecorPerCell = {1, 1};
	Builder->FinishSpawning(FTransform::Identity);

	TMap<ELevelRoomKind, int32> PerKind;
	for (int32 Seed = 1; Seed <= 3; ++Seed)
	{
		Builder->GenerateAndBuild(Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		const FLevelRoomGeometry& Geometry = Builder->GetGeometry();
		TSet<FLevelCell> ChamferCells;
		TArray<FVector> Doorways;
		for (const FLevelRoomPiece& Piece : LevelRoomPieces::Collect(Layout))
		{
			if (Piece.Kind == ELevelRoomPieceKind::Chamfer)
			{
				ChamferCells.Add(Piece.Cell);
			}
			if (Piece.Kind == ELevelRoomPieceKind::Doorway)
			{
				Doorways.Add(Geometry.GetFaceTransform(Piece.Cell, Piece.Dir).GetLocation());
			}
		}
		TMap<FLevelCell, int32> PerCell;
		for (const AActor* Actor : Builder->GetPieces())
		{
			if (!Actor || !Actor->IsA<ATargetPoint>())
			{
				continue;
			}
			const FLevelCell Cell = Geometry.FindCell(Actor->GetActorLocation() + FVector(0.0, 0.0, 1.0));
			const int32 Block = Layout.GetBlockAt(Cell);
			if (!TestTrue(TEXT("Decor stands in a block"), Layout.Blocks.IsValidIndex(Block)))
			{
				continue;
			}
			const FString What = FString::Printf(TEXT("Seed %d decor in block %d"), Seed, Block);
			++PerKind.FindOrAdd(Layout.Blocks[Block].Kind);
			++PerCell.FindOrAdd(Cell);
			TestFalse(What + TEXT(": not in a shaft"), Layout.Blocks[Block].IsShaft());
			TestFalse(What + TEXT(": not on a ramp / stairs"), Layout.IsRampCell(Cell) || Layout.IsStairCell(Cell));
			TestFalse(What + TEXT(": not in a chamfered corridor cell"), ChamferCells.Contains(Cell));
			for (const FVector& Doorway : Doorways)
			{
				TestTrue(What + TEXT(": away from doorways"), FVector::Dist(Actor->GetActorLocation(), Doorway) > Geometry.TileSize * 0.3f);
			}
		}
		for (const TPair<FLevelCell, int32>& Entry : PerCell)
		{
			TestEqual(FString::Printf(TEXT("Seed %d: one decor per cell"), Seed), Entry.Value, 1);
		}
	}
	TestTrue(TEXT("Decor in corridors"), PerKind.FindRef(ELevelRoomKind::Corridor) > 0);
	TestTrue(TEXT("Decor in normal rooms"), PerKind.FindRef(ELevelRoomKind::Normal) > 0);
	TestTrue(TEXT("Decor on arenas"), PerKind.FindRef(ELevelRoomKind::BigArena) + PerKind.FindRef(ELevelRoomKind::SmallArena) > 0);
	return true;
}

#endif
