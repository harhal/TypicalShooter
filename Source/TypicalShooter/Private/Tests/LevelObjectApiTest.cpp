// The API of puzzle triggers and mechanisms for their blueprints (NoConstantsInCode R7c, R7d): commands obey the level's
// rules whatever the graph asks, events come once per change, the first ones as instant.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "LevelObjectTestActors.h"
#include "ShootingTestFixture.h"
#include "Items/GameItemSettings.h"
#include "LevelGen/States/LevelStateComponent.h"

namespace LevelObjectApiTest
{
	using FEvents = TArray<FString>;

	FString State(const ETileState State, const TCHAR* Suffix = TEXT(""))
	{
		return FString::Printf(TEXT("state %d%s"), static_cast<int32>(State), Suffix);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesTriggerApiTest, "TypicalShooter.ArenaPuzzles.Triggers.Api", ShootingTest::Flags)
bool FArenaPuzzlesTriggerApiTest::RunTest(const FString& Parameters)
{
	using namespace LevelObjectApiTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelObjectTestTrigger* Trigger = Fixture.World->SpawnActor<ALevelObjectTestTrigger>();
	TestTrue(TEXT("Appears in its state at once"), Trigger->Events == FEvents({State(ETileState::Ready, TEXT("!")), TEXT("reset!")}));

	Trigger->Events.Reset();
	Trigger->GetStates()->SetFight(true);
	TestTrue(TEXT("Sealed: does not count whatever the graph asks"), !Trigger->RequestCount() && !Trigger->IsCounted());
	Trigger->GetStates()->SetFight(false);
	TestTrue(TEXT("The graph hears of its state"), Trigger->Events == FEvents({State(ETileState::Sealed), State(ETileState::Ready)}));

	Trigger->Events.Reset();
	Trigger->bIgnoresUse = true;
	IPlayerInteractive::Execute_Interact(Trigger, EInteractionType::Press);
	TestTrue(TEXT("The graph decides what using it does"), !Trigger->IsCounted() && Trigger->Events == FEvents({TEXT("used")}));
	TestTrue(TEXT("... and may count it later"), Trigger->RequestCount() && Trigger->IsCounted());
	TestTrue(TEXT("Counted: fine to ask again, no second event"), Trigger->RequestCount() && Trigger->Events == FEvents({TEXT("used"), TEXT("counted")}));
	IPlayerInteractive::Execute_Interact(Trigger, EInteractionType::Press);
	TestEqual(TEXT("A counted one is not used again"), Trigger->Events.Num(), 2);
	Trigger->ResetTrigger();
	TestTrue(TEXT("The graph hears of the reset"), Trigger->Events.Last() == TEXT("reset"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsMechanismApiTest, "TypicalShooter.LevelRooms.MechanismApi", ShootingTest::Flags)
bool FLevelRoomsMechanismApiTest::RunTest(const FString& Parameters)
{
	using namespace LevelObjectApiTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelObjectTestMechanism* Mechanism = Fixture.World->SpawnActor<ALevelObjectTestMechanism>();
	TestTrue(TEXT("Appears in its state at once"), Mechanism->Events == FEvents({State(ETileState::Ready, TEXT("!")), TEXT("idle!")}));

	Mechanism->Events.Reset();
	Mechanism->InventoryComponent->AddItem(GameItems::MakeSoul(), FHhAxialCoord(0, 0));
	TestTrue(TEXT("The graph hears it powers"), Mechanism->IsPowering() && Mechanism->Events == FEvents({TEXT("powering")}));
	Mechanism->GetStates()->SetFight(true);
	TestTrue(TEXT("... and of its state, powering on"), Mechanism->IsPowering() && Mechanism->GetTileState() == ETileState::Sealed
		&& Mechanism->Events == FEvents({TEXT("powering"), State(ETileState::Sealed)}));

	ALevelObjectTestMechanism* Full = Fixture.World->SpawnActorDeferred<ALevelObjectTestMechanism>(ALevelObjectTestMechanism::StaticClass(), FTransform::Identity);
	Full->InventoryComponent->AddItem(GameItems::MakeSoul(), FHhAxialCoord(0, 0));
	Full->FinishSpawning(FTransform::Identity);
	TestTrue(TEXT("One with its element inside appears powering"), Full->Events == FEvents({State(ETileState::Ready, TEXT("!")), TEXT("powering!")}));
	return true;
}

#endif
