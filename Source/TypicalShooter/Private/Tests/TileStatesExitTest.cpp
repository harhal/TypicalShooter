// Tests for the exit's states (TileStates R16-R19): ready without a source, awaits its source's power, sealed by a fight;
// waiting for the players is a sign of a ready exit, not a state.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "StateIndicators/StateIndicatorSettings.h"
#include "LevelExitTestContent.h"
#include "ShootingTestFixture.h"
#include "Components/TextRenderComponent.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "TileStatesTestActors.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesExitTest, "TypicalShooter.TileStates.Exit", ShootingTest::Flags)
bool FTileStatesExitTest::RunTest(const FString& Parameters)
{
	using S = EStateIndicator;
	const ShootingTest::FWorldFixture Fixture(true);
	ALevelExit* Exit = LevelExitTest::Spawn(*Fixture.World);
	ULevelStateComponent* States = Exit->GetStates();
	int32 Uses = 0;
	Exit->GetUsedDelegate().AddLambda([&Uses](const ALevelExit*) { ++Uses; });
	auto Use = [Exit]() { IPlayerInteractive::Execute_Interact(Exit, EInteractionType::Enter); };
	auto Name = [Exit]() { return IPlayerInteractive::Execute_GetInteractionName(Exit).ToString(); };
	auto Shows = [Exit](const EStateIndicator State) { return LevelExitTest::GetLamps(*Exit)->GetState() == State; };

	TestTrue(TEXT("Without a source: ready from the start (R17)"), States->GetState() == ETileState::Ready && Shows(S::Working));
	Use();
	TestEqual(TEXT("It can be used"), Uses, 1);
	const FString OpenSign = LevelExitTest::GetSignText(*Exit);

	Exit->SetWaiting(true);
	TestTrue(TEXT("Waiting for players: still ready (R19)"), States->GetState() == ETileState::Ready);
	TestTrue(TEXT("Its lamps tell"), Shows(S::Waiting));
	TestTrue(TEXT("They blink cyan"), StateIndicatorPattern::GetColor(S::Waiting) == EHudColor::Player && StateIndicatorPattern::IsAnimated(S::Waiting)
		&& StateIndicatorPattern::GetLamps(S::Waiting).Num() == 3 && !StateIndicatorPattern::IsLit(S::Waiting, 0, 0.6f * GetDefault<UStateIndicatorSettings>()->FightInterval));
	Exit->SetWaiting(false);

	States->SetFight(true);
	TestTrue(TEXT("A fight seals it"), States->GetState() == ETileState::Sealed && Shows(S::Fight));
	TestTrue(TEXT("Its name says so"), Name().Contains(TEXT("sealed")));
	TestNotEqual(TEXT("Its sign too"), LevelExitTest::GetSignText(*Exit), OpenSign);
	Use();
	TestEqual(TEXT("Sealed: no way out"), Uses, 1);
	States->SetFight(false);
	TestEqual(TEXT("The sign after the fight"), LevelExitTest::GetSignText(*Exit), OpenSign);

	ATileStatesTestObject* Boss = Fixture.World->SpawnActor<ATileStatesTestObject>();
	States->AddSource(Boss->State);
	TestTrue(TEXT("A source without power: awaits it (R18)"), States->GetState() == ETileState::AwaitingPower && Shows(S::NoPower));
	TestTrue(TEXT("Its name says so too"), Name().Contains(TEXT("no power")));
	Use();
	TestEqual(TEXT("No power: no way out"), Uses, 1);
	Boss->State->SetPowering(true);
	Use();
	TestEqual(TEXT("Powered: can be used"), Uses, 2);
	return true;
}

#endif
