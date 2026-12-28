// Tests of what the centaur does by itself, by its own behaviour tree (BossCentaur R2, R7).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurComesAndSlamsTest, "TypicalShooter.Enemies.Centaur.Behavior.ComesAndSlams", ShootingTest::Flags)
bool FEnemiesCentaurComesAndSlamsTest::RunTest(const FString& Parameters)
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
	bool bSlammed = false;
	bool bGuardedOnTheWay = true;
	for (float Time = 0.f; Time < 10.f && Receiver->GetDurability() >= Receiver->MaxDurability; Time += 0.1f)
	{
		const bool bSlams = Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Slam);
		bGuardedOnTheWay &= bSlams || bSlammed || Boss->GetBucketPosition() == EEnemyCentaurBucket::Guard;
		bSlammed |= bSlams;
		F.Tick(0.1f);
	}
	TestTrue(TEXT("It walked up with the bucket on guard"), bGuardedOnTheWay);
	TestTrue(TEXT("It slammed"), bSlammed);
	TestTrue(TEXT("The player who stood there is hurt"), Receiver->GetDurability() < Receiver->MaxDurability);
	return true;
}

#endif
