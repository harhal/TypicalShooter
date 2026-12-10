// Tests for a flanked cover (enemy tactics R11): a hidden enemy the target sees for FlankedTime leaves for another spot.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/EnemiesCoverTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverFlankedTest, "TypicalShooter.Enemies.Cover.Flanked", ShootingTest::Flags)
bool FEnemiesCoverFlankedTest::RunTest(const FString& Parameters)
{
	const EnemiesCoverTest::FNoTokens NoTokens; // stays hidden
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::Always);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(3.f);
	if (!TestTrue(TEXT("Hidden behind the slab"), S.HoldsSlabSpot() && S.Enemy->GetActorLocation().X < 80.0))
	{
		return false;
	}

	// The player walks around to the enemy's side of the slab: it sees the hidden enemy.
	S.Player->SetActorLocation(FVector(-500.f, 0.f, 100.f));
	const float FlankedTime = GetDefault<UEnemyCoordinationSettings>()->Threat.FlankedTime;
	S.Run(FlankedTime * 0.5f);
	TestNotEqual(TEXT("Not at once"), S.Controller->GetLastRepositionReason(), EEnemyRepositionReason::CoverFlanked);
	bool bFlanked = false;
	for (int32 Step = 0; Step < 60 && !bFlanked; ++Step)
	{
		S.Run(1.f / 60.f);
		bFlanked = S.Controller->GetLastRepositionReason() == EEnemyRepositionReason::CoverFlanked;
	}
	TestTrue(TEXT("Reason: cover flanked"), bFlanked);
	TestTrue(TEXT("Takes a spot on the other side"), S.HoldsSlabSpot() && S.Controller->GetStandPoint().X > 100.0);
	return true;
}

#endif
