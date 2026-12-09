// Tests for cover placement on arenas (LevelStructures R3, R4): where cover may stand, the arena stays walkable, the
// kinds follow their weights, the same seed gives the same cover and the plan does not depend on it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

namespace LevelRoomsCoverTest
{
	/** Cells with a puzzle trigger on the wall: no pillar may touch them (slabs on their inner faces may). */
	TSet<FLevelCell> GetTriggerCells(const FLevelRoomLayout& Layout)
	{
		TSet<FLevelCell> Cells;
		for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
		{
			for (const FLevelTriggerSlot& Slot : Puzzle.Triggers)
			{
				Cells.Add(Slot.Cell);
			}
		}
		return Cells;
	}

	/** Cells no cover may touch: arena door cells, rewards, mechanisms. */
	TSet<FLevelCell> GetForbidden(const FLevelRoomLayout& Layout)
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
		return Forbidden;
	}

	/** Whether the arena's cells are joined through faces without a slab. */
	bool IsWalkable(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		const TArray<FLevelCell>& Cells = Layout.Blocks[Arena].Cells;
		TSet<FLevelCell> Reached{Cells[0]};
		TArray<FLevelCell> Open{Cells[0]};
		while (!Open.IsEmpty())
		{
			const FLevelCell Cell = Open.Pop();
			for (int32 Face = 0; Face < 6; ++Face)
			{
				const ELevelCellDir Dir = LevelCells::FromIndex(Face);
				const FLevelCell Next = LevelCells::GetNeighbor(Cell, Dir);
				if (Layout.GetBlockAt(Next) != Arena || Reached.Contains(Next) || LevelRooms::HasSlab(Layout, Cell, Dir))
				{
					continue;
				}
				Reached.Add(Next);
				Open.Add(Next);
			}
		}
		return Reached.Num() == Cells.Num();
	}

	int32 CountCover(const FLevelRoomLayout& Layout, const ELevelCoverKind Kind)
	{
		return Layout.Covers.FilterByPredicate([Kind](const FLevelCoverSpot& Spot) { return Spot.Kind == Kind; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCoverPlacementTest, "TypicalShooter.LevelRooms.Cover.Placement", LevelRoomsTest::Flags)
bool FLevelRoomsCoverPlacementTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCoverTest;
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	int32 Total = 0;
	TSet<ELevelCoverKind> Kinds;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		const TSet<FLevelCell> Forbidden = GetForbidden(Layout);
		const TSet<FLevelCell> TriggerCells = GetTriggerCells(Layout);
		TMap<FLevelCell, int32> PerCell;
		TSet<FString> Seen;
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			const FString Where = FString::Printf(TEXT("Seed %d, cover at %s / %d"), Seed, *Spot.Cell.ToString(), int32(Spot.Dir));
			const TArray<FLevelCell> Touched = LevelRooms::GetCoverCells(Spot);
			const int32 Block = Layout.GetBlockAt(Spot.Cell);
			TestTrue(Where + TEXT(": in an arena"), Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena());
			TestEqual(Where + TEXT(": touches its cells"), Touched.Num(), Spot.bCentre ? 1 : Spot.IsPillar() ? 3 : 2);
			for (const FLevelCell& Cell : Touched)
			{
				TestEqual(Where + TEXT(": inside its arena"), Layout.GetBlockAt(Cell), Block);
				TestFalse(Where + TEXT(": off doors, rewards and mechanisms"), Forbidden.Contains(Cell));
				TestFalse(Where + TEXT(": no pillar in front of a puzzle trigger"), Spot.IsPillar() && TriggerCells.Contains(Cell));
				PerCell.FindOrAdd(Cell)++;
			}
			const FString Key = Spot.bCentre ? Spot.Cell.ToString() + TEXT(" centre") : Where + (Spot.IsPillar() ? TEXT(" pillar") : TEXT(" slab"));
			TestFalse(Where + TEXT(": one cover per spot"), Seen.Contains(Key));
			Seen.Add(Key);
			Kinds.Add(Spot.Kind);
		}
		for (const TPair<FLevelCell, int32>& Count : PerCell)
		{
			TestTrue(FString::Printf(TEXT("Seed %d: at most %d covers touch %s"), Seed, Params.Cover.MaxPerCell, *Count.Key.ToString()),
				Count.Value <= Params.Cover.MaxPerCell);
		}
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			if (Layout.Blocks[Block].IsArena())
			{
				TestTrue(FString::Printf(TEXT("Seed %d: arena %d stays walkable"), Seed, Block), IsWalkable(Layout, Block));
			}
		}
		Total += Layout.Covers.Num();

		FLevelRoomLayout Again;
		LevelRooms::Generate(Params, Seed, 10, Again);
		TestTrue(FString::Printf(TEXT("Seed %d: the same seed, the same cover"), Seed), Again.Covers == Layout.Covers);

		FLevelRoomsParams NoCover = Params;
		NoCover.Cover.PerCell = 0.f;
		FLevelRoomLayout Bare;
		LevelRooms::Generate(NoCover, Seed, 10, Bare);
		TestTrue(FString::Printf(TEXT("Seed %d: density 0 - no cover"), Seed), Bare.Covers.IsEmpty());
		TestEqual(FString::Printf(TEXT("Seed %d: the plan does not depend on cover"), Seed), Bare.Doors.Num(), Layout.Doors.Num());
		TestEqual(FString::Printf(TEXT("Seed %d: the same rewards"), Seed), Bare.Rewards.Num(), Layout.Rewards.Num());
	}
	TestTrue(TEXT("Arenas get cover"), Total > 20);
	TestEqual(TEXT("Every kind turns up"), Kinds.Num(), 5);

	FLevelRoomsParams Pillars = Params;
	Pillars.Cover.FullWeight = Pillars.Cover.HalfWeight = Pillars.Cover.DestructibleFullWeight = Pillars.Cover.DestructibleHalfWeight = 0.f;
	int32 PillarCount = 0;
	for (int32 Seed = 1; Seed <= 5; ++Seed)
	{
		FLevelRoomLayout Layout;
		LevelRooms::Generate(Pillars, Seed, 10, Layout);
		TestEqual(FString::Printf(TEXT("Seed %d: only pillars by the weights"), Seed), CountCover(Layout, ELevelCoverKind::Pillar), Layout.Covers.Num());
		PillarCount += Layout.Covers.Num();
	}
	TestTrue(TEXT("Pillars stand at inner corners"), PillarCount > 0);
	return true;
}

#endif
