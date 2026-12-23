// The finale's layout (RunBiomes R10): the entrance and one big arena behind an arena door, nothing else.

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
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!TestTrue(TEXT("A finale layout"), LevelRooms::Generate(Params, Seed, 4, Layout)))
		{
			return false;
		}
		TestEqual(TEXT("Two blocks"), Layout.Blocks.Num(), 2);
		TestTrue(TEXT("The entrance"), Layout.Blocks.IsValidIndex(Layout.Entrance) && Layout.Blocks[Layout.Entrance].Kind == ELevelRoomKind::Entrance);
		TestTrue(TEXT("One big arena"), Layout.BigArenas.Num() == 1 && Layout.Blocks[Layout.BigArenas[0]].Kind == ELevelRoomKind::BigArena);
		TestEqual(TEXT("No exit"), Layout.MainExit, static_cast<int32>(INDEX_NONE));
		TestTrue(TEXT("No bonus elevators, rewards or mechanisms"), Layout.BonusElevators.IsEmpty() && Layout.Rewards.IsEmpty() && Layout.Mechanisms.IsEmpty());
		TestTrue(TEXT("One arena door between them"), Layout.Doors.Num() == 1 && Layout.Doors[0].State == ELevelDoorState::Arena);
	}
	return true;
}

#endif
