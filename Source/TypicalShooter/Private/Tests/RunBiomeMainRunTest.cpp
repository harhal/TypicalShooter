// Content test for the full run (RunBiomes R5, R10; edited by hand): DA_Run_Default is valid, its levels grow in level and
// each has a layout, biomes and a boss, and Lvl_Rooms plays it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Run/RunLevels.h"
#include "Tests/RunContentTestFixture.h"

namespace RunBiomeMainRunTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const TCHAR* MapPath = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms");

	void CheckLevel(FAutomationTestBase& Test, const int32 Index, const FRunLevel& Level, const int32 PreviousLevel)
	{
		const FString What = FString::Printf(TEXT("level %d"), Index + 1);
		Test.TestTrue(What + TEXT(": higher than the one before"), Level.Level > PreviousLevel);
		Test.TestNotNull(What + TEXT(": layout profile"), Level.LayoutProfile.Get());
		Test.TestTrue(What + TEXT(": biomes"), Level.Biomes.ContainsByPredicate([](const FRunBiomeEntry& Entry) { return Entry.Biome && Entry.Weight > 0.f; }));
	}

	const URunDefinition* FindMapRun()
	{
		UPackage* Package = LoadPackage(nullptr, MapPath, LOAD_None);
		const UWorld* World = Package ? UWorld::FindWorldInPackage(Package) : nullptr;
		for (const AActor* Actor : World ? World->PersistentLevel->Actors : TArray<TObjectPtr<AActor>>())
		{
			if (const ALevelRoomsBuilder* Builder = Cast<ALevelRoomsBuilder>(Actor))
			{
				return Builder->Run;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeMainRunTest, "TypicalShooter.RunBiomes.MainRun", RunBiomeMainRunTest::Flags)
bool FRunBiomeMainRunTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeMainRunTest;
	const URunDefinition* Run = RunContentTest::LoadRun();
	if (!TestNotNull(TEXT("DA_Run_Default"), Run))
	{
		return false;
	}
	TestEqual(TEXT("valid run"), RunLevels::Validate(*Run).Num(), 0);
	TestEqual(TEXT("6 levels"), Run->Levels.Num(), 6);
	for (int32 Index = 0; Index < Run->Levels.Num(); ++Index)
	{
		CheckLevel(*this, Index, Run->Levels[Index], Index > 0 ? Run->Levels[Index - 1].Level : 0);
	}
	TestTrue(TEXT("has story chapters"), Run->Chapters.Num() > 0);
	TestTrue(TEXT("Lvl_Rooms plays DA_Run_Default"), FindMapRun() == Run);
	return true;
}

#endif
