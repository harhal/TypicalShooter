// Free cells of a room core (CoreEditor R2): the core does not take them, other tiles (cover, points) may stand there.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "RunBuildTestFixture.h"
#include "Engine/DecalActor.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelGen/Tiles/LevelCoreTile.h"

namespace LevelCoresFreeCellsTest
{
	/** Anchor Solid, its right and top right neighbours Free. */
	ULevelCoreTile* MakeHall(UObject* Outer)
	{
		ULevelCoreTile* Core = NewObject<ULevelCoreTile>(Outer);
		Core->Prefab = ADecalActor::StaticClass();
		Core->Cells = {
			{FHhAxialCoord(0, 0), ELevelTileCellRole::Solid},
			{FHhAxialCoord(1, 0), ELevelTileCellRole::Free},
			{FHhAxialCoord(1, -1), ELevelTileCellRole::Free},
		};
		return Core;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresFreeCellsTest, "TypicalShooter.LevelCores.FreeCells", RunBuildTest::Flags)
bool FLevelCoresFreeCellsTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoresFreeCellsTest;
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
		LevelBiomeTest::AddToStyle(*HallStyle, MakeHall(Biome));

		ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = Seed;
		Builder->Rooms.Cores = FLevelCoreChances::All(1.f);
		Builder->FinishSpawning(FTransform::Identity);
		const FLevelCellOccupancy& Occupancy = Builder->GetOccupancy();

		for (const FLevelCorePlacement& Placement : Builder->GetCorePlacements())
		{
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
