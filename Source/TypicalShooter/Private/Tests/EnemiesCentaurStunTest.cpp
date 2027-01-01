// Tests of the centaur's stun as authored (BossCentaur R17): the bucket falls, it neither turns nor walks, new damage makes the stun
// no longer, then it goes on.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Shooting/HealthComponent.h"
#include "Tests/CentaurTestActors.h"
#include "Push/PushableComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurStunTest, "TypicalShooter.Enemies.Centaur.Stun.StandsOpenThenGoesOn", ShootingTest::Flags)
bool FEnemiesCentaurStunTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, true);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	// Behind it: awake it would turn round.
	CentaurTest::SpawnPlayer(F, FVector(-1500.0, 10.0, 0.0));
	F.Tick(0.2f);
	TestTrue(TEXT("A stun lasts long enough to get to the tanks"), Boss->GetPushable()->Settings.StunDuration > 2.f);
	TestTrue(TEXT("Stunned"), Boss->GetPushable()->StunAtOnce() && Boss->IsStaggered());
	TestEqual(TEXT("The bucket is on the floor"), Boss->GetBucketPosition(), EEnemyCentaurBucket::Floor);
	const FTransform Stood = Boss->GetActorTransform();

	F.Tick(Boss->GetPushable()->Settings.StunDuration * 0.5f);
	TestFalse(TEXT("No second stun meanwhile"), Boss->GetPushable()->StunAtOnce());
	EnemiesTest::Hit(Boss, Boss->GetHealth()->GetMaxHealth() * 0.3f);
	F.Tick(Boss->GetPushable()->Settings.StunDuration * 0.4f);
	TestTrue(TEXT("Still stunned"), Boss->IsStaggered() && Boss->GetBucketPosition() == EEnemyCentaurBucket::Floor);
	TestTrue(TEXT("It neither turned nor walked"), Boss->GetActorTransform().Equals(Stood, 1.0));

	F.Tick(Boss->GetPushable()->Settings.StunDuration * 0.2f);
	TestTrue(TEXT("Over in time, whatever damage it took"), !Boss->IsStaggered() && Boss->GetBucketPosition() == EEnemyCentaurBucket::Guard);
	F.Tick(1.f);
	TestFalse(TEXT("It turns to the player again"), Boss->GetActorRotation().Equals(Stood.Rotator(), 5.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurStunToldTest, "TypicalShooter.Enemies.Centaur.Stun.ToldToWhoJoinsLater", ShootingTest::Flags)
bool FEnemiesCentaurStunToldTest::RunTest(const FString& Parameters)
{
	using FTold = ACentaurTestBoss::FTold;
	const ShootingTest::FWorldFixture F(true);
	const auto Spawn = [&F](const bool bStunnedBefore)
	{
		ACentaurTestBoss* Boss = F.World->SpawnActorDeferred<ACentaurTestBoss>(ACentaurTestBoss::StaticClass(), FTransform::Identity);
		if (bStunnedBefore)
		{
			// On a client that joins during the stun its tag comes before BeginPlay.
			Boss->GetAbilitySystemComponent()->AddLooseGameplayTag(EnemyTags::State_Staggered);
		}
		Boss->FinishSpawning(FTransform::Identity);
		return Boss;
	};
	const ACentaurTestBoss* Late = Spawn(true);
	TestTrue(TEXT("Stunned before it appeared: told at once"), Late->Told == TArray<FTold>({{true, true}}));

	const ACentaurTestBoss* Seen = Spawn(false);
	TestEqual(TEXT("Not stunned: nothing to tell"), Seen->Told.Num(), 0);
	Seen->GetAbilitySystemComponent()->AddLooseGameplayTag(EnemyTags::State_Staggered);
	Seen->GetAbilitySystemComponent()->RemoveLooseGameplayTag(EnemyTags::State_Staggered);
	TestTrue(TEXT("Stunned and over before the eyes"), Seen->Told == TArray<FTold>({{true, false}, {false, false}}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurStunDeadTest, "TypicalShooter.Enemies.Centaur.Stun.NotTheDead", ShootingTest::Flags)
bool FEnemiesCentaurStunDeadTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	F.Tick(0.2f);
	Boss->GetPushable()->StunAtOnce();
	EnemiesTest::Hit(Boss, Boss->GetHealth()->GetMaxHealth() * 2.f);
	TestTrue(TEXT("Killed while stunned"), Boss->IsDead());
	F.Tick(Boss->GetPushable()->Settings.StunDuration + 0.5f);
	TestEqual(TEXT("The dead do not take the bucket up"), Boss->GetBucketPosition(), EEnemyCentaurBucket::Floor);
	TestFalse(TEXT("... and are not stunned"), Boss->GetPushable()->StunAtOnce());
	return true;
}

#endif
