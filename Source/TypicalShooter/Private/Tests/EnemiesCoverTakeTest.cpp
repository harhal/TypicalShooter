// Tests for the controller taking cover (enemy tactics R4, R7, R9): by the class's CoverUse for its role - always, or
// under fire without a token; a destroyed cover sends it to another point.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/EnemiesCoverTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverTakeAlwaysTest, "TypicalShooter.Enemies.Cover.TakeAlways", ShootingTest::Flags)
bool FEnemiesCoverTakeAlwaysTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::Always);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(3.f);
	TestTrue(TEXT("Stands at a spot of the slab"), S.HoldsSlabSpot());
	// The lone enemy holds the token: it peeks over the half slab (R10).
	const EEnemyTacticalState State = S.Controller->GetTacticalState();
	TestTrue(TEXT("State: in cover or peeking"), State == EEnemyTacticalState::InCover || State == EEnemyTacticalState::Peeking);
	TestTrue(TEXT("Behind the slab, on the far side from the player"), S.Enemy->GetActorLocation().X < 80.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverTakeHighOnlyTest, "TypicalShooter.Enemies.Cover.TakeHighOnly", ShootingTest::Flags)
bool FEnemiesCoverTakeHighOnlyTest::RunTest(const FString& Parameters)
{
	for (const bool bLow : {true, false})
	{
		const ShootingTest::FWorldFixture F(true);
		const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::Always, bLow ? ELevelCoverKind::DestructibleHalf : ELevelCoverKind::DestructibleFull);
		S.Enemy->CoverUse.bHighOnly = true;
		S.Run(3.f);
		TestEqual(bLow ? TEXT("Not behind a low slab") : TEXT("Behind a high one"), S.HoldsSlabSpot(), !bLow);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverTakeUnderFireTest, "TypicalShooter.Enemies.Cover.TakeUnderFire", ShootingTest::Flags)
bool FEnemiesCoverTakeUnderFireTest::RunTest(const FString& Parameters)
{
	const EnemiesCoverTest::FNoTokens NoTokens;
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::UnderThreat);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(1.f);
	TestFalse(TEXT("Not threatened: no cover"), S.Registry()->GetReservation(S.Enemy).IsSet());

	EnemiesTest::Hit(S.Enemy, 10.f);
	S.Run(0.1f);
	TestEqual(TEXT("Reason: under fire"), S.Controller->GetLastRepositionReason(), EEnemyRepositionReason::UnderFire);
	TestTrue(TEXT("Goes to a spot of the slab"), S.HoldsSlabSpot());
	S.Run(3.f);
	TestEqual(TEXT("State: in cover"), S.Controller->GetTacticalState(), EEnemyTacticalState::InCover);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverTakeNeverTest, "TypicalShooter.Enemies.Cover.TakeNever", ShootingTest::Flags)
bool FEnemiesCoverTakeNeverTest::RunTest(const FString& Parameters)
{
	const EnemiesCoverTest::FNoTokens NoTokens;
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::Never);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(1.f);
	EnemiesTest::Hit(S.Enemy, 10.f);
	S.Run(1.f);
	TestNotEqual(TEXT("Never: fire is no reason"), S.Controller->GetLastRepositionReason(), EEnemyRepositionReason::UnderFire);
	TestFalse(TEXT("No cover"), S.Registry()->GetReservation(S.Enemy).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverTakeDestroyedTest, "TypicalShooter.Enemies.Cover.TakeDestroyed", ShootingTest::Flags)
bool FEnemiesCoverTakeDestroyedTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::Always);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(3.f);
	if (!TestTrue(TEXT("In cover first"), S.HoldsSlabSpot()))
	{
		return false;
	}
	S.BreakCover();
	S.Run(0.1f);
	TestEqual(TEXT("Reason: cover destroyed"), S.Controller->GetLastRepositionReason(), EEnemyRepositionReason::CoverDestroyed);
	TestFalse(TEXT("No reservation left (no other cover)"), S.Registry()->GetReservation(S.Enemy).IsSet());
	TestNotEqual(TEXT("Not in cover"), S.Controller->GetTacticalState(), EEnemyTacticalState::InCover);
	return true;
}

#endif
