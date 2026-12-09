// Tests for the cover density on arenas (LevelStructures D7): every arena gets at least MinPerCell cover per cell, also
// when the rolled kind has no room; pillars may stand in the middle of a cell.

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
		for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
		{
			for (const FLevelTriggerSlot& Slot : Puzzle.Triggers)
			{
				Forbidden.Add(Slot.Cell);
			}
		}
		return Layout.Blocks[Arena].Cells.FilterByPredicate([&Forbidden](const FLevelCell& Cell) { return !Forbidden.Contains(Cell); }).Num();
	}

	int32 CountOn(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		return Layout.Covers.FilterByPredicate([&](const FLevelCoverSpot& Spot) { return Layout.GetBlockAt(Spot.Cell) == Arena; }).Num();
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
	const FLevelRoomsParams* const Variants[] = {&Defaults, &OnlyPillars};
	for (const FLevelRoomsParams* Params : Variants)
	{
		const TCHAR* Label = Params == &Defaults ? TEXT("Default weights") : TEXT("Pillars only");
		int32 Arenas = 0, Pillars = 0, Centred = 0, Covers = 0, ArenaCells = 0, FreeCells = 0;
		for (int32 Seed = 1; Seed <= 20; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRooms::Generate(*Params, Seed, 10, Layout))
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
				TestTrue(FString::Printf(TEXT("%s, seed %d arena %d (%d cells): at least %d cover"), Label, Seed, Block, Cells, Minimum),
					CountOn(Layout, Block) >= Minimum);
			}
			for (const FLevelCoverSpot& Spot : Layout.Covers)
			{
				Pillars += Spot.IsPillar() ? 1 : 0;
				Centred += Spot.bCentre ? 1 : 0;
				TestTrue(TEXT("Only pillars stand in the middle of a cell"), !Spot.bCentre || Spot.IsPillar());
				if (Spot.bCentre)
				{
					const TArray<FLevelCell> Touched = LevelRooms::GetCoverCells(Spot);
					TestTrue(TEXT("A centred pillar touches its own cell only"), Touched.Num() == 1 && Touched[0] == Spot.Cell);
				}
			}
			Covers += Layout.Covers.Num();
		}
		AddInfo(FString::Printf(TEXT("%s: %d arenas (%d cells, %d free), %d cover, %d pillars (%d in the middle of a cell)"), Label, Arenas,
			ArenaCells, FreeCells, Covers, Pillars, Centred));
		TestTrue(FString::Printf(TEXT("%s: arenas were checked"), Label), Arenas > 20);
		TestTrue(FString::Printf(TEXT("%s: pillars are no rarity"), Label), Pillars * 10 >= Covers);
		TestTrue(FString::Printf(TEXT("%s: some pillars stand in the middle of a cell"), Label), Centred > 0);
		TestTrue(FString::Printf(TEXT("%s: some pillars stand at corners"), Label), Centred < Pillars);
	}
	return true;
}

#endif
