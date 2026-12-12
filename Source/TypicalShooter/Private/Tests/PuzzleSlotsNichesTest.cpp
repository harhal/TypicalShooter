// Wall niches on arena walls (PuzzleSlots R6): picked per arena wall by the style's chance, built from wall niche tiles
// facing into the wall from the arena, no decor in front of them.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunBuildTestFixture.h"
#include "Engine/Note.h"
#include "Engine/TargetPoint.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelArenaWallNiches.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace PuzzleSlotsNichesTest
{
	ULevelArenaStyle* MakeStyle(ULevelBiome& Biome, const float Chance)
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		for (const TPair<ELevelTileRole, UClass*> Entry : {TPair<ELevelTileRole, UClass*>(ELevelTileRole::WallNiche, ANote::StaticClass()),
			TPair<ELevelTileRole, UClass*>(ELevelTileRole::Decor, ATargetPoint::StaticClass())})
		{
			ULevelTile* Tile = NewObject<ULevelTile>(Set);
			Tile->Role = Entry.Key;
			Tile->Prefab = Entry.Value;
			Set->Tiles.Add(Tile);
		}
		ULevelArenaStyle* Style = NewObject<ULevelArenaStyle>();
		Style->TileSet = Set;
		Style->WallNicheChance = Chance;
		Style->MinDecorPerCell = Style->MaxDecorPerCell = 1;
		FLevelArenaStyleEntry Entry;
		Entry.Style = Style;
		Biome.Rooms.BigArenaStyles = {Entry};
		Biome.Rooms.SmallArenaStyles = {Entry};
		return Style;
	}

	TArray<const AActor*> GetOf(const ALevelRoomsBuilder& Builder, const UClass* Class)
	{
		TArray<const AActor*> Result;
		for (const AActor* Actor : Builder.GetPieces())
		{
			if (Actor && Actor->GetClass() == Class)
			{
				Result.Add(Actor);
			}
		}
		return Result;
	}

	bool IsArenaCell(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		const int32 Block = Layout.GetBlockAt(Cell);
		return Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsArenaNichesTest, "TypicalShooter.PuzzleSlots.ArenaNiches", RunBuildTest::Flags)
bool FPuzzleSlotsArenaNichesTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsNichesTest;
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	MakeStyle(*Biome, 1.f);
	ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const FLevelRoomGeometry& Geometry = Builder->GetGeometry();
	const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);

	// Pure pick: every horizontal arena wall at chance 1, the arena's side; none at 0; the same for the same seed.
	int32 ArenaWalls = 0;
	for (const FLevelRoomPiece& Piece : Pieces)
	{
		ArenaWalls += Piece.Kind == ELevelRoomPieceKind::Wall && !LevelCells::IsVertical(Piece.Dir)
			&& (IsArenaCell(Layout, Piece.Cell) || IsArenaCell(Layout, LevelCells::GetNeighbor(Piece.Cell, Piece.Dir))) ? 1 : 0;
	}
	const TArray<FLevelWallNiche> All = LevelArenaWallNiches::Pick(Layout, Pieces, [](int32) { return 1.f; }, 5);
	TestTrue(TEXT("The level has arena walls"), ArenaWalls > 0);
	TestEqual(TEXT("Chance 1: every arena wall"), All.Num(), ArenaWalls);
	TestTrue(TEXT("... from the arena's side"), All.ContainsByPredicate([&Layout](const FLevelWallNiche& Niche) { return !IsArenaCell(Layout, Niche.Cell); }) == false);
	TestTrue(TEXT("Chance 0: none"), LevelArenaWallNiches::Pick(Layout, Pieces, [](int32) { return 0.f; }, 5).IsEmpty());
	const TArray<FLevelWallNiche> Half = LevelArenaWallNiches::Pick(Layout, Pieces, [](int32) { return 0.5f; }, 5);
	TestTrue(TEXT("Chance 0.5: some"), Half.Num() > 0 && Half.Num() < ArenaWalls);
	TestTrue(TEXT("The same for the same seed"), LevelArenaWallNiches::Pick(Layout, Pieces, [](int32) { return 0.5f; }, 5).Num() == Half.Num());

	// Built: a niche tile in place of each arena wall, facing into the wall (+X away from its arena cell), no decor.
	const TArray<const AActor*> Niches = GetOf(*Builder, ANote::StaticClass());
	TestEqual(TEXT("A niche tile in place of every arena wall"), Niches.Num(), ArenaWalls);
	int32 Facing = 0;
	for (const AActor* Niche : Niches)
	{
		const FVector Location = Niche->GetActorLocation();
		const FLevelCell Inside = Geometry.FindCell(Location - Niche->GetActorForwardVector() * 50.0 + FVector(0.0, 0.0, 1.0));
		Facing += IsArenaCell(Layout, Inside) ? 1 : 0;
	}
	TestEqual(TEXT("Each faces into its wall from the arena"), Facing, Niches.Num());
	TestEqual(TEXT("No decor in front of niches"), GetOf(*Builder, ATargetPoint::StaticClass()).Num(), 0);

	MakeStyle(*Biome, 0.f);
	Builder->GenerateAndBuild(7);
	TestEqual(TEXT("Chance 0: no niches built"), GetOf(*Builder, ANote::StaticClass()).Num(), 0);
	TestTrue(TEXT("... and decor again"), GetOf(*Builder, ATargetPoint::StaticClass()).Num() > 0);
	return true;
}

#endif
