// Tests for the imp drone (enemy tactics R15, R25): the mode rules (stealth -> active when close or hurt, active -> dash
// with the token in reach, never back), the type's defaults (roles, no retreat, no gun, the tank core), stealth turning
// active, the death fuse and its radial explosion hurting the player and other enemies, and a core hit detonating at once.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CapsuleComponent.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/Types/ImpDroneMode.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesKamikazeTest
{
	struct FScene
	{
		AEnemyImpDrone* Drone = nullptr;
		ACharacter* Target = nullptr;
		USimpleDamageReceiverComponent* Receiver = nullptr;

		explicit FScene(const ShootingTest::FWorldFixture& F, const float TargetDistance = 200.f)
		{
			EnemiesTest::SpawnFloor(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Drone = F.World->SpawnActor<ATestEnemyImpDrone>(FVector(0.f, 0.f, 60.f), FRotator::ZeroRotator, Params);
			Target = F.World->SpawnActor<ACharacter>(FVector(TargetDistance, 0.f, 100.f), FRotator::ZeroRotator, Params);
			Receiver = NewObject<USimpleDamageReceiverComponent>(Target);
			Receiver->MaxDurability = 100.f;
			Receiver->RegisterComponent();
			F.Tick(0.3f); // both stand on the floor
		}

		float TargetLost() const { return Receiver->MaxDurability - Receiver->GetDurability(); }

		void Kill() const { EnemiesTest::Hit(Drone, Drone->GetHealth()->GetMaxHealth() * 2.f); }
	};

	ImpDroneModes::FInput Input(const EImpDroneMode Mode, const float Distance, const bool bDamaged = false, const bool bMayAttack = false)
	{
		ImpDroneModes::FInput In;
		In.Mode = Mode;
		In.DistanceToTarget = Distance;
		In.bDamaged = bDamaged;
		In.bMayAttack = bMayAttack;
		In.ActivateDistance = 800.f;
		In.DashDistance = 500.f;
		return In;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeModesTest, "TypicalShooter.Enemies.Types.Kamikaze.Modes", ShootingTest::Flags)
bool FEnemiesTypesKamikazeModesTest::RunTest(const FString& Parameters)
{
	using EnemiesTypesKamikazeTest::Input;
	using ImpDroneModes::Next;
	constexpr EImpDroneMode Stealth = EImpDroneMode::Stealth;
	constexpr EImpDroneMode Active = EImpDroneMode::Active;
	TestEqual(TEXT("Far and unhurt: stays stealthy"), Next(Input(Stealth, 1500.f)), Stealth);
	TestEqual(TEXT("Stealthy even with leave to attack"), Next(Input(Stealth, 1500.f, false, true)), Stealth);
	TestEqual(TEXT("Close: takes off"), Next(Input(Stealth, 700.f)), Active);
	TestEqual(TEXT("Hurt: takes off"), Next(Input(Stealth, 1500.f, true)), Active);
	TestEqual(TEXT("No token: keeps flying"), Next(Input(Active, 300.f)), Active);
	TestEqual(TEXT("Token but too far: keeps flying"), Next(Input(Active, 700.f, false, true)), Active);
	TestEqual(TEXT("Token in dash reach: dashes"), Next(Input(Active, 400.f, false, true)), EImpDroneMode::Dash);
	TestEqual(TEXT("Never back to stealth"), Next(Input(Active, 5000.f)), Active);
	TestEqual(TEXT("A dash goes on"), Next(Input(EImpDroneMode::Dash, 5000.f)), EImpDroneMode::Dash);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeDefaultsTest, "TypicalShooter.Enemies.Types.Kamikaze.Defaults", ShootingTest::Flags)
bool FEnemiesTypesKamikazeDefaultsTest::RunTest(const FString& Parameters)
{
	const AEnemyImpDrone* Drone = GetDefault<ATestEnemyImpDrone>();
	const AEnemyCharacter* Shooter = GetDefault<ATestEnemy>();
	TestTrue(TEXT("Pressure / Flank only"), Drone->AllowedRoles.Num() == 2 && Drone->AllowedRoles.Contains(EEnemyRole::Pressure)
		&& Drone->AllowedRoles.Contains(EEnemyRole::Flank));
	TestFalse(TEXT("Never retreats"), Drone->bCanRetreat);
	TestTrue(TEXT("No gun"), Drone->AttackAbility == nullptr);
	TestTrue(TEXT("Small"), Drone->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()
		< 0.5f * Shooter->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight());
	TestTrue(TEXT("Sneaks: slower than the shooter on the ground"),
		Drone->GetCharacterMovement()->MaxWalkSpeed < Shooter->GetCharacterMovement()->MaxWalkSpeed);
	const UEnemyWeakSpotComponent* Tank = Drone->GetTankWeakSpot();
	TestTrue(TEXT("Its tank is a core weak spot"), Tank && Tank->Kind == EEnemyWeakSpotKind::Core);
	TestTrue(TEXT("The tank lies within the capsule (a capsule hit finds it)"), Tank
		&& Tank->GetRelativeLocation().Size() + Tank->GetUnscaledSphereRadius() <= Drone->GetCapsuleComponent()->GetUnscaledCapsuleRadius() + 1.f);
	TestNotNull(TEXT("A telegraph"), Drone->GetTelegraph());
	TestEqual(TEXT("Starts stealthy"), Drone->GetMode(), EImpDroneMode::Stealth);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeActivatesTest, "TypicalShooter.Enemies.Types.Kamikaze.StealthActivates", ShootingTest::Flags)
bool FEnemiesTypesKamikazeActivatesTest::RunTest(const FString& Parameters)
{
	{
		const ShootingTest::FWorldFixture F(true);
		const EnemiesTypesKamikazeTest::FScene S(F, 2000.f);
		S.Drone->UpdateAttack(S.Target, true);
		TestEqual(TEXT("Far: stealthy, even with leave"), S.Drone->GetMode(), EImpDroneMode::Stealth);
		TestFalse(TEXT("Stealthy: no attack"), S.Drone->CanAttack(S.Target));
		S.Target->SetActorLocation(FVector(S.Drone->ActivateDistance - 100.f, 0.f, 100.f));
		S.Drone->UpdateAttack(S.Target, false);
		TestEqual(TEXT("Close: active"), S.Drone->GetMode(), EImpDroneMode::Active);
	}
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesKamikazeTest::FScene S(F, 2000.f);
	EnemiesTest::Hit(S.Drone, 1.f);
	S.Drone->UpdateAttack(S.Target, false);
	TestEqual(TEXT("Hurt: active"), S.Drone->GetMode(), EImpDroneMode::Active);
	S.Target->SetActorLocation(FVector(5000.f, 0.f, 100.f));
	S.Drone->UpdateAttack(S.Target, false);
	TestEqual(TEXT("Stays active"), S.Drone->GetMode(), EImpDroneMode::Active);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeDeathFuseTest, "TypicalShooter.Enemies.Types.Kamikaze.DeathFuse", ShootingTest::Flags)
bool FEnemiesTypesKamikazeDeathFuseTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesKamikazeTest::FScene S(F);
	AEnemyCharacter* Ally = EnemiesTest::SpawnEnemy(F, FVector(0.f, 150.f, 0.f));
	AEnemyCharacter* FarAlly = EnemiesTest::SpawnEnemy(F, FVector(0.f, 2000.f, 0.f));
	F.Tick(0.2f);
	S.Kill();
	TestTrue(TEXT("Dead"), S.Drone->IsDead());
	TestTrue(TEXT("The fuse burns, every client sees it"), S.Drone->GetTelegraph()->GetKind() == EEnemyTelegraphKind::Fuse);
	TestEqual(TEXT("Not yet"), S.TargetLost(), 0.f, 0.01f);
	F.Tick(S.Drone->DeathFuseTime * 0.5f);
	TestEqual(TEXT("Still not: time to run"), S.TargetLost(), 0.f, 0.01f);
	F.Tick(S.Drone->DeathFuseTime * 0.5f + 0.1f);
	TestTrue(TEXT("The player in the radius is hurt"), S.TargetLost() > 0.f);
	TestTrue(TEXT("So is an enemy in the radius"), Ally->GetHealth()->GetHealth() < Ally->GetHealth()->GetMaxHealth());
	TestEqual(TEXT("Not one outside it"), FarAlly->GetHealth()->GetHealth(), FarAlly->GetHealth()->GetMaxHealth());
	const float Lost = S.TargetLost();
	// Weak: the world's tick may collect the destroyed drone.
	const TWeakObjectPtr<AActor> Drone = S.Drone;
	F.Tick(1.f);
	TestEqual(TEXT("One explosion"), S.TargetLost(), Lost, 0.01f);
	TestFalse(TEXT("The drone is gone"), Drone.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeCoreTest, "TypicalShooter.Enemies.Types.Kamikaze.CoreDetonates", ShootingTest::Flags)
bool FEnemiesTypesKamikazeCoreTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesKamikazeTest::FScene S(F);
	UEnemyWeakSpotComponent* Tank = S.Drone->GetTankWeakSpot();
	Tank->NotifyHit(Tank->GetComponentLocation());
	TestTrue(TEXT("Dead at once"), S.Drone->IsDead());
	TestTrue(TEXT("Exploded with no fuse"), S.TargetLost() > 0.f);
	const float Lost = S.TargetLost();
	F.Tick(S.Drone->DeathFuseTime + 0.5f);
	TestEqual(TEXT("No second explosion after death"), S.TargetLost(), Lost, 0.01f);
	return true;
}

#endif
