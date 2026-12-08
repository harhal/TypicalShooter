// Tests for the arena puzzle data (ArenaPuzzles R3, R4, R10): kinds, difficulty, reward rarity step.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"

namespace ArenaPuzzlesDataTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	struct FKindRow
	{
		EArenaPuzzleKind Kind;
		EArenaTriggerKind Trigger;
		EArenaPuzzleDifficulty Difficulty;
		bool bTimed;
		bool bSingle;
	};

	using P = EArenaPuzzleKind;
	using T = EArenaTriggerKind;
	using D = EArenaPuzzleDifficulty;

	const FKindRow Rows[] = {
		{ P::PressButton, T::Button, D::VeryEasy, false, true },
		{ P::DestroyObject, T::Destructible, D::VeryEasy, false, true },
		{ P::HitTarget, T::Target, D::VeryEasy, false, true },
		{ P::PressAllButtons, T::Button, D::Easy, false, false },
		{ P::DestroyAllObjects, T::Destructible, D::Medium, false, false },
		{ P::HitAllTargetsTimed, T::Target, D::Medium, true, false },
		{ P::PressAllButtonsTimed, T::Button, D::Hard, true, false },
		{ P::PowerMechanisms, T::Mechanism, D::Medium, false, false },
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesKindsTest, "TypicalShooter.ArenaPuzzles.Data.Kinds", ArenaPuzzlesDataTest::Flags)
bool FArenaPuzzlesKindsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Every kind has a row"), static_cast<int32>(UE_ARRAY_COUNT(ArenaPuzzlesDataTest::Rows)), ArenaPuzzles::NumKinds);
	for (const ArenaPuzzlesDataTest::FKindRow& Row : ArenaPuzzlesDataTest::Rows)
	{
		const FString Name = UEnum::GetValueAsString(Row.Kind);
		TestEqual(Name + TEXT(" trigger"), ArenaPuzzles::GetTriggerKind(Row.Kind), Row.Trigger);
		TestEqual(Name + TEXT(" difficulty"), ArenaPuzzles::GetDifficulty(Row.Kind), Row.Difficulty);
		TestEqual(Name + TEXT(" timed"), ArenaPuzzles::IsTimed(Row.Kind), Row.bTimed);
		TestEqual(Name + TEXT(" single"), ArenaPuzzles::IsSingle(Row.Kind), Row.bSingle);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesRewardStepTest, "TypicalShooter.ArenaPuzzles.Data.RewardStep", ArenaPuzzlesDataTest::Flags)
bool FArenaPuzzlesRewardStepTest::RunTest(const FString& Parameters)
{
	using P = EArenaPuzzleKind;
	using F = EArenaPuzzleFollowUp;
	TestEqual(TEXT("Very easy: +1"), ArenaPuzzles::GetRewardStep(P::PressButton, F::None), 1);
	TestEqual(TEXT("Easy: +1"), ArenaPuzzles::GetRewardStep(P::PressAllButtons, F::None), 1);
	TestEqual(TEXT("Medium: +2"), ArenaPuzzles::GetRewardStep(P::DestroyAllObjects, F::None), 2);
	TestEqual(TEXT("Hard: +3"), ArenaPuzzles::GetRewardStep(P::PressAllButtonsTimed, F::None), 3);
	TestEqual(TEXT("Very easy + wave: +2"), ArenaPuzzles::GetRewardStep(P::HitTarget, F::Wave), 2);
	TestEqual(TEXT("Very easy + boss: +3"), ArenaPuzzles::GetRewardStep(P::DestroyObject, F::Boss), 3);
	TestEqual(TEXT("Hard + boss: +5"), ArenaPuzzles::GetRewardStep(P::PressAllButtonsTimed, F::Boss), 5);

	TestEqual(TEXT("Base + step"), ArenaPuzzles::GetRewardQuality(1, P::HitAllTargetsTimed, F::Wave, 10), 4);
	TestEqual(TEXT("Capped at the highest rarity"), ArenaPuzzles::GetRewardQuality(1, P::PressAllButtonsTimed, F::Boss, 4), 4);
	return true;
}

#endif
