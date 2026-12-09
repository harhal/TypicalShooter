// Tests for pillar placement (LevelStructures R3): pillars stand towards the middle of an arena - corners whose cells
// touch the fewest walls are tried first.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "Algo/AllOf.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

namespace LevelRoomsPillarsTest
{
	TSet<FLevelCell> GetForbiddenCells(const FLevelRoomLayout& Layout)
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
		return Forbidden;
	}

	/** Side faces of the pillar's three cells that lead out of its arena. */
	int32 CountWalls(const FLevelRoomLayout& Layout, const FLevelCoverSpot& Spot, const int32 Arena)
	{
		int32 Walls = 0;
		for (const FLevelCell& Cell : LevelRooms::GetCoverCells(Spot))
		{
			for (int32 Face = 0; Face < 6; ++Face)
			{
				Walls += Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face))) != Arena ? 1 : 0;
			}
		}
		return Walls;
	}

	/** Fewest walls of any corner of Arena a pillar may take; INDEX_NONE if none. */
	int32 GetFewestWalls(const FLevelRoomLayout& Layout, const int32 Arena, const TSet<FLevelCell>& Forbidden)
	{
		int32 Fewest = INDEX_NONE;
		for (const FLevelCell& Cell : Layout.Blocks[Arena].Cells)
		{
			for (int32 Face = 0; Face < 6; ++Face)
			{
				const FLevelCoverSpot Spot{Cell, LevelCells::FromIndex(Face), ELevelCoverKind::Pillar};
				const bool bFits = Algo::AllOf(LevelRooms::GetCoverCells(Spot), [&](const FLevelCell& Touched)
				{
					return Layout.GetBlockAt(Touched) == Arena && !Forbidden.Contains(Touched);
				});
				if (bFits)
				{
					const int32 Walls = CountWalls(Layout, Spot, Arena);
					Fewest = Fewest == INDEX_NONE ? Walls : FMath::Min(Fewest, Walls);
				}
			}
		}
		return Fewest;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsPillarsInnerTest, "TypicalShooter.LevelRooms.Cover.PillarsInner", LevelRoomsTest::Flags)
bool FLevelRoomsPillarsInnerTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsPillarsTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.Cover.FullWeight = Params.Cover.HalfWeight = Params.Cover.DestructibleFullWeight = Params.Cover.DestructibleHalfWeight = 0.f;
	int32 Checked = 0;
	int32 Levels = 0;
	int32 Arenas = 0;
	int32 Pillars = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		const TSet<FLevelCell> Forbidden = GetForbiddenCells(Layout);
		++Levels;
		Arenas += Layout.Blocks.FilterByPredicate([](const FLevelBlock& Block) { return Block.IsArena(); }).Num();
		Pillars += Layout.Covers.Num();
		TSet<int32> Seen;
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			const int32 Arena = Layout.GetBlockAt(Spot.Cell);
			if (Seen.Contains(Arena))
			{
				continue; // later pillars may have to move outwards: the inner corners can be taken
			}
			Seen.Add(Arena);
			const int32 Walls = CountWalls(Layout, Spot, Arena);
			TestEqual(FString::Printf(TEXT("Seed %d arena %d: the first pillar at a corner with the fewest walls"), Seed, Arena),
				Walls, GetFewestWalls(Layout, Arena, Forbidden));
			++Checked;
		}
	}
	AddInfo(FString::Printf(TEXT("%d levels, %d arenas, %d pillars, %d first pillars checked"), Levels, Arenas, Pillars, Checked));
	TestTrue(TEXT("Pillars were checked"), Checked >= 5);
	return true;
}

#endif
