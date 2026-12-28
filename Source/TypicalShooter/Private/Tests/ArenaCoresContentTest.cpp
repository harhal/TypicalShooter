// Content test of the run's arena cores (ArenaCores R4, R12; edited by hand): the arenas in one layer and the tall ones have
// cores, and one can walk through each of them.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Rooms/LevelRoomTemplates.h"
#include "Tests/RunContentTestFixture.h"

namespace ArenaCoresContentTest
{
	void CheckCore(FAutomationTestBase& Test, const FString& What, const FLevelArenaCoreOption& Core)
	{
		FLevelRoomLayout Layout;
		const int32 Arena = LevelRooms::AddTemplateBlock(Layout, ELevelRoomKind::BigArena, Core.Cells, 0, {Core.Entry});
		const FLevelBlock& Block = Layout.Blocks[Arena];
		Test.TestTrue(What + TEXT(": most of it is floor to walk on"), Block.Blocking.Num() * 2 < Block.Cells.Num());
		Test.TestTrue(What + TEXT(": every passable cell is reached"), LevelRooms::IsArenaWalkable(Layout, Arena, TSet<FLevelCell>(Block.Blocking)));
	}

	void CheckStyles(FAutomationTestBase& Test, const TArray<FLevelArenaStyleEntry>& Entries, const bool bSmall)
	{
		const TArray<FLevelArenaStyleOption> Options = LevelRoomStyles::GetArenaOptions(Entries);
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			if (Entries[Index].Style && (bSmall || Options[Index].Height != ELevelRoomHeight::TwoLayer))
			{
				const FString What = Entries[Index].Style->GetName();
				Test.TestFalse(What + TEXT(": has a core"), Options[Index].Cores.IsEmpty());
				for (const FLevelArenaCoreOption& Core : Options[Index].Cores)
				{
					CheckCore(Test, FString::Printf(TEXT("%s, core %d"), *What, Core.Entry), Core);
				}
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresContentTest, "TypicalShooter.ArenaCores.RunStyles",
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
		ArenaCoresContentTest::CheckStyles(*this, Biome->Rooms.BigArenaStyles, false);
		ArenaCoresContentTest::CheckStyles(*this, Biome->Rooms.SmallArenaStyles, true);
	}
	return true;
}

#endif
