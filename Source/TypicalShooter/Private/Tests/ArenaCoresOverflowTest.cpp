// Tests of the level's edge (ArenaCores R15): a level keeps inside it where it can and never stands farther out than allowed.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HhGridFunctions.h"
#include "Tests/LevelRoomsTestFixture.h"

namespace ArenaCoresOverflowTest
{
	int32 CountFitting(const FLevelRoomsParams& Params)
	{
		int32 Fitting = 0;
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			Fitting += LevelRoomsTest::BuildPlan(Seed, Params, Layout) ? 1 : 0;
		}
		return Fitting;
	}

	int32 GetDistance(const FLevelCell& Cell)
	{
		return UHhGridFunctions::GetHexDistance(Cell.Hex, FHhAxialCoord(0, 0));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresOverflowTest, "TypicalShooter.ArenaCores.Overflow", LevelRoomsTest::Flags)
bool FArenaCoresOverflowTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresOverflowTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	int32 Cells = 0;
	int32 Outside = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::BuildPlan(Seed, Params, Layout))
		{
			continue;
		}
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			for (const FLevelCell& Cell : Layout.Blocks[Id].Cells)
			{
				const int32 Distance = GetDistance(Cell);
				++Cells;
				Outside += Distance > Params.Radius ? 1 : 0;
				const bool bKeepsInside = Id == Layout.Entrance || Id == Layout.BossArena;
				TestTrue(FString::Printf(TEXT("Seed %d, block %d: no farther out than allowed"), Seed, Id),
					Distance <= Params.Radius + (bKeepsInside ? 0 : Params.Overflow));
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d of %d cells past the edge"), Outside, Cells));
	TestTrue(TEXT("Some levels need the room past the edge"), Outside > 0);
	TestTrue(TEXT("Most of the level keeps inside"), Outside * 10 < Cells);

	const int32 With = CountFitting(Params);
	Params.Overflow = 0;
	const int32 Without = CountFitting(Params);
	TestTrue(FString::Printf(TEXT("More seeds fit with it (%d) than without (%d)"), With, Without), With > Without);
	return true;
}

#endif
