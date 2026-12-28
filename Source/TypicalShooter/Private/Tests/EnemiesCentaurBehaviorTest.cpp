// Tests of what the centaur does by itself, by its own behaviour tree (BossCentaur R2, R7, R8).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurFiresAndSlamsTest, "TypicalShooter.Enemies.Centaur.Behavior.FiresThenComesAndSlams", ShootingTest::Flags)
bool FEnemiesCentaurFiresAndSlamsTest::RunTest(const FString& Parameters)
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
	bool bFired = false;
	bool bSlammed = false;
	bool bGuardedBetween = true;
	for (float Time = 0.f; Time < 20.f && !(bFired && bSlammed); Time += 0.1f)
	{
		const bool bFires = Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Rockets);
		const bool bSlams = Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Slam);
		bGuardedBetween &= bFires || bSlams || Boss->GetBucketPosition() == EEnemyCentaurBucket::Guard;
		bFired |= bFires;
		bSlammed |= bSlams;
		F.Tick(0.1f);
	}
	TestTrue(TEXT("It fired rockets at the far player"), bFired);
	TestTrue(TEXT("It walked up and slammed"), bSlammed);
	TestTrue(TEXT("Between them the bucket is on guard"), bGuardedBetween);
	F.Tick(3.f);
	TestTrue(TEXT("The player who stood there is hurt"), Receiver->GetDurability() < Receiver->MaxDurability);
	return true;
}

#endif
