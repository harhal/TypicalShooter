// Tests for arena style decor in the layered level builder (bare world): decor along the walls of arena cells only, the
// per-cell count, away from doorways, the same on every build of a seed (Run R14).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunBuildTestFixture.h"
#include "Engine/TargetPoint.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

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

	/** A puzzle trigger takes this wall (ArenaPuzzles R1). */
	bool IsTriggerSlot(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		return Layout.Puzzles.ContainsByPredicate([&](const FLevelArenaPuzzle& Puzzle) { return Puzzle.Triggers.Contains(FLevelTriggerSlot{Cell, Dir}); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBuildArenaDecorTest, "TypicalShooter.Run.Build.ArenaDecor", RunBuildTest::Flags)
bool FRunBuildArenaDecorTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = MakeBiome();
	ULevelArenaStyle* Style = NewObject<ULevelArenaStyle>();
	FLevelArenaDecor& Decor = Style->Decor.AddDefaulted_GetRef();
	Decor.Prefab = ATargetPoint::StaticClass();
	Style->MinDecorPerCell = Style->MaxDecorPerCell = 1;
	FLevelArenaStyleEntry Entry;
	Entry.Style = Style;
	Biome->Rooms.BigArenaStyles = {Entry};
	Biome->Rooms.SmallArenaStyles = {Entry};
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const FLevelRoomGeometry& Geometry = Builder->GetGeometry();

	// Arena cells with a wall get exactly one decor each; doorways and puzzle trigger slots are no spot.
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
		const FLevelTriggerSlot Sides[] = {{Piece.Cell, Piece.Dir}, {LevelCells::GetNeighbor(Piece.Cell, Piece.Dir), LevelCells::Opposite(Piece.Dir)}};
		for (const FLevelTriggerSlot& Side : Sides)
		{
			const int32 Block = Layout.GetBlockAt(Side.Cell);
			if (Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena() && !RunDecorBuildTest::IsTriggerSlot(Layout, Side.Cell, Side.Dir))
			{
				WalledArenaCells.Add(Side.Cell);
			}
		}
	}
	const TArray<FVector> Placed = RunDecorBuildTest::GetDecor(*Builder);
	if (!TestEqual(TEXT("One decor per walled arena cell"), Placed.Num(), WalledArenaCells.Num()) || Placed.IsEmpty())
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
	TestEqual(TEXT("Each walled arena cell decorated once"), DecoratedCells.Num(), WalledArenaCells.Num());

	Builder->GenerateAndBuild(Layout.Seed);
	TestTrue(TEXT("The same on a rebuild of the seed"), RunDecorBuildTest::GetDecor(*Builder) == Placed);
	return true;
}

#endif
