// Tests for the meta progress save (GameLoop R6).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Meta/MetaProgressSubsystem.h"

namespace GameLoopMetaProgressTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const TCHAR* TestSlot = TEXT("MetaProgress_AutomationTest");

	UMetaProgressSubsystem* MakeLoaded()
	{
		// A subsystem lives inside a game instance; Load stands in for Initialize.
		UMetaProgressSubsystem* Subsystem = NewObject<UMetaProgressSubsystem>(NewObject<UGameInstance>());
		Subsystem->Load(TestSlot);
		return Subsystem;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopMetaProgressDefaultsTest, "TypicalShooter.GameLoop.MetaProgress.DefaultsWithoutSave",
	GameLoopMetaProgressTest::Flags)
bool FGameLoopMetaProgressDefaultsTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopMetaProgressTest;
	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	const UMetaProgressSubsystem* Subsystem = MakeLoaded();
	TestEqual(TEXT("No save: no currency"), Subsystem->GetMetaCurrency(), 0);
	TestFalse(TEXT("Loading does not create a save"), UGameplayStatics::DoesSaveGameExist(TestSlot, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopMetaProgressSaveLoadTest, "TypicalShooter.GameLoop.MetaProgress.SaveLoad",
	GameLoopMetaProgressTest::Flags)
bool FGameLoopMetaProgressSaveLoadTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopMetaProgressTest;
	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	UMetaProgressSubsystem* Writer = MakeLoaded();
	int32 Broadcasts = 0;
	Writer->GetChangedDelegate().AddLambda([&Broadcasts] { ++Broadcasts; });
	Writer->AddMetaCurrency(7);
	Writer->AddMetaCurrency(-10);
	Writer->AddMetaCurrency(5);
	TestEqual(TEXT("Never below zero"), Writer->GetMetaCurrency(), 5);
	TestEqual(TEXT("Every change is broadcast"), Broadcasts, 3);

	const UMetaProgressSubsystem* Reader = MakeLoaded();
	TestEqual(TEXT("A new load reads the saved currency"), Reader->GetMetaCurrency(), 5);
	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopMetaProgressStoryTest, "TypicalShooter.GameLoop.MetaProgress.StoryEvents",
	GameLoopMetaProgressTest::Flags)
bool FGameLoopMetaProgressStoryTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopMetaProgressTest;
	const FGameplayTag First = FGameplayTag::RequestGameplayTag(TEXT("Story.Chapter1.Completed"));
	const FGameplayTag Second = FGameplayTag::RequestGameplayTag(TEXT("Story.Chapter2.Completed"));
	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	UMetaProgressSubsystem* Writer = MakeLoaded();
	TestTrue(TEXT("Nothing happened yet"), Writer->GetStoryEvents().IsEmpty());
	int32 Broadcasts = 0;
	Writer->GetChangedDelegate().AddLambda([&Broadcasts] { ++Broadcasts; });
	Writer->AddStoryEvent(First);
	Writer->AddStoryEvent(First);
	Writer->AddStoryEvent(FGameplayTag());
	TestEqual(TEXT("An event happens once"), Broadcasts, 1);

	const FGameplayTagContainer Saved = MakeLoaded()->GetStoryEvents();
	TestTrue(TEXT("A new load reads it"), Saved.HasTagExact(First) && !Saved.HasTagExact(Second) && Saved.Num() == 1);
	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopMetaProgressAreasTest, "TypicalShooter.GameLoop.MetaProgress.InventoryAreas",
	GameLoopMetaProgressTest::Flags)
bool FGameLoopMetaProgressAreasTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopMetaProgressTest;
	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	UMetaProgressSubsystem* Writer = MakeLoaded();
	TestTrue(TEXT("Nothing is opened yet"), Writer->GetInventoryAreas().IsEmpty());
	int32 Broadcasts = 0;
	Writer->GetChangedDelegate().AddLambda([&Broadcasts] { ++Broadcasts; });
	Writer->AddInventoryArea(4);
	Writer->AddInventoryArea(1);
	Writer->AddInventoryArea(4);
	Writer->AddInventoryArea(INDEX_NONE);
	TestEqual(TEXT("An area opens once"), Broadcasts, 2);
	TestTrue(TEXT("A new load reads them, in any order of opening"), MakeLoaded()->GetInventoryAreas() == TArray<int32>({ 4, 1 }));

	Writer->AddMetaCurrency(3);
	Writer->ClearInventoryAreas();
	Writer->ClearInventoryAreas();
	TestEqual(TEXT("They close once"), Broadcasts, 4);
	const UMetaProgressSubsystem* Reader = MakeLoaded();
	TestTrue(TEXT("Closed in the save too"), Reader->GetInventoryAreas().IsEmpty());
	TestEqual(TEXT("... and nothing else is lost"), Reader->GetMetaCurrency(), 3);
	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopMetaProgressSlotsTest, "TypicalShooter.GameLoop.MetaProgress.SlotLevels",
	GameLoopMetaProgressTest::Flags)
bool FGameLoopMetaProgressSlotsTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopMetaProgressTest;
	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	UMetaProgressSubsystem* Writer = MakeLoaded();
	TestTrue(TEXT("No slot is upgraded yet"), Writer->GetSlotLevels().IsEmpty());
	int32 Broadcasts = 0;
	Writer->GetChangedDelegate().AddLambda([&Broadcasts] { ++Broadcasts; });
	Writer->SetSlotLevel(2, 1);
	Writer->SetSlotLevel(2, 1);
	Writer->SetSlotLevel(INDEX_NONE, 1);
	Writer->SetSlotLevel(0, -1);
	TestEqual(TEXT("Only a change is saved"), Broadcasts, 1);
	Writer->SetSlotLevel(0, 3);
	TestTrue(TEXT("A new load reads them"), MakeLoaded()->GetSlotLevels() == TArray<int32>({ 3, 0, 1 }));

	Writer->AddInventoryArea(4);
	Writer->ClearSlotLevels();
	Writer->ClearSlotLevels();
	TestEqual(TEXT("They are cleared once"), Broadcasts, 4);
	const UMetaProgressSubsystem* Reader = MakeLoaded();
	TestTrue(TEXT("Cleared in the save too"), Reader->GetSlotLevels().IsEmpty());
	TestEqual(TEXT("... and nothing else is lost"), Reader->GetInventoryAreas().Num(), 1);
	UGameplayStatics::DeleteGameInSlot(TestSlot, 0);
	return true;
}

#endif
