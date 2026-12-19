// SpawnPoint cells of a room core (CoreEditor R2): they count towards the arena's spawn places, so it gets fewer spawn tiles.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "RunBuildTestFixture.h"
#include "Engine/DecalActor.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomCores.h"
#include "LevelGen/Tiles/LevelCoreTile.h"

namespace LevelCoresSpawnCellsTest
{
	constexpr int32 StyleSpawnTiles = 3;

	/** Anchor Solid, its right and top right neighbours SpawnPoint. */
	ULevelCoreTile* MakeHall(UObject* Outer)
	{
		ULevelCoreTile* Core = NewObject<ULevelCoreTile>(Outer);
		Core->Prefab = ADecalActor::StaticClass();
		Core->Cells = {
			{FHhAxialCoord(0, 0), ELevelTileCellRole::Solid},
			{FHhAxialCoord(1, 0), ELevelTileCellRole::SpawnPoint},
			{FHhAxialCoord(1, -1), ELevelTileCellRole::SpawnPoint},
		};
		return Core;
	}

	int32 CountSpawnTiles(const ALevelRoomsBuilder& Builder, const int32 Block)
	{
		return Builder.GetSpawnTileCells().FilterByPredicate([&](const FLevelCell& Cell) { return Builder.GetLayout().GetBlockAt(Cell) == Block; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresSpawnCellsTest, "TypicalShooter.LevelCores.SpawnCells", RunBuildTest::Flags)
bool FLevelCoresSpawnCellsTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoresSpawnCellsTest;
	int32 CoreArenas = 0;
	int32 Spared = 0;
	for (int32 Seed = 1; Seed <= 6; ++Seed)
	{
		ShootingTest::FWorldFixture Fixture(true);
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		ULevelArenaStyle* HallStyle = DuplicateObject<ULevelArenaStyle>(&LevelBiomeTest::GetArenaStyle(*Biome), Biome);
		HallStyle->SmallArenaSpawnTiles = HallStyle->BigArenaSpawnTiles = StyleSpawnTiles;
		FLevelArenaStyleEntry Entry;
		Entry.Style = HallStyle;
		Biome->Rooms.BigArenaStyles = {Entry};
		Biome->Rooms.SmallArenaStyles = {Entry};
		LevelBiomeTest::AddToStyle(*HallStyle, MakeHall(Biome));

		ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = Seed;
		Builder->Rooms.Cores = FLevelCoreChances::All(1.f);
		Builder->FinishSpawning(FTransform::Identity);

		const TMap<int32, int32> Counts = Builder->GetSpawnTileCounts();
		for (const FLevelCorePlacement& Placement : Builder->GetCorePlacements())
		{
			if (!Builder->GetLayout().Blocks[Placement.Block].IsArena())
			{
				continue;
			}
			++CoreArenas;
			const FString What = FString::Printf(TEXT("Seed %d block %d"), Seed, Placement.Block);
			TestEqual(What + TEXT(": the core's two spawn cells are counted"), Counts.FindRef(Placement.Block), StyleSpawnTiles - 2);
			TestTrue(What + TEXT(": at most one spawn tile"), CountSpawnTiles(*Builder, Placement.Block) <= StyleSpawnTiles - 2);
			Spared += CountSpawnTiles(*Builder, Placement.Block) == StyleSpawnTiles - 2 ? 1 : 0;
		}
	}
	TestTrue(TEXT("Cores stood in arenas"), CoreArenas > 0);
	TestTrue(TEXT("Some arenas got the rest of their spawn tiles"), Spared > 0);
	return true;
}

#endif
