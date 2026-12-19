// Tests for pillar placement (LevelStructures R3, TileOccupancy R3a): a pillar stands in the middle of its cell, more often
// in cells away from the arena's walls.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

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
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			for (const FLevelRamp& Ramp : Block.Ramps)
			{
				Forbidden.Add(Ramp.Cell);
				Forbidden.Add(LevelRooms::GetRampTop(Ramp));
			}
		}
		return Forbidden;
	}

	bool IsInner(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		for (int32 Face = 0; Face < 6; ++Face)
		{
			if (Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face))) != Layout.GetBlockAt(Cell))
			{
				return false;
			}
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsPillarsInnerTest, "TypicalShooter.LevelRooms.Cover.PillarsInner", LevelRoomsTest::Flags)
bool FLevelRoomsPillarsInnerTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsPillarsTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.Cover.FullWeight = Params.Cover.HalfWeight = Params.Cover.DestructibleFullWeight = Params.Cover.DestructibleHalfWeight = 0.f;
	Params.Cover.CornerWeight = 0.f;
	Params.Cover.ChainWeight = 0.f;
	Params.Cover.PerCell = Params.Cover.MinPerCell = 0.2f;
	int32 Pillars = 0, InnerPillars = 0, Cells = 0, InnerCells = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::GenerateWithCover(Params, Seed, 10, Layout))
		{
			continue;
		}
		const TSet<FLevelCell> Forbidden = GetForbiddenCells(Layout);
		// Only arenas with a free cell away from the walls have the choice (small arenas have none and take more pillars
		// per cell, which would only dilute the shares).
		TSet<int32> WithChoice;
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			int32 Free = 0, Inner = 0;
			for (const FLevelCell& Cell : Layout.Blocks[Block].IsArena() ? Layout.Blocks[Block].Cells : TArray<FLevelCell>())
			{
				Free += Forbidden.Contains(Cell) ? 0 : 1;
				Inner += !Forbidden.Contains(Cell) && IsInner(Layout, Cell) ? 1 : 0;
			}
			if (Inner > 0)
			{
				WithChoice.Add(Block);
				Cells += Free;
				InnerCells += Inner;
			}
		}
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			if (!WithChoice.Contains(Layout.GetBlockAt(Spot.Cell)))
			{
				TestTrue(FString::Printf(TEXT("Seed %d: a pillar takes its own cell"), Seed), Spot.IsPillar() && LevelRooms::GetCoverCells(Spot) == TArray<FLevelCell>{Spot.Cell});
				continue;
			}
			TestTrue(FString::Printf(TEXT("Seed %d: a pillar takes its own cell"), Seed), Spot.IsPillar() && LevelRooms::GetCoverCells(Spot) == TArray<FLevelCell>{Spot.Cell});
			++Pillars;
			InnerPillars += IsInner(Layout, Spot.Cell) ? 1 : 0;
		}
	}
	const double PillarShare = Pillars ? double(InnerPillars) / Pillars : 0.0;
	const double CellShare = Cells ? double(InnerCells) / Cells : 0.0;
	AddInfo(FString::Printf(TEXT("%d pillars, %.2f of them away from the walls; %.2f of the free cells are"), Pillars, PillarShare, CellShare));
	TestTrue(TEXT("Pillars were placed"), Pillars > 20);
	TestTrue(TEXT("Pillars stand away from the walls more often than cells are"), PillarShare >= CellShare * 1.5);
	return true;
}

#endif
