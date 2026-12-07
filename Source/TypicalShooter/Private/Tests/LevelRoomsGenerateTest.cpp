// Tests for the whole layered level generator: determinism and retries (LevelRooms R18).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

namespace LevelRoomsGenerateTest
{
	/** Everything the layout holds, as text. */
	FString Describe(const FLevelRoomLayout& Layout)
	{
		FString Text = FString::Printf(TEXT("seed %d entrance %d exit %d arenas %d\n"), Layout.Seed, Layout.Entrance, Layout.MainExit, Layout.BigArenas.Num());
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			Text += FString::Printf(TEXT("block %d zone %d owner %d:"), static_cast<int32>(Block.Kind), Block.Zone, Block.Owner);
			for (const FLevelCell& Cell : Block.Cells)
			{
				Text += Cell.ToString();
			}
			Text += TEXT("\n");
		}
		for (const FLevelDoor& Door : Layout.Doors)
		{
			Text += FString::Printf(TEXT("door %s %d %d-%d %d\n"), *Door.Cell.ToString(), static_cast<int32>(Door.Dir), Door.BlockA, Door.BlockB, static_cast<int32>(Door.State));
		}
		for (const FLevelRewardSpot& Reward : Layout.Rewards)
		{
			Text += FString::Printf(TEXT("reward %s %d %d %d\n"), *Reward.Cell.ToString(), Reward.Arena, static_cast<int32>(Reward.Kind), Reward.Quality);
		}
		for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
		{
			Text += FString::Printf(TEXT("mechanism %s %d %d %d\n"), *Mechanism.Cell.ToString(), Mechanism.Door, Mechanism.Elevator, Mechanism.KeyBlock);
		}
		return Text;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsGenerateTest, "TypicalShooter.LevelRooms.Generate", LevelRoomsTest::Flags)
bool FLevelRoomsGenerateTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsGenerateTest;
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	int32 MaxUsed = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		int32 Attempts = 0;
		if (!TestTrue(FString::Printf(TEXT("Seed %d: generated within 10 attempts"), Seed), LevelRooms::Generate(Params, Seed, 10, Layout, &Attempts)))
		{
			continue;
		}
		MaxUsed = FMath::Max(MaxUsed, Attempts);
		TestEqual(FString::Printf(TEXT("Seed %d: layout seed = the seed that worked"), Seed), Layout.Seed, Seed + Attempts - 1);
		FLevelRoomLayout Again;
		LevelRooms::Generate(Params, Seed, 10, Again);
		TestEqual(FString::Printf(TEXT("Seed %d: same seed, same layout"), Seed), Describe(Again), Describe(Layout));
	}
	AddInfo(FString::Printf(TEXT("At most %d attempts"), MaxUsed));

	FLevelRoomLayout A, B;
	LevelRooms::Generate(Params, 100, 10, A);
	LevelRooms::Generate(Params, 200, 10, B);
	TestNotEqual(TEXT("Different seeds, different layouts"), Describe(A), Describe(B));

	FLevelRoomsParams Impossible = Params;
	Impossible.Radius = 2;
	Impossible.LayerCount = 1;
	Impossible.ArenaCount = 4;
	AddExpectedError(TEXT("Room level generation failed"), EAutomationExpectedErrorFlags::Contains, 1);
	int32 Attempts = 0;
	FLevelRoomLayout Failed;
	TestFalse(TEXT("Impossible shape fails"), LevelRooms::Generate(Impossible, 1, 5, Failed, &Attempts));
	TestEqual(TEXT("After every attempt"), Attempts, 5);
	return true;
}

#endif
