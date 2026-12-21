// Content test for the full run (RunBiomes R5, R10; edited by hand): DA_Run_Default is valid, its levels grow in level and
// each has a layout and biomes, the finale comes after them with a stronger boss, and Lvl_Rooms plays it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "Shooting/HealthComponent.h"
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

	/** The finale (RunBiomes R10): Boardroom after the last level, a finale layout, a boss stronger than BP_Boss. */
	void CheckFinale(FAutomationTestBase& Test, const URunDefinition& Run)
	{
		const FRunLevel& Finale = Run.Finale;
		const ULevelBiome* Boardroom = Finale.Biomes.Num() == 1 ? Finale.Biomes[0].Biome.Get() : nullptr;
		Test.TestNotNull(TEXT("finale: one biome"), Boardroom);
		Test.TestTrue(TEXT("finale: after the last level"), !Run.Levels.IsEmpty() && Finale.Level > Run.Levels.Last().Level);
		Test.TestTrue(TEXT("finale: a finale layout"), Finale.LayoutProfile && Finale.LayoutProfile->Rooms.bFinale);
		const ULevelElevatorStyle* Lift = Boardroom ? Boardroom->Rooms.ElevatorStyle.Get() : nullptr;
		const UClass* Boss = Lift ? Lift->BossClass.LoadSynchronous() : nullptr;
		const UClass* Stub = LoadClass<AEnemyCharacter>(nullptr, TEXT("/Game/Enemies/Blueprints/Common/Test/Common/BP_Boss.BP_Boss_C"));
		if (!Test.TestTrue(TEXT("finale: its boss derives BP_Boss"), Boss && Stub && Boss != Stub && Boss->IsChildOf(Stub)))
		{
			return;
		}
		const UHealthComponent* Health = Boss->GetDefaultObject<AActor>()->FindComponentByClass<UHealthComponent>();
		const UHealthComponent* StubHealth = Stub->GetDefaultObject<AActor>()->FindComponentByClass<UHealthComponent>();
		Test.TestTrue(TEXT("finale: its boss is stronger"), Health && StubHealth && Health->MaxHealth > StubHealth->MaxHealth);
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
	CheckFinale(*this, *Run);
	TestTrue(TEXT("Lvl_Rooms plays DA_Run_Default"), FindMapRun() == Run);
	return true;
}

#endif
