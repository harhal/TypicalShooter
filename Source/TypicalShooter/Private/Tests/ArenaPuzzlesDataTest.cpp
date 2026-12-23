// Tests for the arena puzzle data (ArenaPuzzles R3, R4, R10): kinds, difficulty, reward rarity step.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "LevelParamsTestDefaults.h"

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesEffortTest, "TypicalShooter.ArenaPuzzles.Data.Effort", ArenaPuzzlesDataTest::Flags)
bool FArenaPuzzlesEffortTest::RunTest(const FString& Parameters)
{
	using P = EArenaPuzzleKind;
	using F = EArenaPuzzleFollowUp;
	auto Effort = [](const P Kind, const int32 Count, const F FollowUp = F::None, const int32 Trigger = 1)
	{
		FArenaPuzzleSpec Spec;
		Spec.Kind = Kind;
		Spec.TriggerCount = Count;
		Spec.FollowUp = FollowUp;
		Spec.TriggerEffort = Trigger;
		return ArenaPuzzles::GetEffort(Spec, LevelParamsTest::Efforts());
	};
	TestEqual(TEXT("One trigger: its own"), Effort(P::PressButton, 1), 1);
	TestEqual(TEXT("Several: +1, however many"), Effort(P::PressAllButtons, 5), 2);
	TestEqual(TEXT("Only one found a slot: nothing more"), Effort(P::DestroyAllObjects, 1), 1);
	TestEqual(TEXT("Timed: +1"), Effort(P::PressAllButtonsTimed, 3), 3);
	TestEqual(TEXT("A wave: +1"), Effort(P::HitTarget, 1, F::Wave), 2);
	TestEqual(TEXT("A boss: +2"), Effort(P::PressAllButtonsTimed, 3, F::Boss), 5);
	TestEqual(TEXT("Mechanisms: the hardest one"), Effort(P::PowerMechanisms, 2, F::None, 3), 4);
	return true;
}

#endif
