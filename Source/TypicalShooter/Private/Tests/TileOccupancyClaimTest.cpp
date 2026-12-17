// One tile per cell (TileOccupancy R1): claiming cells and the structure claimed first.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelCellOccupancy.h"
#include "LevelRoomsTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyClaimTest, "TypicalShooter.TileOccupancy.Claim", LevelRoomsTest::Flags)
bool FTileOccupancyClaimTest::RunTest(const FString& Parameters)
{
	const FLevelCell A(0, 0, 0);
	const FLevelCell B(1, 0, 0);
	const FLevelCell C(2, 0, 0);

	FLevelCellOccupancy Occupancy;
	TestTrue(TEXT("A free cell"), Occupancy.IsFree(A));
	TestTrue(TEXT("Free cells are claimed"), Occupancy.Claim({A, B}, ELevelTileRole::Core));
	TestFalse(TEXT("A claimed cell is not free"), Occupancy.IsFree(B));
	TestTrue(TEXT("Its role is kept"), Occupancy.GetRole(B) == TOptional<ELevelTileRole>(ELevelTileRole::Core));
	TestFalse(TEXT("A claim touching a taken cell fails"), Occupancy.Claim({B, C}, ELevelTileRole::Cover));
	TestTrue(TEXT("A failed claim takes nothing"), Occupancy.IsFree(C));
	TestTrue(TEXT("Taken cells keep their role"), Occupancy.GetRole(B) == TOptional<ELevelTileRole>(ELevelTileRole::Core));
	TestEqual(TEXT("Claimed cells"), Occupancy.GetCells().Num(), 2);

	// The structure first: ramp and stair cells of the layout.
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::TwoLayer});
	int32 Ramps = 0;
	int32 Stairs = 0;
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		const FLevelCellOccupancy Structure = LevelCellOccupancy::ClaimStructure(Layout);
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			for (const FLevelCell& Cell : Block.Cells)
			{
				const bool bStructure = Layout.IsRampCell(Cell) || Layout.IsStairCell(Cell);
				Ramps += Layout.IsRampCell(Cell) ? 1 : 0;
				Stairs += Layout.IsStairCell(Cell) ? 1 : 0;
				TestEqual(FString::Printf(TEXT("Seed %d: only ramps and stairs are taken"), Seed), !Structure.IsFree(Cell), bStructure);
				if (bStructure)
				{
					TestTrue(TEXT("As the elevator role"), Structure.GetRole(Cell) == TOptional<ELevelTileRole>(ELevelTileRole::Elevator));
				}
			}
		}
	}
	TestTrue(TEXT("Ramps and stairs were checked"), Ramps > 0 && Stairs > 0);
	return true;
}

#endif
