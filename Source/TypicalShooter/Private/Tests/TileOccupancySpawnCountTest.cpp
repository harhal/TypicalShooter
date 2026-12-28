// Spawn point tiles by the arena style (TileOccupancy R4a): a built level gives each arena as many spawn tiles as its
// style asks for its kind (small / big) less the core's own spawn cells (CoreEditor R2), as far as cells are left after the
// level structure, cores, multi-tile structures and reward tiles.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelParamsTestDefaults.h"
#include "ShootingTestFixture.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelBossArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomCores.h"
#include "LevelGen/Rooms/LevelRoomPointTiles.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace TileOccupancySpawnCountTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const TCHAR* const BiomePath = TEXT("/Game/Levels/Biomes/Common/Test/Common/DA_Biome_Test.DA_Biome_Test");

	/** The biome's arena styles with their counts, put back when the test ends. */
	struct FStyleCounts
	{
		TArray<TPair<ULevelArenaStyle*, FIntPoint>> Saved;

		FStyleCounts(const ULevelBiome& Biome, const int32 Small, const int32 Big)
		{
			for (const TArray<FLevelArenaStyleEntry>* List : {&Biome.Rooms.SmallArenaStyles, &Biome.Rooms.BigArenaStyles})
			{
				for (const FLevelArenaStyleEntry& Entry : *List)
				{
					Set(Entry.Style, Small, Big);
				}
			}
			Set(Biome.Rooms.BossArenaStyle, Small, Big);
		}

		void Set(const ULevelArenaStyle* Of, const int32 Small, const int32 Big)
		{
			ULevelArenaStyle* Style = const_cast<ULevelArenaStyle*>(Of);
			if (Style && !Saved.ContainsByPredicate([Style](const auto& Pair) { return Pair.Key == Style; }))
			{
				Saved.Add({Style, FIntPoint(Style->SmallArenaSpawnTiles, Style->BigArenaSpawnTiles)});
				Style->SmallArenaSpawnTiles = Small;
				Style->BigArenaSpawnTiles = Big;
			}
		}

		~FStyleCounts()
		{
			for (const auto& Pair : Saved)
			{
				Pair.Key->SmallArenaSpawnTiles = Pair.Value.X;
				Pair.Key->BigArenaSpawnTiles = Pair.Value.Y;
			}
		}
	};

	/** Cells of Block a spawn tile could take once the structure, cores and reward tiles have theirs. */
	int32 CountOpenCells(const ALevelRoomsBuilder& Builder, const int32 Block)
	{
		const FLevelRoomLayout& Layout = Builder.GetLayout();
		TSet<FLevelCell> Taken(Builder.GetRewardTileCells());
		for (const FLevelCorePlacement& Placement : Builder.GetCorePlacements())
		{
			Taken.Append(Placement.GetTakenCells());
		}
		for (const FLevelStructurePlacement& Placement : Builder.GetStructurePlacements())
		{
			for (const FLevelPlacedTileCell& Cell : Placement.Cells)
			{
				Taken.Add(Cell.Cell);
			}
		}
		return Layout.Blocks[Block].Cells.FilterByPredicate([&](const FLevelCell& Cell)
		{
			return LevelRoomPointTiles::IsSpawnCell(Layout, Cell, Taken);
		}).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancySpawnCountTest, "TypicalShooter.TileOccupancy.SpawnCountByStyle", TileOccupancySpawnCountTest::Flags)
bool FTileOccupancySpawnCountTest::RunTest(const FString& Parameters)
{
	using namespace TileOccupancySpawnCountTest;
	const ULevelBiome* Biome = LoadObject<ULevelBiome>(nullptr, BiomePath);
	if (!TestNotNull(TEXT("Test biome"), Biome))
	{
		return false;
	}
	for (const ULevelArenaStyle* Style : {Biome->Rooms.SmallArenaStyles[0].Style.Get(), Biome->Rooms.BigArenaStyles[0].Style.Get()})
	{
		TestTrue(FString::Printf(TEXT("%s: 2 hatches in a small arena, 4 in a big one"), *GetNameSafe(Style)),
			Style && Style->GetSpawnTileCount(ELevelRoomKind::SmallArena) == 2 && Style->GetSpawnTileCount(ELevelRoomKind::BigArena) == 4);
	}
	// Counts no default has, so the asset's numbers are what the builder reads.
	const int32 Small = 1;
	const int32 Big = 3;
	const FStyleCounts Counts(*Biome, Small, Big);
	int32 Full = 0;
	int32 Short = 0;
	for (int32 Seed = 1; Seed <= 6; ++Seed)
	{
		ShootingTest::FWorldFixture Fixture(true);
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
		Builder->Biome = const_cast<ULevelBiome*>(Biome);
		Builder->Seed = Seed;
		Builder->FinishSpawning(FTransform::Identity);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			if (!Layout.Blocks[Block].IsArena())
			{
				continue;
			}
			const int32 CoreSpawns = LevelRoomCores::CountCells(Builder->GetCorePlacements(), Block, ELevelTileCellRole::SpawnPoint);
			const int32 Wanted = FMath::Max(0, (Layout.Blocks[Block].Kind == ELevelRoomKind::SmallArena ? Small : Big) - CoreSpawns);
			const int32 Open = CountOpenCells(*Builder, Block);
			const int32 Got = Builder->GetSpawnTileCells().FilterByPredicate([&](const FLevelCell& Cell) { return Layout.GetBlockAt(Cell) == Block; }).Num();
			TestEqual(FString::Printf(TEXT("Seed %d block %d: the style's count, as far as cells are open"), Seed, Block), Got, FMath::Min(Wanted, Open));
			(Open >= Wanted ? Full : Short)++;
		}
	}
	AddInfo(FString::Printf(TEXT("%d arenas got their full count, %d had fewer open cells"), Full, Short));
	TestTrue(TEXT("Arenas were built"), Full > 0);
	return true;
}

#endif
