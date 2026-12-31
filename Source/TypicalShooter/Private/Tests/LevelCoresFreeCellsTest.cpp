// Free cells of a room core (CoreEditor R2): the core does not take them, other tiles (cover, points) may stand there.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresFreeCellsTest, "TypicalShooter.LevelCores.FreeCells", RunBuildTest::Flags)
bool FLevelCoresFreeCellsTest::RunTest(const FString& Parameters)
{
	int32 Placed = 0;
	int32 FreeCells = 0;
	int32 TakenByOthers = 0;
	for (int32 Seed = 1; Seed <= 6; ++Seed)
	{
		ShootingTest::FWorldFixture Fixture(true);
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		ULevelArenaStyle* HallStyle = DuplicateObject<ULevelArenaStyle>(&LevelBiomeTest::GetArenaStyle(*Biome), Biome);
		FLevelArenaStyleEntry Entry;
		Entry.Style = HallStyle;
		Biome->Rooms.BigArenaStyles = {Entry};
		Biome->Rooms.SmallArenaStyles = {Entry};
		LevelBiomeTest::AddToStyle(*HallStyle, ELevelTileRole::Core, ALevelTileTestFreeCellsCore::StaticClass());

		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
		Builder->Biome = Biome;
		Builder->Seed = Seed;
		Builder->Rooms.Cores = FLevelCoreChances::All(1.f);
		Builder->FinishSpawning(FTransform::Identity);
		const FLevelCellOccupancy& Occupancy = Builder->GetOccupancy();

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
			++Placed;
			const TArray<FLevelCell> Taken = Placement.GetTakenCells();
			TestEqual(TEXT("The core takes its Solid cell alone"), Taken.Num(), 1);
			TestTrue(TEXT("The anchor is taken by the core"), Taken.Contains(Placement.Anchor)
				&& Occupancy.GetRole(Placement.Anchor) == ELevelTileRole::Core && Builder->IsCoreCell(Placement.Anchor));
			for (const FLevelCell& Cell : Placement.Cells)
			{
				if (Taken.Contains(Cell))
				{
					continue;
				}
				++FreeCells;
				TestFalse(TEXT("A free cell is no core cell"), Builder->IsCoreCell(Cell));
				const TOptional<ELevelTileRole> Role = Occupancy.GetRole(Cell);
				TestTrue(TEXT("A free cell is not claimed by the core"), !Role.IsSet() || *Role != ELevelTileRole::Core);
				TakenByOthers += Role.IsSet() ? 1 : 0;
			}
		}
	}
	TestTrue(TEXT("Cores were placed"), Placed > 0);
	TestEqual(TEXT("Every placement has two free cells"), FreeCells, Placed * 2);
	TestTrue(TEXT("Other tiles stand on some free cells"), TakenByOthers > 0);
	return true;
}

#endif
