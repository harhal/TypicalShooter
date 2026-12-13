// Tests for arena style decor in the layered level builder (bare world): decor along the walls of arena cells only, the
// per-cell count, away from doorways, the same on every build of a seed (Run R14); decor, walls and pillars from the arena
// style's tile set over the biome's (PuzzleSlots R4, R5).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunBuildTestFixture.h"
#include "Engine/TargetPoint.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Engine/Note.h"
#include "LevelTilesTestPillar.h"

namespace RunDecorBuildTest
{
	TArray<FVector> GetDecor(const ALevelRoomsBuilder& Builder)
	{
		TArray<FVector> Result;
		for (const AActor* Actor : Builder.GetPieces())
		{
			if (Actor && Actor->IsA<ATargetPoint>())
			{
				Result.Add(Actor->GetActorLocation());
			}
		}
		return Result;
	}

	ULevelTileSet* MakeSet(const TArray<TPair<ELevelTileRole, UClass*>>& Tiles)
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		for (const TPair<ELevelTileRole, UClass*>& Entry : Tiles)
		{
			ULevelTile* Tile = NewObject<ULevelTile>(Set);
			Tile->Role = Entry.Key;
			Tile->Prefab = Entry.Value;
			Set->Tiles.Add(Tile);
		}
		return Set;
	}

	ULevelArenaStyle* MakeStyle(ULevelBiome& Biome, const ULevelTileSet* Set)
	{
		ULevelArenaStyle* Style = NewObject<ULevelArenaStyle>();
		Style->TileSet = Set;
		Style->MinDecorPerCell = Style->MaxDecorPerCell = 1;
		FLevelArenaStyleEntry Entry;
		Entry.Style = Style;
		Biome.Rooms.BigArenaStyles = {Entry};
		Biome.Rooms.SmallArenaStyles = {Entry};
		return Style;
	}

	int32 CountOf(const ALevelRoomsBuilder& Builder, const UClass* Class)
	{
		return Builder.GetPieces().FilterByPredicate([Class](const AActor* Actor) { return Actor && Actor->GetClass() == Class; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildArenaDecorTest, "TypicalShooter.Run.Build.ArenaDecor", RunBuildTest::Flags)
bool FRunBuildArenaDecorTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = MakeBiome();
	RunDecorBuildTest::MakeStyle(*Biome, RunDecorBuildTest::MakeSet({{ELevelTileRole::Decor, ATargetPoint::StaticClass()}}));
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const FLevelRoomGeometry& Geometry = Builder->GetGeometry();

	// Arena cells with a wall get exactly one decor each; doorways are no spot.
	TSet<FLevelCell> WalledArenaCells;
	TArray<FVector> Doorways;
	for (const FLevelRoomPiece& Piece : LevelRoomPieces::Collect(Layout))
	{
		if (Piece.Kind == ELevelRoomPieceKind::Doorway)
		{
			Doorways.Add(Geometry.GetFaceTransform(Piece.Cell, Piece.Dir).GetLocation());
		}
		if (Piece.Kind != ELevelRoomPieceKind::Wall)
		{
			continue;
		}
		for (const FLevelCell& Side : {Piece.Cell, LevelCells::GetNeighbor(Piece.Cell, Piece.Dir)})
		{
			const int32 Block = Layout.GetBlockAt(Side);
			if (Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena())
			{
				WalledArenaCells.Add(Side);
			}
		}
	}
	// A puzzle trigger short of walls may take a decor's wall (PuzzleSlots R8): its cell may stay undecorated.
	TSet<FLevelCell> TriggerCells;
	for (const AArenaPuzzle* Puzzle : Builder->GetPuzzles())
	{
		// None where a reward room's wall is destructible instead (LevelGenerationRules A8).
		if (!Puzzle)
		{
			continue;
		}
		for (const AArenaPuzzleTrigger* Trigger : Puzzle->Triggers)
		{
			TriggerCells.Add(Geometry.FindCell(Trigger->GetActorLocation() + FVector(0.f, 0.f, 1.f)));
		}
	}
	const TArray<FVector> Placed = RunDecorBuildTest::GetDecor(*Builder);
	TSet<FLevelCell> Expected;
	for (const FLevelCell& Cell : WalledArenaCells)
	{
		const bool bDecorated = Placed.ContainsByPredicate([&](const FVector& Location) { return Geometry.FindCell(Location + FVector(0.f, 0.f, 1.f)) == Cell; });
		if (bDecorated || !TriggerCells.Contains(Cell))
		{
			Expected.Add(Cell);
		}
	}
	if (!TestEqual(TEXT("One decor per walled arena cell (but where a trigger took its wall)"), Placed.Num(), Expected.Num()) || Placed.IsEmpty())
	{
		return false;
	}
	int32 Misplaced = 0, AtDoorways = 0;
	TSet<FLevelCell> DecoratedCells;
	for (const FVector& Location : Placed)
	{
		const FLevelCell Cell = Geometry.FindCell(Location + FVector(0.f, 0.f, 1.f));
		DecoratedCells.Add(Cell);
		const FVector Center = Geometry.GetCellLocation(Cell);
		const float FromCenter = FVector::Dist2D(Location, Center);
		Misplaced += WalledArenaCells.Contains(Cell) && FMath::IsNearlyEqual(Location.Z, Center.Z, 1.f)
			&& FromCenter > Geometry.TileSize * 0.25f ? 0 : 1;
		for (const FVector& Doorway : Doorways)
		{
			AtDoorways += FVector::Dist(Location, Doorway) < Geometry.TileSize * 0.3f ? 1 : 0;
		}
	}
	TestEqual(TEXT("On an arena cell's floor, by a wall"), Misplaced, 0);
	TestEqual(TEXT("Not at a doorway"), AtDoorways, 0);
	TestEqual(TEXT("Each walled arena cell decorated once"), DecoratedCells.Num(), Expected.Num());

	Builder->GenerateAndBuild(Layout.Seed);
	TestTrue(TEXT("The same on a rebuild of the seed"), RunDecorBuildTest::GetDecor(*Builder) == Placed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildBiomeDecorTest, "TypicalShooter.Run.Build.BiomeDecor", RunBuildTest::Flags)
bool FRunBuildBiomeDecorTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = MakeBiome();
	Biome->Rooms.TileSet = RunDecorBuildTest::MakeSet({{ELevelTileRole::Decor, ATargetPoint::StaticClass()}});
	RunDecorBuildTest::MakeStyle(*Biome, nullptr);
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	TestTrue(TEXT("A style without a set takes the biome's decor tiles"), RunDecorBuildTest::GetDecor(*Builder).Num() > 0);

	RunDecorBuildTest::MakeStyle(*Biome, RunDecorBuildTest::MakeSet({{ELevelTileRole::Wall, ANote::StaticClass()}}));
	Builder->GenerateAndBuild(7);
	TestTrue(TEXT("A style set without decor still takes the biome's"), RunDecorBuildTest::GetDecor(*Builder).Num() > 0);

	// Walls of arena cells (either side, a tall arena's air too: as the arena's theme) from the style's set, the others from
	// the biome.
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	auto IsArena = [&Layout](const FLevelCell& Cell)
	{
		const int32 Owner = Layout.GetBlockAt(Cell);
		const int32 Block = Owner != INDEX_NONE ? Owner : Layout.GetAirBlockAt(Cell);
		return Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena();
	};
	int32 ArenaWalls = 0;
	for (const FLevelRoomPiece& Piece : LevelRoomPieces::Collect(Layout))
	{
		ArenaWalls += Piece.Kind == ELevelRoomPieceKind::Wall && (IsArena(Piece.Cell) || IsArena(LevelCells::GetNeighbor(Piece.Cell, Piece.Dir)))
			? 1 : 0;
	}
	TestTrue(TEXT("The level has arena walls"), ArenaWalls > 0);
	TestEqual(TEXT("Arena walls come from the style's set"), RunDecorBuildTest::CountOf(*Builder, ANote::StaticClass()), ArenaWalls);
	TestTrue(TEXT("Other walls from the biome"), RunDecorBuildTest::CountOf(*Builder, AStaticMeshActor::StaticClass()) > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsPillarTileTest, "TypicalShooter.LevelRooms.PillarTile", RunBuildTest::Flags)
bool FLevelRoomsPillarTileTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = MakeBiome();
	Biome->Rooms.TileSet = RunDecorBuildTest::MakeSet({{ELevelTileRole::Pillar, ALevelTilesTestPillar::StaticClass()}});
	ALevelRoomsBuilder* Builder = nullptr;
	int32 Pillars = 0;
	for (int32 Seed = 1; Seed < 40 && Pillars == 0; ++Seed)
	{
		Builder = Builder ? Builder : SpawnBuilder(*Fixture.World, nullptr, Biome, Seed);
		Builder->GenerateAndBuild(Seed);
		Pillars = Builder->GetLayout().Covers.FilterByPredicate([](const FLevelCoverSpot& Spot) { return Spot.IsPillar(); }).Num();
	}
	if (!TestTrue(TEXT("Some seed has pillars"), Pillars > 0))
	{
		return false;
	}
	int32 FromTile = 0, Others = 0;
	for (const ALevelCover* Cover : Builder->GetCovers())
	{
		const bool bPillar = Cover && Cover->GetKind() == ELevelCoverKind::Pillar;
		FromTile += bPillar && Cover->IsA<ALevelTilesTestPillar>() ? 1 : 0;
		Others += !bPillar && Cover && Cover->IsA<ALevelTilesTestPillar>() ? 1 : 0;
	}
	TestEqual(TEXT("Every pillar from the pillar tile"), FromTile, Pillars);
	TestEqual(TEXT("Other cover from the biome's class"), Others, 0);

	ULevelTile* NotCover = NewObject<ULevelTile>();
	NotCover->Role = ELevelTileRole::Pillar;
	NotCover->Prefab = ATargetPoint::StaticClass();
	const TArray<FLevelTileIssue> Issues = LevelTileValidation::CheckInWorld(*Fixture.World, *NotCover, Builder->GetGeometry());
	TestTrue(TEXT("A pillar tile that is no cover is an error"), Issues.ContainsByPredicate([](const FLevelTileIssue& Issue)
	{
		return Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(TEXT("ALevelCover"));
	}));
	return true;
}

#endif
