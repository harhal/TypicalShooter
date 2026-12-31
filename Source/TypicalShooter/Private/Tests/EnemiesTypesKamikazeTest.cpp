// Tests for the imp drone (enemy tactics R15, R25): the type's defaults (roles, no retreat, no gun, the tank core), stealth turning
// active when close or hurt and never back, killed it leaves its core whole (NeoPlasma R9), a core hit or its own dash sets it off, hurting the player and other enemies.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CapsuleComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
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
#include "Tests/NeoPlasmaTestFixture.h"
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

		/** What its tree does while it sneaks. */
		bool TakeOff() const { return Drone->GetAbilities()->Use(EnemyTags::Ability_TakeOff, Target); }

		float TargetLost() const { return Receiver->MaxDurability - Receiver->GetDurability(); }

		void Kill() const { EnemiesTest::Hit(Drone, Drone->GetHealth()->GetMaxHealth() * 2.f); }
	};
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
		TestFalse(TEXT("Far: cannot take off"), S.TakeOff());
		TestEqual(TEXT("... stays stealthy"), S.Drone->GetMode(), EImpDroneMode::Stealth);
		TestFalse(TEXT("Stealthy: no attack"), S.Drone->CanAttack(S.Target));
		S.Target->SetActorLocation(FVector(S.Drone->GetAbilities()->Find(EnemyTags::Ability_TakeOff)->Range - 100.f, 0.f, 100.f));
		S.TakeOff();
		TestEqual(TEXT("Close: active"), S.Drone->GetMode(), EImpDroneMode::Active);
	}
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesKamikazeTest::FScene S(F, 2000.f);
	EnemiesTest::Hit(S.Drone, 1.f);
	S.TakeOff();
	TestEqual(TEXT("Hurt: active"), S.Drone->GetMode(), EImpDroneMode::Active);
	S.Target->SetActorLocation(FVector(5000.f, 0.f, 100.f));
	TestFalse(TEXT("Once only"), S.TakeOff());
	TestEqual(TEXT("Stays active"), S.Drone->GetMode(), EImpDroneMode::Active);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeLeavesCoreTest, "TypicalShooter.Enemies.Types.Kamikaze.LeavesItsCore", ShootingTest::Flags)
bool FEnemiesTypesKamikazeLeavesCoreTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesKamikazeTest::FScene S(F);
	S.Kill();
	TestTrue(TEXT("Dead"), S.Drone->IsDead());
	const TArray<ANeoPlasmaCore*> Cores = NeoPlasmaTest::FindAll<ANeoPlasmaCore>(F);
	if (!TestEqual(TEXT("Its core fell out"), Cores.Num(), 1))
	{
		return false;
	}
	const TWeakObjectPtr<ANeoPlasmaCore> Core = Cores[0];
	F.Tick(2.f);
	TestTrue(TEXT("It lies there"), Core.IsValid());
	TestEqual(TEXT("Nothing went off"), S.TargetLost(), 0.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeDashFuseTest, "TypicalShooter.Enemies.Types.Kamikaze.KilledWithItsFuseLit", ShootingTest::Flags)
bool FEnemiesTypesKamikazeDashFuseTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesKamikazeTest::FScene S(F);
	AEnemyCharacter* Ally = EnemiesTest::SpawnEnemy(F, FVector(0.f, 150.f, 0.f));
	AEnemyCharacter* FarAlly = EnemiesTest::SpawnEnemy(F, FVector(0.f, 2000.f, 0.f));
	F.Tick(0.2f);
	S.Drone->LightFuse(0.5f); // the end of its dash
	S.Kill();
	TestEqual(TEXT("Not yet"), S.TargetLost(), 0.f, 0.01f);
	TestEqual(TEXT("The core does not fall out"), NeoPlasmaTest::FindAll<ANeoPlasmaCore>(F).Num(), 0);
	F.Tick(0.6f);
	TestTrue(TEXT("It goes off all the same"), S.TargetLost() > 0.f);
	TestTrue(TEXT("An enemy in the radius is hurt too"), Ally->GetHealth()->GetHealth() < Ally->GetHealth()->GetMaxHealth());
	TestEqual(TEXT("Not one outside it"), FarAlly->GetHealth()->GetHealth(), FarAlly->GetHealth()->GetMaxHealth());
	// Weak: the world's tick may collect the destroyed drone.
	const TWeakObjectPtr<AActor> Drone = S.Drone;
	F.Tick(1.f);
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
	TestEqual(TEXT("It leaves a pool, no core"), NeoPlasmaTest::FindAll<AEnemyPlasmaPool>(F).Num() * 10 + NeoPlasmaTest::FindAll<ANeoPlasmaCore>(F).Num(), 10);
	return true;
}

#endif
