// The generator builds no normal rooms (BiomeSettings R10): zones are corridors with arenas between them, tall rooms rise
// only from big arenas, reward rooms leave corridors or arenas, mechanism keys lie in corridors.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsNoNormalRoomsTest, "TypicalShooter.LevelRooms.NoNormalRooms", LevelRoomsTest::Flags)
bool FLevelRoomsNoNormalRoomsTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::Tall});
	int32 Levels = 0;
	int32 Keys = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		++Levels;
		const FString Where = FString::Printf(TEXT("Seed %d"), Seed);
		TestEqual(Where + TEXT(": no normal rooms"), LevelRoomsTest::CountKind(Layout, ELevelRoomKind::Normal), 0);
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			if (Block.IsTall())
			{
				TestEqual(Where + TEXT(": only big arenas are tall"), Block.Kind, ELevelRoomKind::BigArena);
			}
		}
		for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			if (Layout.Blocks.IsValidIndex(Mechanism.KeyBlock))
			{
				++Keys;
				TestTrue(Where + TEXT(": a mechanism key lies in a corridor"), Layout.Blocks[Mechanism.KeyBlock].IsCorridor());
			}
		}
	}
	TestTrue(TEXT("Most seeds fit"), Levels >= LevelRoomsTest::SeedCount * 3 / 4);
	TestTrue(TEXT("Mechanisms get keys"), Keys > 0);
	return true;
}

#endif
