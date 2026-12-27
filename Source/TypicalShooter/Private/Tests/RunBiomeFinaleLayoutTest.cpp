// The finale's layout (RunBiomes R10): the entrance and the boss arena
// (BossArena R17) behind an arena door, nothing else.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelParamsTestDefaults.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeFinaleLayoutTest, "TypicalShooter.RunBiomes.FinaleLayout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunBiomeFinaleLayoutTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelParamsTest::Rooms();
	Params.bFinale = true;
	Params.BossArenaSize = {9, 9};
	Params.BossArenaHeight = ELevelRoomHeight::Tall;
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!TestTrue(TEXT("A finale layout"), LevelRooms::Generate(Params, Seed, 4, Layout)))
		{
			return false;
		}
		TestEqual(TEXT("Two blocks"), Layout.Blocks.Num(), 2);
		TestTrue(TEXT("The entrance"), Layout.Blocks.IsValidIndex(Layout.Entrance) && Layout.Blocks[Layout.Entrance].Kind == ELevelRoomKind::Entrance);
		if (!TestTrue(TEXT("The boss arena"), Layout.Blocks.IsValidIndex(Layout.BossArena) && Layout.Blocks[Layout.BossArena].Kind == ELevelRoomKind::BossArena))
		{
			return false;
		}
		TestTrue(TEXT("No other arena"), Layout.BigArenas.IsEmpty());
		TestEqual(TEXT("... of its style's size"), Layout.Blocks[Layout.BossArena].Cells.Num(), 9);
		TestTrue(TEXT("... and height"), Layout.Blocks[Layout.BossArena].IsTall());
		TestTrue(TEXT("The route leads to it"), Layout.MainRoute == TArray<int32>({Layout.Entrance, Layout.BossArena}));
		TestEqual(TEXT("No exit"), Layout.MainExit, static_cast<int32>(INDEX_NONE));
		TestTrue(TEXT("No bonus elevators, rewards or mechanisms"), Layout.BonusElevators.IsEmpty() && Layout.Rewards.IsEmpty() && Layout.Mechanisms.IsEmpty());
		TestTrue(TEXT("One arena door between them"), Layout.Doors.Num() == 1 && Layout.Doors[0].State == ELevelDoorState::Arena);
	}
	return true;
}

#endif
