// Tests of a loose NeoPlasma core as authored (NeoPlasma R3, R4, R4a): it rolls and lies, a shot sets it off, cores near each other go
// one after another, a pool of plasma burns for a while and sets off no core.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/HealthComponent.h"
#include "Tests/NeoPlasmaTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaCoreRollsTest, "TypicalShooter.NeoPlasma.Core.RollsAndLies", ShootingTest::Flags)
bool FNeoPlasmaCoreRollsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const TWeakObjectPtr<ANeoPlasmaCore> Core = NeoPlasmaTest::Drop(F, FVector::ZeroVector, FVector(300.0, 0.0, 0.0));
	if (!TestTrue(TEXT("A core"), Core.IsValid()))
	{
		return false;
	}
	F.Tick(1.f);
	TestTrue(FString::Printf(TEXT("It rolled off (%.0f cm)"), Core->GetActorLocation().X), Core->GetActorLocation().X > 80.0);
	TestFalse(TEXT("It turned over"), Core->GetActorQuat().Equals(FQuat::Identity, 0.1));
	F.Tick(15.f);
	const FVector Lies = Core.IsValid() ? Core->GetActorLocation() : FVector::ZeroVector;
	F.Tick(2.f);
	TestTrue(TEXT("It comes to rest and stays"), Core.IsValid() && Core->GetActorLocation().Equals(Lies, 5.0) && Lies.Z > 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaCoreShotTest, "TypicalShooter.NeoPlasma.Core.ShotSetsItOff", ShootingTest::Flags)
bool FNeoPlasmaCoreShotTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const TWeakObjectPtr<ANeoPlasmaCore> Core = NeoPlasmaTest::Drop(F, FVector::ZeroVector);
	const USimpleDamageReceiverComponent* Victim = NeoPlasmaTest::SpawnVictim(F, FVector(120.0, 0.0, 0.0));
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, FVector(-120.0, 0.0, 0.0));
	F.Tick(0.2f);
	if (!TestTrue(TEXT("A core"), Core.IsValid()))
	{
		return false;
	}
	const float Health = Enemy->GetHealth()->GetHealth();
	NeoPlasmaTest::Shoot(*Core);
	TestTrue(TEXT("Who stood near is hurt"), NeoPlasmaTest::Lost(*Victim) > 0.f);
	TestTrue(TEXT("... an enemy too"), Enemy->GetHealth()->GetHealth() < Health);
	F.Tick(0.05f);
	TestFalse(TEXT("The core is gone"), Core.IsValid());

	// The level of whoever had it.
	const ShootingTest::FWorldFixture Strong(true);
	EnemiesTest::SpawnFloor(Strong);
	const ANeoPlasmaCore* Double = NeoPlasmaTest::Drop(Strong, FVector::ZeroVector, FVector::ZeroVector, 2.f);
	const USimpleDamageReceiverComponent* Other = NeoPlasmaTest::SpawnVictim(Strong, FVector(120.0, 0.0, 0.0));
	Strong.Tick(0.2f);
	NeoPlasmaTest::Shoot(*Double);
	TestEqual(TEXT("Twice the scale, twice the blast"), NeoPlasmaTest::Lost(*Other), 2.f * NeoPlasmaTest::Lost(*Victim), 2.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaCoreChainTest, "TypicalShooter.NeoPlasma.Core.SetOffEachOther", ShootingTest::Flags)
bool FNeoPlasmaCoreChainTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const TWeakObjectPtr<ANeoPlasmaCore> First = NeoPlasmaTest::Drop(F, FVector::ZeroVector);
	if (!TestTrue(TEXT("A core"), First.IsValid()))
	{
		return false;
	}
	const float Reach = First->Blast.Radius;
	const TWeakObjectPtr<ANeoPlasmaCore> Second = NeoPlasmaTest::Drop(F, FVector(0.7 * Reach, 0.0, 0.0));
	const TWeakObjectPtr<ANeoPlasmaCore> Third = NeoPlasmaTest::Drop(F, FVector(1.4 * Reach, 0.0, 0.0));
	const TWeakObjectPtr<ANeoPlasmaCore> Far = NeoPlasmaTest::Drop(F, FVector(4.0 * Reach, 0.0, 0.0));
	F.Tick(0.2f);
	NeoPlasmaTest::Shoot(*First);
	F.Tick(0.5f * NeoPlasmaTest::LoadCoreClass().GetDefaultObject()->ChainDelay);
	TestTrue(TEXT("The next one goes a moment later"), Second.IsValid());
	F.Tick(3.f * NeoPlasmaTest::LoadCoreClass().GetDefaultObject()->ChainDelay + 0.1f);
	TestFalse(TEXT("The second went off"), Second.IsValid());
	TestFalse(TEXT("... and set off the third"), Third.IsValid());
	TestTrue(TEXT("The far one lies"), Far.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaPoolTest, "TypicalShooter.NeoPlasma.Core.LeavesAPool", ShootingTest::Flags)
bool FNeoPlasmaPoolTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const ANeoPlasmaCore* Core = NeoPlasmaTest::Drop(F, FVector::ZeroVector);
	F.Tick(0.2f);
	if (!TestNotNull(TEXT("A core"), Core))
	{
		return false;
	}
	NeoPlasmaTest::Shoot(*Core);
	const TArray<AEnemyPlasmaPool*> Pools = NeoPlasmaTest::FindAll<AEnemyPlasmaPool>(F);
	if (!TestEqual(TEXT("One pool"), Pools.Num(), 1))
	{
		return false;
	}
	const TWeakObjectPtr<AEnemyPlasmaPool> Pool = Pools[0];
	const float Time = Pool->PoolTime;
	TestTrue(TEXT("On the floor"), FMath::Abs(Pool->GetActorLocation().Z) < 1.0);
	// All of them come in after the blast.
	const USimpleDamageReceiverComponent* Inside = NeoPlasmaTest::SpawnVictim(F, FVector(0.4 * Pool->PoolRadius, 0.0, 0.0));
	const USimpleDamageReceiverComponent* Outside = NeoPlasmaTest::SpawnVictim(F, FVector(1.5 * Pool->PoolRadius, 0.0, 0.0));
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, FVector(-0.4 * Pool->PoolRadius, 0.0, 0.0));
	const TWeakObjectPtr<ANeoPlasmaCore> Lying = NeoPlasmaTest::Drop(F, FVector(0.0, 0.4 * Pool->PoolRadius, 0.0));
	F.Tick(0.05f);
	const float Health = Enemy->GetHealth()->GetHealth();
	F.Tick(0.5f * Time);
	TestTrue(TEXT("It burns who stands in it"), NeoPlasmaTest::Lost(*Inside) > 0.f);
	TestTrue(TEXT("... enemies too"), Enemy->GetHealth()->GetHealth() < Health);
	TestEqual(TEXT("... nobody outside"), NeoPlasmaTest::Lost(*Outside), 0.f);
	TestTrue(TEXT("A core lying in it does not go off"), Lying.IsValid());
	F.Tick(0.6f * Time);
	TestFalse(TEXT("It goes out"), Pool.IsValid());
	return true;
}

#endif
