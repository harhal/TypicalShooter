// Tests for ULevelStateComponent's power links (TileStates R1a, R4, R8, R9, R9a, R9c): every source needed, power lost,
// a source powering whatever its own state, no rings.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "LevelGen/States/LevelStateComponent.h"

namespace TileStatesPowerTest
{
	ULevelStateComponent* MakeObject(UWorld& World)
	{
		AActor* Actor = World.SpawnActor<AActor>();
		ULevelStateComponent* State = NewObject<ULevelStateComponent>(Actor);
		State->SupportedStates = TileStates::MakeStates({ETileState::Broken, ETileState::Sealed, ETileState::AwaitingPower});
		State->RegisterComponent();
		return State;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesPowerTest, "TypicalShooter.TileStates.Power",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesPowerTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	ULevelStateComponent* Puzzle = TileStatesPowerTest::MakeObject(*Fixture.World);
	ULevelStateComponent* Mechanism = TileStatesPowerTest::MakeObject(*Fixture.World);
	ULevelStateComponent* Other = TileStatesPowerTest::MakeObject(*Fixture.World);
	ULevelStateComponent* Door = TileStatesPowerTest::MakeObject(*Fixture.World);
	int32 DoorChanges = 0;
	Door->GetStateChangedDelegate().AddLambda([&DoorChanges](ULevelStateComponent*) { ++DoorChanges; });
	auto DoorIs = [this, Door](const TCHAR* What, const ETileState Expected) { TestTrue(What, Door->GetState() == Expected); };

	DoorIs(TEXT("No sources: ready"), ETileState::Ready);
	TestTrue(TEXT("Linked"), Door->AddSource(Mechanism));
	DoorIs(TEXT("Linked to a source without power: awaits it"), ETileState::AwaitingPower);
	TestEqual(TEXT("Told once"), DoorChanges, 1);
	Mechanism->SetPowering(true);
	DoorIs(TEXT("Powered"), ETileState::Ready);
	TestTrue(TEXT("A second source"), Door->AddSource(Other));
	DoorIs(TEXT("Needs every source"), ETileState::AwaitingPower);
	Other->SetPowering(true);
	DoorIs(TEXT("Both power"), ETileState::Ready);
	const int32 Before = DoorChanges;
	Other->SetPowering(true);
	TestEqual(TEXT("No change, no event"), DoorChanges, Before);
	Other->SetPowering(false);
	DoorIs(TEXT("One lost"), ETileState::AwaitingPower);
	Other->SetPowering(true);

	TestTrue(TEXT("The mechanism needs the puzzle"), Mechanism->AddSource(Puzzle));
	TestTrue(TEXT("Unpowered mechanism cannot be used"), Mechanism->GetState() == ETileState::AwaitingPower && !Mechanism->CanUse());
	TestTrue(TEXT("but keeps powering"), Mechanism->IsPowering());
	DoorIs(TEXT("so the door stays ready"), ETileState::Ready);
	Mechanism->SetFight(true);
	DoorIs(TEXT("a sealed source powers too"), ETileState::Ready);
	Mechanism->SetBroken(true);
	TestTrue(TEXT("Broken over sealed"), Mechanism->GetState() == ETileState::Broken);
	DoorIs(TEXT("and a broken one"), ETileState::Ready);

	TestFalse(TEXT("Not its own source"), Door->AddSource(Door));
	TestFalse(TEXT("Not twice"), Door->AddSource(Mechanism));
	TestFalse(TEXT("No source"), Door->AddSource(nullptr));
	TestFalse(TEXT("No ring"), Puzzle->AddSource(Door));
	TestEqual(TEXT("Nothing linked by the refused calls"), Puzzle->GetSources().Num(), 0);

	Door->SetFight(true);
	Other->SetPowering(false);
	DoorIs(TEXT("Sealed while its power goes"), ETileState::Sealed);
	Door->SetFight(false);
	DoorIs(TEXT("After the fight: by the power it has now"), ETileState::AwaitingPower);
	return true;
}

#endif
