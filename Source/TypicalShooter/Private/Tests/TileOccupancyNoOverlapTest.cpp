// Audit of built levels (TileOccupancy R5): with the project's biomes and cores in every room that can hold one, no
// cell holds two tiles - structure, cores, reward points, spawn points and cover never share a cell.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelParamsTestDefaults.h"
#include "ShootingTestFixture.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace TileOccupancyNoOverlapTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	const TCHAR* const BiomePaths[] = {
		TEXT("/Game/Levels/Biomes/Tier1/Slums/Common/DA_Biome_Slums.DA_Biome_Slums"),
		TEXT("/Game/Levels/Biomes/Common/Test/Common/DA_Biome_Test.DA_Biome_Test"),
		TEXT("/Game/Levels/Biomes/Tier2/Foundry/Common/DA_Biome_Foundry.DA_Biome_Foundry"),
	};

	struct FTally
	{
		int32 Levels = 0;
		int32 Cells = 0;
		TMap<FString, int32> ByTile;
	};

	/** Every tile's cells of a built level; an error for each cell taken twice. */
	void Audit(FAutomationTestBase& Test, const ALevelRoomsBuilder& Builder, const FString& Where, FTally& Tally)
	{
		const FLevelRoomLayout& Layout = Builder.GetLayout();
		TMap<FLevelCell, FString> Owners;
		const auto Take = [&](const FLevelCell& Cell, const FString& What)
		{
			if (const FString* Owner = Owners.Find(Cell))
			{
				Test.AddError(FString::Printf(TEXT("%s: %s on %s, already taken by %s"), *Where, *What, *Cell.ToString(), **Owner));
				return;
			}
			Owners.Add(Cell, What);
			Tally.ByTile.FindOrAdd(What)++;
		};
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			for (const FLevelCell& Cell : Block.Cells)
			{
				if (Layout.IsRampCell(Cell) || Layout.IsStairCell(Cell))
				{
					Take(Cell, TEXT("ramp / stairs"));
				}
			}
		}
		for (const FLevelCorePlacement& Placement : Builder.GetCorePlacements())
		{
			// Its Free cells are for the other tiles (CoreEditor R2).
			for (const FLevelCell& Cell : Placement.GetTakenCells())
			{
				Take(Cell, TEXT("core"));
			}
		}
		for (const FLevelCell& Cell : Builder.GetRewardTileCells())
		{
			Take(Cell, TEXT("reward point"));
		}
		for (const FLevelCell& Cell : Builder.GetSpawnTileCells())
		{
			Take(Cell, TEXT("spawn point"));
		}
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			for (const FLevelCell& Cell : LevelRooms::GetCoverCells(Spot))
			{
				Take(Cell, Spot.IsPillar() ? TEXT("pillar") : Spot.IsCorner() ? TEXT("corner") : TEXT("slab"));
			}
		}
		++Tally.Levels;
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			Tally.Cells += Block.IsArena() ? Block.Cells.Num() : 0;
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyNoOverlapTest, "TypicalShooter.TileOccupancy.NoOverlap", TileOccupancyNoOverlapTest::Flags)
bool FTileOccupancyNoOverlapTest::RunTest(const FString& Parameters)
{
	using namespace TileOccupancyNoOverlapTest;
	FTally Tally;
	for (const TCHAR* Path : BiomePaths)
	{
		ULevelBiome* Biome = LoadObject<ULevelBiome>(nullptr, Path);
		if (!TestNotNull(FString::Printf(TEXT("Biome %s"), Path), Biome))
		{
			continue;
		}
		for (int32 Seed = 1; Seed <= 6; ++Seed)
		{
			ShootingTest::FWorldFixture Fixture(true);
			ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
			Builder->Biome = Biome;
			Builder->Seed = Seed;
			Builder->Rooms.Cores = FLevelCoreChances::All(1.f);
			Builder->FinishSpawning(FTransform::Identity);
			Audit(*this, *Builder, FString::Printf(TEXT("%s seed %d"), *Biome->GetName(), Seed), Tally);
		}
	}
	FString Counts;
	for (const TPair<FString, int32>& Count : Tally.ByTile)
	{
		Counts += FString::Printf(TEXT(" %s %d;"), *Count.Key, Count.Value);
	}
	AddInfo(FString::Printf(TEXT("%d levels, %d arena cells:%s"), Tally.Levels, Tally.Cells, *Counts));
	TestTrue(TEXT("Levels were built"), Tally.Levels >= 15);
	TestTrue(TEXT("Every kind of tile turned up"), Tally.ByTile.Num() >= 6);
	return true;
}

#endif
