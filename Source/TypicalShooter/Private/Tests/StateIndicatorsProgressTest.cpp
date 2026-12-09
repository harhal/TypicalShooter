// Tests for the progress mode of the lamp row (StateIndicators R3a): any number of lamps with their own blink, the
// arena puzzle draws its lamps through it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "UI/Style/HudStyle.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStateIndicatorsProgressTest, "TypicalShooter.StateIndicators.Progress", ShootingTest::Flags)
bool FStateIndicatorsProgressTest::RunTest(const FString& Parameters)
{
	using L = EArenaLampState;
	ShootingTest::FWorldFixture Fixture(true);
	AActor* Actor = Fixture.World->SpawnActor<AActor>();
	UStateIndicatorComponent* Indicator = NewObject<UStateIndicatorComponent>(Actor);
	Actor->SetRootComponent(Indicator);
	Indicator->RegisterComponent();

	const TArray<L> States = { L::On, L::Off, L::On, L::Blinking };
	const TArray<float> Intervals = { 0.f, 0.f, 0.f, 0.4f };
	Indicator->SetProgress(States, Intervals);
	TestTrue(TEXT("Shows progress"), Indicator->IsShowingProgress());
	TestEqual(TEXT("A lamp per progress state"), Indicator->GetVisibleLampCount(), 4);
	TestTrue(TEXT("On lamp lit"), Indicator->IsLampLit(0));
	TestFalse(TEXT("Off lamp dark"), Indicator->IsLampLit(1));
	TestTrue(TEXT("Blinking lamp lit in its first half"), Indicator->IsLampLit(3));
	TestEqual(TEXT("Progress colour: interactive"), Indicator->GetLampColor(), HudStyle::Color(EHudColor::Interactive));
	TestTrue(TEXT("Ticks while a lamp blinks"), Indicator->IsComponentTickEnabled());
	Fixture.Tick(0.3f);
	TestFalse(TEXT("Blinking lamp dark in its second half"), Indicator->IsLampLit(3));

	Indicator->SetProgress({ L::On, L::On }, { 0.f, 0.f });
	TestEqual(TEXT("Fewer lamps"), Indicator->GetVisibleLampCount(), 2);
	TestFalse(TEXT("Steady: no tick"), Indicator->IsComponentTickEnabled());

	Indicator->SetState(EStateIndicator::Working);
	TestFalse(TEXT("A state replaces the progress"), Indicator->IsShowingProgress());
	TestEqual(TEXT("State row"), Indicator->GetVisibleLampCount(), 3);

	AArenaPuzzle* Puzzle = Fixture.World->SpawnActorDeferred<AArenaPuzzle>(AArenaPuzzle::StaticClass(), FTransform::Identity);
	Puzzle->Spec.Kind = EArenaPuzzleKind::PressAllButtons;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Puzzle->Triggers.Add(Fixture.World->SpawnActor<AArenaButtonTrigger>(FVector(0.f, 200.f * Index, 500.f), FRotator::ZeroRotator));
	}
	Puzzle->FinishSpawning(FTransform::Identity);
	const UStateIndicatorComponent* PuzzleLamps = Puzzle->GetIndicator();
	TestTrue(TEXT("The puzzle shows its progress through an indicator"), PuzzleLamps && PuzzleLamps->IsShowingProgress());
	TestEqual(TEXT("A lamp per trigger"), PuzzleLamps ? PuzzleLamps->GetVisibleLampCount() : 0, 2);
	TestEqual(TEXT("Puzzle lamps keep their scale"), PuzzleLamps && !PuzzleLamps->GetLamps().IsEmpty()
		? PuzzleLamps->GetLamps()[0]->GetRelativeScale3D() : FVector::ZeroVector, Puzzle->LampScale);
	return true;
}

#endif
