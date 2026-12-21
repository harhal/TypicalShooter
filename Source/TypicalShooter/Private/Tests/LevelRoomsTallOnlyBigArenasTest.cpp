// Only big arenas are tall (BiomeSettings R10): zones are corridors with arenas between them, no other block rises.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsTallBigArenasTest, "TypicalShooter.LevelRooms.TallOnlyBigArenas", LevelRoomsTest::Flags)
bool FLevelRoomsTallBigArenasTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::Tall});
	int32 Levels = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		++Levels;
		const FString Where = FString::Printf(TEXT("Seed %d"), Seed);
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			if (Block.IsTall())
			{
				TestEqual(Where + TEXT(": only big arenas are tall"), Block.Kind, ELevelRoomKind::BigArena);
			}
		}
	}
	TestTrue(TEXT("Most seeds fit"), Levels >= LevelRoomsTest::SeedCount * 3 / 4);
	return true;
}

#endif
