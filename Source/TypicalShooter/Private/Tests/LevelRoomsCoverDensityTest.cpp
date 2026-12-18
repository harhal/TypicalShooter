// Tests for the cover density on arenas (LevelStructures D7, TileOccupancy R3): cover takes at least MinPerCell of every
// arena's cells, also when the rolled kind has no room; a pillar takes its own cell, a slab two.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

namespace LevelRoomsCoverDensityTest
{
	/** Arena cells cover may touch (no door, reward, mechanism or puzzle trigger on them). */
	int32 CountFreeCells(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		TSet<FLevelCell> Forbidden;
		for (const FLevelDoor& Door : Layout.Doors)
		{
			Forbidden.Add(Door.Cell);
			Forbidden.Add(Door.GetOtherCell());
		}
		for (const FLevelRewardSpot& Reward : Layout.Rewards)
		{
			Forbidden.Add(Reward.Cell);
		}
		for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			Forbidden.Add(Mechanism.Cell);
		}
		return Layout.Blocks[Arena].Cells.FilterByPredicate([&Forbidden](const FLevelCell& Cell) { return !Forbidden.Contains(Cell); }).Num();
	}

	/** Cells of Arena cover takes (one piece per cell, TileOccupancy R3). */
	int32 CountOn(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		int32 Cells = 0;
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			Cells += Layout.GetBlockAt(Spot.Cell) == Arena ? LevelRooms::GetCoverCells(Spot).Num() : 0;
		}
		return Cells;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCoverMinDensityTest, "TypicalShooter.LevelRooms.Cover.MinDensity", LevelRoomsTest::Flags)
bool FLevelRoomsCoverMinDensityTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCoverDensityTest;
	const FLevelRoomsParams Defaults = LevelRoomsTest::MakeParams();
	TestTrue(TEXT("A minimum below the target density"), Defaults.Cover.MinPerCell > 0.f && Defaults.Cover.MinPerCell <= Defaults.Cover.PerCell);

	FLevelRoomsParams OnlyPillars = Defaults;
	OnlyPillars.Cover.FullWeight = OnlyPillars.Cover.HalfWeight = OnlyPillars.Cover.DestructibleFullWeight = OnlyPillars.Cover.DestructibleHalfWeight = 0.f;
	OnlyPillars.Cover.CornerWeight = 0.f;
	const FLevelRoomsParams* const Variants[] = {&Defaults, &OnlyPillars};
	for (const FLevelRoomsParams* Params : Variants)
	{
		const TCHAR* Label = Params == &Defaults ? TEXT("Default weights") : TEXT("Pillars only");
		int32 Arenas = 0, Pillars = 0, Covers = 0, ArenaCells = 0, FreeCells = 0;
		for (int32 Seed = 1; Seed <= 20; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRoomsTest::GenerateWithCover(*Params, Seed, 10, Layout))
			{
				continue;
			}
			for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
			{
				if (!Layout.Blocks[Block].IsArena())
				{
					continue;
				}
				++Arenas;
				const int32 Cells = Layout.Blocks[Block].Cells.Num();
				ArenaCells += Cells;
				FreeCells += CountFreeCells(Layout, Block);
				const int32 Minimum = FMath::Min(FMath::CeilToInt(Params->Cover.MinPerCell * Cells), CountFreeCells(Layout, Block));
				TestTrue(FString::Printf(TEXT("%s, seed %d arena %d (%d cells): cover takes at least %d"), Label, Seed, Block, Cells, Minimum),
					CountOn(Layout, Block) >= Minimum);
			}
			for (const FLevelCoverSpot& Spot : Layout.Covers)
			{
				Pillars += Spot.IsPillar() ? 1 : 0;
				TestEqual(TEXT("A pillar or a corner takes its own cell only"), LevelRooms::GetCoverCells(Spot).Num(), Spot.IsSingleCell() ? 1 : 2);
			}
			Covers += Layout.Covers.Num();
		}
		AddInfo(FString::Printf(TEXT("%s: %d arenas (%d cells, %d free), %d cover, %d pillars"), Label, Arenas,
			ArenaCells, FreeCells, Covers, Pillars));
		TestTrue(FString::Printf(TEXT("%s: arenas were checked"), Label), Arenas > 20);
		TestTrue(FString::Printf(TEXT("%s: pillars are no rarity"), Label), Pillars * 10 >= Covers);
	}
	return true;
}

#endif
