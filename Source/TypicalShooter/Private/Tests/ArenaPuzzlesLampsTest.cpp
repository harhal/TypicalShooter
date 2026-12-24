// Tests for the lamps of an arena puzzle (ArenaPuzzles R8): states by progress, blinking, the lamps a puzzle asks for.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/States/LevelStateSettings.h"
#include "ShootingTestFixture.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleLamps.h"

namespace ArenaPuzzlesLampsTest
{
	using L = EArenaLampState;

	FArenaPuzzleProgress Make(const EArenaPuzzleState State, const int32 Counted, const int32 Triggers, const bool bFollowUp, const bool bTiming = false)
	{
		FArenaPuzzleProgress Progress;
		Progress.State = State;
		Progress.Counted = Counted;
		Progress.Triggers = Triggers;
		Progress.bFollowUp = bFollowUp;
		Progress.TimeLimit = bTiming ? 10.f : 0.f;
		Progress.TimerEnd = bTiming ? 5.f : -1.f;
		return Progress;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesLampStatesTest, "TypicalShooter.ArenaPuzzles.Lamps.States", ShootingTest::Flags)
bool FArenaPuzzlesLampStatesTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesLampsTest;
	using S = EArenaPuzzleState;
	TestEqual(TEXT("Waiting: all off, a lamp per trigger + follow-up"), ArenaPuzzleLamps::GetStates(Make(S::Waiting, 0, 3, true)),
		TArray<L>{ L::Off, L::Off, L::Off, L::Off });
	TestEqual(TEXT("Active: counted lamps on"), ArenaPuzzleLamps::GetStates(Make(S::Active, 2, 3, false)),
		TArray<L>{ L::On, L::On, L::Off });
	TestEqual(TEXT("Timer running: counted lamps blink"), ArenaPuzzleLamps::GetStates(Make(S::Active, 1, 2, true, true)),
		TArray<L>{ L::Blinking, L::Off, L::Off });
	TestEqual(TEXT("Follow-up fight: its lamp blinks"), ArenaPuzzleLamps::GetStates(Make(S::FollowUp, 2, 2, true)),
		TArray<L>{ L::On, L::On, L::Blinking });
	TestEqual(TEXT("Solved: all on"), ArenaPuzzleLamps::GetStates(Make(S::Solved, 2, 2, true)),
		TArray<L>{ L::On, L::On, L::On });

	TestTrue(TEXT("Blinks faster as the time runs out"),
		ArenaPuzzleLamps::GetBlinkInterval(1.f, 10.f) < ArenaPuzzleLamps::GetBlinkInterval(9.f, 10.f));
	TestEqual(TEXT("Slowest with the whole time left"), ArenaPuzzleLamps::GetBlinkInterval(10.f, 10.f), ULevelStateSettings::Get().PuzzleSlowBlink);
	TestEqual(TEXT("Fastest with no time left"), ArenaPuzzleLamps::GetBlinkInterval(0.f, 10.f), ULevelStateSettings::Get().PuzzleFastBlink);

	TestTrue(TEXT("On: lit"), ArenaPuzzleLamps::IsLit(L::On, 0.5f, 0.3f));
	TestFalse(TEXT("Off: dark"), ArenaPuzzleLamps::IsLit(L::Off, 0.5f, 0.1f));
	TestTrue(TEXT("Blinking: lit in the first half"), ArenaPuzzleLamps::IsLit(L::Blinking, 0.5f, 1.1f));
	TestFalse(TEXT("Blinking: dark in the second half"), ArenaPuzzleLamps::IsLit(L::Blinking, 0.5f, 1.3f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesLampRowTest, "TypicalShooter.ArenaPuzzles.Lamps.Row", ShootingTest::Flags)
bool FArenaPuzzlesLampRowTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	AArenaPuzzle* Puzzle = World.SpawnActorDeferred<AArenaPuzzle>(AArenaPuzzle::StaticClass(), FTransform::Identity);
	Puzzle->Spec.Kind = EArenaPuzzleKind::PressAllButtons;
	Puzzle->Spec.FollowUp = EArenaPuzzleFollowUp::Wave;
	Puzzle->FollowUpWaves.AddDefaulted();
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Puzzle->Triggers.Add(World.SpawnActor<AArenaButtonTrigger>(FVector(0.f, 200.f * Index, 0.f), FRotator::ZeroRotator));
	}
	Puzzle->FinishSpawning(FTransform::Identity);

	TestTrue(TEXT("The puzzle replicates"), Puzzle->GetIsReplicated());
	const FProperty* Progress = FindFProperty<FProperty>(AArenaPuzzle::StaticClass(), TEXT("Progress"));
	TestTrue(TEXT("Its progress replicates"), Progress && Progress->HasAnyPropertyFlags(CPF_Net));
	TestEqual(TEXT("Progress: triggers"), Puzzle->GetProgress().Triggers, 2);
	TestTrue(TEXT("Progress: follow-up"), Puzzle->GetProgress().bFollowUp);
	TArray<EArenaLampState> LampStates;
	TArray<float> Intervals;
	Puzzle->AddLamps(LampStates, Intervals);
	TestEqual(TEXT("A lamp per trigger + one for the follow-up"), LampStates.Num(), 3);
	TestEqual(TEXT("... each with its blink interval"), Intervals.Num(), 3);
	return true;
}

#endif
