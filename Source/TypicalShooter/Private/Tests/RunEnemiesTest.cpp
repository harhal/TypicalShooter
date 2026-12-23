// Tests for enemy levels (bare world): health, damage and behaviour grow with the level along the Enemy Level curves
// (Run R8-R10).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Enemies/EnemyLevelSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace RunEnemiesTest
{
	AEnemyCharacter* SpawnAtLevel(const ShootingTest::FWorldFixture& F, const FVector& Location, const int32 Level, const bool bWithSpread = false)
	{
		const FTransform Transform(Location + FVector(0.f, 0.f, 100.f));
		AEnemyCharacter* Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(ATestEnemy::StaticClass(), Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Level > 0)
		{
			Enemy->SetEnemyLevel(Level);
		}
		if (bWithSpread)
		{
			Enemy->AttackStats.Add({EAttackAttribute::SpreadPerShot, 2.f});
			Enemy->AttackStats.Add({EAttackAttribute::SpreadMax, 6.f});
		}
		Enemy->FinishSpawning(Transform);
		return Enemy;
	}

	float Stat(const AEnemyCharacter* Enemy, const EAttackAttribute Attribute)
	{
		return Enemy->GetAbilitySystemComponent()->GetNumericAttribute(UAttackAttributeSet::GetAttribute(EAttackSlot::Primary, Attribute));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEnemiesHealthDamageTest, "TypicalShooter.Run.Enemies.HealthDamageScale", ShootingTest::Flags)
bool FRunEnemiesHealthDamageTest::RunTest(const FString& Parameters)
{
	using namespace RunEnemiesTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const UEnemyLevelSettings* Settings = GetDefault<UEnemyLevelSettings>();
	TestEqual(TEXT("Health x1 at level 1"), Settings->GetHealthMultiplier(1), 1.f);
	TestEqual(TEXT("Damage x1 at level 1"), Settings->GetDamageMultiplier(1), 1.f);
	TestTrue(TEXT("Health grows by level 50"), Settings->GetHealthMultiplier(50) > 1.f);
	TestTrue(TEXT("Damage grows by level 50"), Settings->GetDamageMultiplier(50) > 1.f);
	TestEqual(TEXT("Level is clamped to 100"), Settings->GetHealthMultiplier(500), Settings->GetHealthMultiplier(100));

	const AEnemyCharacter* Default = SpawnAtLevel(F, FVector::ZeroVector, 0);
	const AEnemyCharacter* Strong = SpawnAtLevel(F, FVector(500.f, 0.f, 0.f), 50);
	TestEqual(TEXT("Level 1 without a level set"), Default->GetEnemyLevel(), 1);
	TestEqual(TEXT("Level set before BeginPlay"), Strong->GetEnemyLevel(), 50);

	const float BaseHealth = Default->GetHealth()->GetMaxHealth();
	TestEqual(TEXT("Max health scaled"), Strong->GetHealth()->GetMaxHealth(), BaseHealth * Settings->GetHealthMultiplier(50), 0.01f);
	TestEqual(TEXT("Starts at full (scaled) health"), Strong->GetHealth()->GetHealth(), Strong->GetHealth()->GetMaxHealth(), 0.01f);
	TestEqual(TEXT("Damage scaled"), Stat(Strong, EAttackAttribute::DamagePhysical),
		Stat(Default, EAttackAttribute::DamagePhysical) * Settings->GetDamageMultiplier(50), 0.01f);
	TestEqual(TEXT("Non-damage stats unchanged"), Stat(Strong, EAttackAttribute::ProjectileSpeed), Stat(Default, EAttackAttribute::ProjectileSpeed));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEnemiesAttackMultiplierTest, "TypicalShooter.Run.Enemies.AttackMultiplier", ShootingTest::Flags)
bool FRunEnemiesAttackMultiplierTest::RunTest(const FString& Parameters)
{
	using namespace RunEnemiesTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const UEnemyLevelSettings* Settings = GetDefault<UEnemyLevelSettings>();
	const AEnemyCharacter* Base = SpawnAtLevel(F, FVector::ZeroVector, 1);
	const AEnemyCharacter* Strong = SpawnAtLevel(F, FVector(500.f, 0.f, 0.f), 50);
	for (const FAttackStatBonus& BaseStat : Base->AttackStats)
	{
		TestEqual(*FString::Printf(TEXT("%s of a spawned enemy = base x multiplier"), *UEnum::GetValueAsString(BaseStat.Attribute)),
			Stat(Strong, BaseStat.Attribute), Stat(Base, BaseStat.Attribute) * Settings->GetAttackMultiplier(BaseStat.Attribute, 50), 0.01f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEnemiesBehaviorTest, "TypicalShooter.Run.Enemies.BehaviorScale", ShootingTest::Flags)
bool FRunEnemiesBehaviorTest::RunTest(const FString& Parameters)
{
	using namespace RunEnemiesTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const UEnemyLevelSettings* Settings = GetDefault<UEnemyLevelSettings>();
	TestEqual(TEXT("Spread x1 at level 1"), Settings->GetSpreadMultiplier(1), 1.f);
	TestEqual(TEXT("Burst interval x1 at level 1"), Settings->GetBurstIntervalMultiplier(1), 1.f);
	TestEqual(TEXT("Move speed x1 at level 1"), Settings->GetMoveSpeedMultiplier(1), 1.f);
	TestTrue(TEXT("More accurate by level 50"), Settings->GetSpreadMultiplier(50) < 1.f);
	TestTrue(TEXT("Bursts more often by level 50"), Settings->GetBurstIntervalMultiplier(50) < 1.f);
	TestTrue(TEXT("Faster by level 50"), Settings->GetMoveSpeedMultiplier(50) > 1.f);

	const AEnemyCharacter* Base = SpawnAtLevel(F, FVector::ZeroVector, 1, true);
	const AEnemyCharacter* Strong = SpawnAtLevel(F, FVector(500.f, 0.f, 0.f), 50, true);
	for (const EAttackAttribute Spread : {EAttackAttribute::SpreadPerShot, EAttackAttribute::SpreadMax})
	{
		TestEqual(TEXT("Spread scaled"), Stat(Strong, Spread), Stat(Base, Spread) * Settings->GetSpreadMultiplier(50), 0.001f);
	}
	TestEqual(TEXT("Burst interval scaled"), Stat(Strong, EAttackAttribute::BurstInterval),
		Stat(Base, EAttackAttribute::BurstInterval) * Settings->GetBurstIntervalMultiplier(50), 0.001f);
	TestEqual(TEXT("Shot interval inside a burst unchanged"), Stat(Strong, EAttackAttribute::ShotInterval), Stat(Base, EAttackAttribute::ShotInterval));
	TestEqual(TEXT("Move speed scaled"), Strong->GetCharacterMovement()->MaxWalkSpeed,
		Base->GetCharacterMovement()->MaxWalkSpeed * Settings->GetMoveSpeedMultiplier(50), 0.01f);
	return true;
}

#endif
