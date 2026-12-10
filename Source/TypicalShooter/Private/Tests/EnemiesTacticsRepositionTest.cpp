// Tests for EnemyReposition::Decide: an enemy keeps its stand point until there is a named reason to leave it (R1).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Tactics/EnemyReposition.h"

namespace EnemiesTacticsRepositionTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FEnemyRepositionSettings Settings()
	{
		FEnemyRepositionSettings Out;
		Out.MinHoldTime = 3.f;
		Out.LostSightTime = 1.5f;
		Out.BandTolerance = 100.f;
		return Out;
	}

	/** Standing on its point for 10 s, in the middle of the band [600, 1000], seeing the target. */
	FEnemyRepositionInput Holding()
	{
		FEnemyRepositionInput In;
		In.bHasStandPoint = true;
		In.bArrived = true;
		In.ArrivedTime = 0.0;
		In.Now = 10.0;
		In.Band = {600.f, 1000.f};
		In.StandPointDistance = 800.f;
		In.bSeesTarget = true;
		return In;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRepositionFirstPointTest, "TypicalShooter.Enemies.Tactics.Reposition.FirstPoint",
	EnemiesTacticsRepositionTest::Flags)
bool FEnemiesRepositionFirstPointTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTacticsRepositionTest;
	FEnemyRepositionInput In;
	TestEqual(TEXT("No stand point yet: pick one"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::NoStandPoint);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRepositionHoldsTest, "TypicalShooter.Enemies.Tactics.Reposition.HoldsWithoutReason",
	EnemiesTacticsRepositionTest::Flags)
bool FEnemiesRepositionHoldsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTacticsRepositionTest;
	TestEqual(TEXT("In band, sees the target: hold"), EnemyReposition::Decide(Holding(), Settings()), EEnemyRepositionReason::None);

	FEnemyRepositionInput Moving = Holding();
	Moving.bArrived = false;
	TestEqual(TEXT("On the way to a good point: keep going there"), EnemyReposition::Decide(Moving, Settings()),
		EEnemyRepositionReason::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRepositionBandTest, "TypicalShooter.Enemies.Tactics.Reposition.OutOfBand",
	EnemiesTacticsRepositionTest::Flags)
bool FEnemiesRepositionBandTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTacticsRepositionTest;
	FEnemyRepositionInput In = Holding();
	In.StandPointDistance = 1080.f;
	TestEqual(TEXT("Within the tolerance past the edge: hold"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::None);
	In.StandPointDistance = 520.f;
	TestEqual(TEXT("Within the tolerance before the edge: hold"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::None);
	In.StandPointDistance = 1200.f;
	TestEqual(TEXT("Target moved away: out of band"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::OutOfBand);
	In.StandPointDistance = 300.f;
	TestEqual(TEXT("Target came close: out of band"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::OutOfBand);

	In.bArrived = false;
	TestEqual(TEXT("On the way: the point is re-picked at once"), EnemyReposition::Decide(In, Settings()),
		EEnemyRepositionReason::OutOfBand);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRepositionHoldTimeTest, "TypicalShooter.Enemies.Tactics.Reposition.MinHoldTime",
	EnemiesTacticsRepositionTest::Flags)
bool FEnemiesRepositionHoldTimeTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTacticsRepositionTest;
	FEnemyRepositionInput In = Holding();
	In.ArrivedTime = 9.0; // arrived 1 s ago, holds for 3 s
	In.StandPointDistance = 1300.f;
	TestEqual(TEXT("Out of band, just arrived: hold"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::None);
	In.bAssignmentChanged = true;
	TestEqual(TEXT("New role / sector, just arrived: hold"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::None);

	In.Now = 12.5;
	TestEqual(TEXT("Hold time over: the new assignment first"), EnemyReposition::Decide(In, Settings()),
		EEnemyRepositionReason::AssignmentChanged);
	In.bAssignmentChanged = false;
	TestEqual(TEXT("Hold time over: out of band"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::OutOfBand);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRepositionLostSightTest, "TypicalShooter.Enemies.Tactics.Reposition.LostSight",
	EnemiesTacticsRepositionTest::Flags)
bool FEnemiesRepositionLostSightTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTacticsRepositionTest;
	FEnemyRepositionInput In = Holding();
	In.bSeesTarget = false;
	In.LostSightSince = 9.5; // 0.5 s ago
	TestEqual(TEXT("Lost sight briefly: hold"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::None);
	In.LostSightSince = 8.0; // 2 s ago
	TestEqual(TEXT("Lost sight for long: move"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::LostSight);

	In.ArrivedTime = 9.0;
	TestEqual(TEXT("Lost sight for long but just arrived: hold"), EnemyReposition::Decide(In, Settings()),
		EEnemyRepositionReason::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRepositionUrgentTest, "TypicalShooter.Enemies.Tactics.Reposition.UrgentIgnoresHold",
	EnemiesTacticsRepositionTest::Flags)
bool FEnemiesRepositionUrgentTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTacticsRepositionTest;
	FEnemyRepositionInput In = Holding();
	In.ArrivedTime = 9.5; // just arrived
	In.StandPointDistance = 1300.f;
	In.bAssignmentChanged = true;

	In.bCoverFlanked = true;
	TestEqual(TEXT("Flanked"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::CoverFlanked);
	In.bWounded = true;
	TestEqual(TEXT("Wounded before flanked"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::Wounded);
	In.bCoverDestroyed = true;
	TestEqual(TEXT("Cover destroyed before wounded"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::CoverDestroyed);
	In.bStaggered = true;
	TestEqual(TEXT("Staggered first"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::Staggered);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRepositionUnderFireTest, "TypicalShooter.Enemies.Tactics.Reposition.UnderFire",
	EnemiesTacticsRepositionTest::Flags)
bool FEnemiesRepositionUnderFireTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTacticsRepositionTest;
	FEnemyRepositionInput In = Holding();
	In.ArrivedTime = 9.5; // just arrived
	In.bUnderFire = true;
	TestEqual(TEXT("Under fire: urgent, ignores the hold time"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::UnderFire);
	TestTrue(TEXT("Urgent"), EnemyReposition::IsUrgent(EEnemyRepositionReason::UnderFire));
	In.bWounded = true;
	TestEqual(TEXT("Wounded before under fire"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::Wounded);
	In.bWounded = false;
	In.bCoverFlanked = true;
	TestEqual(TEXT("Under fire before flanked"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::UnderFire);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRepositionProvisionalTest, "TypicalShooter.Enemies.Tactics.Reposition.Provisional",
	EnemiesTacticsRepositionTest::Flags)
bool FEnemiesRepositionProvisionalTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTacticsRepositionTest;
	FEnemyRepositionInput In = Holding();
	In.ArrivedTime = 9.5; // just arrived
	In.bProvisional = true;
	TestEqual(TEXT("Picked before a role: the role replaces it at once"), EnemyReposition::Decide(In, Settings()),
		EEnemyRepositionReason::AssignmentChanged);
	In.bStaggered = true;
	TestEqual(TEXT("Urgent reasons first"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::Staggered);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRepositionInCoverTest, "TypicalShooter.Enemies.Tactics.Reposition.InCoverKeepsHidden",
	EnemiesTacticsRepositionTest::Flags)
bool FEnemiesRepositionInCoverTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTacticsRepositionTest;
	FEnemyRepositionInput In = Holding();
	In.bSeesTarget = false;
	In.LostSightSince = 0.0;
	In.bInCover = true;
	TestEqual(TEXT("Hidden behind cover: not seeing the target is no reason"), EnemyReposition::Decide(In, Settings()),
		EEnemyRepositionReason::None);
	In.StandPointDistance = 1300.f;
	TestEqual(TEXT("Out of band still is"), EnemyReposition::Decide(In, Settings()), EEnemyRepositionReason::OutOfBand);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRepositionNamesTest, "TypicalShooter.Enemies.Tactics.Reposition.ReasonNames",
	EnemiesTacticsRepositionTest::Flags)
bool FEnemiesRepositionNamesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("None"), EnemyReposition::GetReasonName(EEnemyRepositionReason::None), FString(TEXT("None")));
	TestEqual(TEXT("Out of band"), EnemyReposition::GetReasonName(EEnemyRepositionReason::OutOfBand), FString(TEXT("OutOfBand")));
	TestEqual(TEXT("Cover destroyed"), EnemyReposition::GetReasonName(EEnemyRepositionReason::CoverDestroyed),
		FString(TEXT("CoverDestroyed")));
	return true;
}

#endif
