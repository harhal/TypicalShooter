// Tests of what the centaur does by itself, by its own behaviour tree (BossCentaur R2, R7-R9).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurUsesEveryAttackTest, "TypicalShooter.Enemies.Centaur.Behavior.UsesEveryAttack", ShootingTest::Flags)
bool FEnemiesCentaurUsesEveryAttackTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, true);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	ACharacter* Player = CentaurTest::SpawnPlayer(F, FVector(900.0, 0.0, 0.0));
	USimpleDamageReceiverComponent* Receiver = NewObject<USimpleDamageReceiverComponent>(Player);
	Receiver->MaxDurability = 1000.f;
	Receiver->RegisterComponent();
	bool bRammed = false;
	bool bFired = false;
	bool bSlammed = false;
	bool bGuardedBetween = true;
	for (float Time = 0.f; Time < 60.f && !(bRammed && bFired && bSlammed); Time += 0.1f)
	{
		const bool bRams = Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Ram);
		const bool bFires = Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Rockets);
		const bool bSlams = Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Slam);
		bGuardedBetween &= bFires || bSlams || Boss->IsStaggered() || Boss->GetBucketPosition() == EEnemyCentaurBucket::Guard;
		bRammed |= bRams;
		bFired |= bFires;
		bSlammed |= bSlams;
		F.Tick(0.1f);
	}
	TestTrue(TEXT("It rammed the far player"), bRammed);
	TestTrue(TEXT("It fired rockets"), bFired);
	TestTrue(TEXT("It walked up and slammed"), bSlammed);
	TestTrue(TEXT("Otherwise the bucket is on guard"), bGuardedBetween);
	F.Tick(3.f);
	TestTrue(TEXT("The player who stood there is hurt"), Receiver->GetDurability() < Receiver->MaxDurability);
	return true;
}

#endif
