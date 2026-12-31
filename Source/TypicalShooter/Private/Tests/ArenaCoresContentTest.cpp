// Content test of the run's boss arenas (ArenaCores R8; edited by hand): each has cores one can walk through, on one layer.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/LevelRoomTemplates.h"
#include "Tests/RunContentTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresContentTest, "TypicalShooter.ArenaCores.RunBossArenas",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FArenaCoresContentTest::RunTest(const FString& Parameters)
{
	const URunDefinition* Run = RunContentTest::LoadRun();
	if (!TestNotNull(TEXT("DA_Run_Default"), Run))
	{
		return false;
	}
	for (const ULevelBiome* Biome : RunContentTest::GetBiomes(*Run))
	{
		const FString What = Biome->GetName();
		const FLevelRoomsParams Params = LevelRoomStyles::GetPlanParams(Biome->Rooms, FLevelRoomsParams());
		TestFalse(What + TEXT(": the boss arena has a core"), Params.BossArenaCores.IsEmpty());
		TestTrue(What + TEXT(": a core has one layer"), Params.BossArenaHeight != ELevelRoomHeight::TwoLayer);
		for (const FLevelArenaCoreOption& Core : Params.BossArenaCores)
		{
			FLevelRoomLayout Layout;
			const int32 Arena = LevelRooms::AddTemplateBlock(Layout, ELevelRoomKind::BossArena, Core.Cells, 0, {Core.Entry});
			const FLevelBlock& Block = Layout.Blocks[Arena];
			const FString Which = FString::Printf(TEXT("%s, core %d"), *What, Core.Entry);
			TestTrue(Which + TEXT(": most of it is floor to walk on"), Block.Blocking.Num() * 2 < Block.Cells.Num());
			TestTrue(Which + TEXT(": every passable cell is reached"), LevelRooms::IsArenaWalkable(Layout, Arena, TSet<FLevelCell>(Block.Blocking)));
		}
	}
	return true;
}

#endif
