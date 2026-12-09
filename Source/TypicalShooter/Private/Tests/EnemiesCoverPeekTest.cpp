// Tests for hiding and peeking (enemy tactics R10): in cover without a token an enemy is hidden (crouched behind a half
// cover, at its spot behind a full one) and holds fire; with the token it peeks (stands up / steps past the edge) and
// fires only then.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/EnemiesCoverTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverPeekHiddenTest, "TypicalShooter.Enemies.Cover.PeekHidden", ShootingTest::Flags)
bool FEnemiesCoverPeekHiddenTest::RunTest(const FString& Parameters)
{
	const EnemiesCoverTest::FNoTokens NoTokens;
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::Always);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(3.f);
	TestEqual(TEXT("Hidden: state in cover"), S.Controller->GetTacticalState(), EEnemyTacticalState::InCover);
	TestTrue(TEXT("Crouched behind the half slab"), S.Enemy->bIsCrouched);
	TestFalse(TEXT("Holds fire"), S.Enemy->IsFiring());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverPeekHalfTest, "TypicalShooter.Enemies.Cover.PeekHalf", ShootingTest::Flags)
bool FEnemiesCoverPeekHalfTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::Always);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(3.f);
	TestTrue(TEXT("At its cover spot"), S.HoldsSlabSpot());
	TestEqual(TEXT("With the token: peeking"), S.Controller->GetTacticalState(), EEnemyTacticalState::Peeking);
	TestFalse(TEXT("Stands up to shoot"), S.Enemy->bIsCrouched);
	TestTrue(TEXT("Fires"), S.Enemy->IsFiring());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverPeekFullTest, "TypicalShooter.Enemies.Cover.PeekFull", ShootingTest::Flags)
bool FEnemiesCoverPeekFullTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::Always, ELevelCoverKind::DestructibleFull);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(4.f);
	TestTrue(TEXT("Holds a spot of the slab"), S.HoldsSlabSpot());
	TestEqual(TEXT("With the token: peeking"), S.Controller->GetTacticalState(), EEnemyTacticalState::Peeking);
	const double Side = FMath::Abs(S.Enemy->GetActorLocation().Y);
	TestTrue(FString::Printf(TEXT("Stepped past the edge of the slab (%.0f)"), Side), Side > 140.0);
	TestFalse(TEXT("Does not crouch behind a full cover"), S.Enemy->bIsCrouched);
	TestTrue(TEXT("Fires"), S.Enemy->IsFiring());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverPeekFullHiddenTest, "TypicalShooter.Enemies.Cover.PeekFullHidden", ShootingTest::Flags)
bool FEnemiesCoverPeekFullHiddenTest::RunTest(const FString& Parameters)
{
	const EnemiesCoverTest::FNoTokens NoTokens;
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::Always, ELevelCoverKind::DestructibleFull);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(4.f);
	TestEqual(TEXT("Hidden"), S.Controller->GetTacticalState(), EEnemyTacticalState::InCover);
	const double Side = FMath::Abs(S.Enemy->GetActorLocation().Y);
	TestTrue(FString::Printf(TEXT("Behind the slab (%.0f)"), Side), Side < 110.0);
	TestFalse(TEXT("Holds fire"), S.Enemy->IsFiring());
	return true;
}

#endif
