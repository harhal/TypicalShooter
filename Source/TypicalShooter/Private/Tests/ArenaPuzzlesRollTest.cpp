// Tests for rolling an arena reward's puzzle (ArenaPuzzles R3, R4, R11).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleRoll.h"
#include "LevelParamsTestDefaults.h"

namespace ArenaPuzzlesRollTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr int32 Rolls = 2000;

	FArenaPuzzleChances Only(const EArenaPuzzleKind Kind, const float Wave = 0.f, const float Boss = 0.f)
	{
		FArenaPuzzleChances Chances;
		Chances.Kinds = { { EArenaPuzzleKind::PressButton, 0.f }, { Kind, 1.f } };
		Chances.WaveChance = Wave;
		Chances.BossChance = Boss;
		return Chances;
	}

	FArenaPuzzleRollParams MakeParams()
	{
		FArenaPuzzleRollParams Params = LevelParamsTest::Puzzles();
		Params.UpgradedReward = Only(EArenaPuzzleKind::DestroyAllObjects);
		Params.RewardRoom = Only(EArenaPuzzleKind::PressAllButtonsTimed, 1.f);
		Params.BonusElevator = Only(EArenaPuzzleKind::PowerMechanisms, 0.f, 1.f);
		return Params;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesRollTest, "TypicalShooter.ArenaPuzzles.Data.Roll", ArenaPuzzlesRollTest::Flags)
bool FArenaPuzzlesRollTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesRollTest;
	const FArenaPuzzleRollParams Params = MakeParams();
	FRandomStream Random(7);
	TSet<int32> Counts, MechanismCounts;
	for (int32 Index = 0; Index < Rolls; ++Index)
	{
		const FArenaPuzzleSpec Upgraded = ArenaPuzzles::Roll(Params, ELevelRewardKind::Upgraded, Random);
		const FArenaPuzzleSpec RewardRoom = ArenaPuzzles::Roll(Params, ELevelRewardKind::RewardRoom, Random);
		const FArenaPuzzleSpec Elevator = ArenaPuzzles::Roll(Params, ELevelRewardKind::Elevator, Random);
		if (!TestEqual(TEXT("Upgraded kind by its weights"), Upgraded.Kind, EArenaPuzzleKind::DestroyAllObjects)
			|| !TestEqual(TEXT("RewardRoom kind by its weights"), RewardRoom.Kind, EArenaPuzzleKind::PressAllButtonsTimed)
			|| !TestEqual(TEXT("Elevator kind by its weights"), Elevator.Kind, EArenaPuzzleKind::PowerMechanisms))
		{
			return true;
		}
		Counts.Add(Upgraded.TriggerCount);
		MechanismCounts.Add(Elevator.TriggerCount);
		TestEqual(TEXT("Not timed: no limit"), Upgraded.TimeLimit, 0.f);
		TestEqual(TEXT("Timed: limit per trigger"), RewardRoom.TimeLimit, RewardRoom.TriggerCount * Params.TimePerTrigger);
		TestEqual(TEXT("No follow-up at zero chances"), Upgraded.FollowUp, EArenaPuzzleFollowUp::None);
		TestEqual(TEXT("Wave at wave chance 1"), RewardRoom.FollowUp, EArenaPuzzleFollowUp::Wave);
		TestEqual(TEXT("An elevator never gets a boss"), Elevator.FollowUp, EArenaPuzzleFollowUp::None);
	}
	TArray<int32> Sorted = Counts.Array(), SortedMechanisms = MechanismCounts.Array();
	Sorted.Sort();
	SortedMechanisms.Sort();
	TestEqual(TEXT("All ...: 2-4 triggers"), Sorted, TArray<int32>{ 2, 3, 4 });
	TestEqual(TEXT("Mechanisms: 1-3"), SortedMechanisms, TArray<int32>{ 1, 2, 3 });

	FArenaPuzzleRollParams Single = Params;
	Single.UpgradedReward = Only(EArenaPuzzleKind::HitTarget, 0.f, 1.f);
	const FArenaPuzzleSpec Target = ArenaPuzzles::Roll(Single, ELevelRewardKind::Upgraded, Random);
	TestEqual(TEXT("Single kind: one trigger"), Target.TriggerCount, 1);
	TestEqual(TEXT("Boss at boss chance 1"), Target.FollowUp, EArenaPuzzleFollowUp::Boss);

	FArenaPuzzleRollParams Empty = Params;
	Empty.UpgradedReward.Kinds.Reset();
	TestEqual(TEXT("No weights: press a button"), ArenaPuzzles::Roll(Empty, ELevelRewardKind::Upgraded, Random).Kind, EArenaPuzzleKind::PressButton);

	FRandomStream A(42), B(42);
	for (int32 Index = 0; Index < 20; ++Index)
	{
		const FArenaPuzzleSpec First = ArenaPuzzles::Roll(Params, ELevelRewardKind::Upgraded, A);
		const FArenaPuzzleSpec Second = ArenaPuzzles::Roll(Params, ELevelRewardKind::Upgraded, B);
		TestTrue(TEXT("Same seed, same puzzle"), First.Kind == Second.Kind && First.TriggerCount == Second.TriggerCount);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesStableStreamTest, "TypicalShooter.ArenaPuzzles.Data.RollStableStream", ArenaPuzzlesRollTest::Flags)
bool FArenaPuzzlesStableStreamTest::RunTest(const FString& Parameters)
{
	// Whatever is rolled, the stream advances by the same amount, so later rolls of a level don't shift.
	const FArenaPuzzleRollParams Params = ArenaPuzzlesRollTest::MakeParams();
	FRandomStream Single(5), Timed(5);
	ArenaPuzzles::Roll(Params, ELevelRewardKind::Upgraded, Single);
	ArenaPuzzles::Roll(Params, ELevelRewardKind::RewardRoom, Timed);
	TestEqual(TEXT("Stream advanced equally"), Single.GetCurrentSeed(), Timed.GetCurrentSeed());
	return true;
}

#endif
