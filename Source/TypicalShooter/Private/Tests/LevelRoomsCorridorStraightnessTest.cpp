// How straight corridors run comes from the biome's corridor style (BiomeSettings R14). Pure and bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

namespace LevelRoomsCorridorStraightnessTest
{
	/** Share of the corridors' inner cells the corridor goes straight through, over the fixture's seeds. */
	double GetStraightShare(const float Chance)
	{
		FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
		Params.CorridorStraightChance = Chance;
		int32 Straight = 0;
		int32 Inner = 0;
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRooms::Generate(Params, Seed, 10, Layout))
			{
				continue;
			}
			for (const FLevelBlock& Block : Layout.Blocks)
			{
				for (int32 Index = 1; Block.IsCorridor() && Index + 1 < Block.Cells.Num(); ++Index)
				{
					const auto Before = Block.Cells[Index].Hex.CellCoord - Block.Cells[Index - 1].Hex.CellCoord;
					const auto After = Block.Cells[Index + 1].Hex.CellCoord - Block.Cells[Index].Hex.CellCoord;
					++Inner;
					Straight += Before == After ? 1 : 0;
				}
			}
		}
		return Inner > 0 ? static_cast<double>(Straight) / Inner : -1.0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCorridorStraightnessTest, "TypicalShooter.LevelRooms.CorridorStraightness", RunBuildTest::Flags)
bool FLevelRoomsCorridorStraightnessTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsCorridorStraightnessTest;
	const double Winding = GetStraightShare(0.f);
	const double Even = GetStraightShare(1.f);
	TestTrue(TEXT("Corridors have inner cells"), Winding >= 0.0 && Even >= 0.0);
	TestTrue(FString::Printf(TEXT("Chance 1 is much straighter than 0 (%.2f, %.2f)"), Even, Winding), Even > Winding + 0.2);

	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	const_cast<ULevelCorridorStyle&>(*Biome->Rooms.CorridorStyle).StraightChance = 0.25f;
	const ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	TestEqual(TEXT("The builder takes the style's chance"), Builder->Rooms.CorridorStraightChance, 0.25f);
	return true;
}

#endif
