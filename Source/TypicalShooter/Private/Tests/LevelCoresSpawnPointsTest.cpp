// Enemies appear only at spawn points (LevelGenerationRules B4a, B6): spawn tiles of the set on the fight blocks' cells
// and the cores' points; an arena without any skips its fight.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "EngineUtils.h"
#include "RunBuildTestFixture.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelTileTestActors.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Tests/TestEnemies.h"

namespace LevelCoresSpawnPointsTest
{
	ALevelRoomsBuilder* Build(UWorld& World, ULevelBiome* Biome, const float CoreChance)
	{
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(World);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->Rooms.Cores = FLevelCoreChances::All(CoreChance);
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	FLevelCell CellOf(const ALevelRoomsBuilder& Builder, const FTransform& Point)
	{
		return Builder.GetGeometry().FindCell(Point.GetLocation() + FVector(0.0, 0.0, 1.0));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresSpawnPointsTest, "TypicalShooter.LevelCores.SpawnPoints", RunBuildTest::Flags)
bool FLevelCoresSpawnPointsTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoresSpawnPointsTest;
	{
		ShootingTest::FWorldFixture Fixture(true);
		ALevelRoomsBuilder* Builder = Build(*Fixture.World, RunBuildTest::MakeBiome(), 0.f);
		int32 Hatches = 0;
		for (TActorIterator<ALevelTileTestSpawnHatch> It(Fixture.World); It; ++It)
		{
			++Hatches;
			TestTrue(TEXT("A hatch on a spawn tile cell"), Builder->GetSpawnTileCells().Contains(CellOf(*Builder, It->GetActorTransform())));
		}
		TestTrue(TEXT("The set's spawn tiles on the picked cells"), Hatches > 0 && Hatches == Builder->GetSpawnTileCells().Num());
		// Only arenas fight; a corridor's puzzle has no follow-up and no spawn points (BiomeSettings R6b).
		for (const ALevelArena* Arena : Builder->GetBlockArenas())
		{
			TestTrue(Arena->GetName() + TEXT(": a corridor has no spawn points"), Arena->SpawnPoints.IsEmpty());
		}
		for (const ALevelArena* Arena : Builder->GetArenas())
		{
			const FString What = Arena->GetName();
			TestTrue(What + TEXT(": has spawn points"), !Arena->SpawnPoints.IsEmpty());
			for (const FTransform& Point : Arena->SpawnPoints)
			{
				TestTrue(What + TEXT(": its points are on its own cells, off the ramps"), Arena->GetSpawnCells().Contains(CellOf(*Builder, Point)));
			}
		}
		ALevelArena* Arena = Builder->GetArenas().IsEmpty() ? nullptr : Builder->GetArenas()[0].Get();
		if (TestNotNull(TEXT("An arena"), Arena))
		{
			FEnemyWave Wave;
			Wave.Enemies.Add({ATestEnemy::StaticClass(), 1});
			Arena->StartFight({Wave});
			if (TestNotNull(TEXT("The fight has a spawner"), Arena->GetSpawner()))
			{
				TArray<FVector> Expected;
				for (const FTransform& Point : Arena->SpawnPoints)
				{
					Expected.Add(Point.GetLocation());
				}
				TestTrue(TEXT("Enemies appear only around the spawn points"), Arena->GetSpawner()->SpawnLocations == Expected);
			}
			ALevelArena* Bare = Fixture.World->SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), FTransform::Identity);
			Bare->Cells = {FLevelCell(40, 0, 0)};
			Bare->Geometry = Builder->GetGeometry();
			Bare->FinishSpawning(FTransform::Identity);
			AddExpectedError(TEXT("no spawn points"), EAutomationExpectedErrorFlags::Contains, 1);
			TestTrue(TEXT("Without spawn points a fight is skipped"), Bare->StartFight({Wave}) && !Bare->IsFighting() && !Bare->GetSpawner());
		}
	}
	{
		// A core with its own spawn point: its point serves its arena beside the tiles'.
		ShootingTest::FWorldFixture Fixture(true);
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		LevelBiomeTest::AddToStyle(LevelBiomeTest::GetArenaStyle(*Biome), ELevelTileRole::Core, ALevelTileTestSpawnCore::StaticClass());
		ALevelRoomsBuilder* Builder = Build(*Fixture.World, Biome, 1.f);
		int32 Checked = 0;
		for (const FLevelCorePlacement& Placement : Builder->GetCorePlacements())
		{
			if (Builder->GetLayout().Blocks[Placement.Block].Kind == ELevelRoomKind::BossArena)
			{
				continue; // its core is its shape: ArenaCores.BossArena
			}
			if (Builder->GetLayout().Blocks[Placement.Block].Kind == ELevelRoomKind::Shop)
			{
				continue;
			}
			const TArray<FTransform> Points = Builder->GetSpawnPoints(Placement.Block);
			TestTrue(TEXT("The core's point is among its block's"), Points.ContainsByPredicate([&](const FTransform& Point)
			{
				return CellOf(*Builder, Point) == Placement.Anchor;
			}));
			TestFalse(TEXT("No spawn tile on a core cell"), Placement.Cells.ContainsByPredicate([&](const FLevelCell& Cell) { return Builder->GetSpawnTileCells().Contains(Cell); }));
			++Checked;
		}
		TestTrue(TEXT("Cores were placed"), Checked > 0);
	}
	return true;
}

#endif
