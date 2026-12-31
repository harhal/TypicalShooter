// Tests for the imp drone's dash (enemy tactics R15): only an active drone in dash reach may attack; it
// hovers (telegraphed), dashes straight at where the player stood, lights the fuse at contact and explodes; a step aside
// during the dash takes the player out of the blast; a stop during the hover calls the dash off, after it nothing does.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyDashAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "NeoPlasma/NeoPlasmaBlast.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesKamikazeDashTest
{
	/** An active drone flying near a target 450 cm away (inside dash reach). */
	struct FScene
	{
		TWeakObjectPtr<AEnemyImpDrone> Drone; // destroyed by its blast
		ACharacter* Target = nullptr;
		USimpleDamageReceiverComponent* Receiver = nullptr;

		explicit FScene(const ShootingTest::FWorldFixture& F, const bool bActivate = true)
		{
			EnemiesTest::SpawnFloor(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Drone = F.World->SpawnActor<ATestEnemyImpDrone>(FVector(0.f, 0.f, 60.f), FRotator::ZeroRotator, Params);
			Target = F.World->SpawnActor<ACharacter>(FVector(450.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			Receiver = NewObject<USimpleDamageReceiverComponent>(Target);
			Receiver->MaxDurability = 100.f;
			Receiver->RegisterComponent();
			F.Tick(0.3f);
			if (bActivate)
			{
				Drone->GetAbilities()->Use(EnemyTags::Ability_TakeOff, Target);
				F.Tick(0.5f);
			}
		}

		const UEnemyDashAbility& Dash() const { return *GetDefault<UEnemyDashAbility>(Drone->GetAbilities()->Abilities.Last()); }

		bool Attack() const { return Drone->GetAbilities()->Use(EnemyTags::Ability_Dash, Target); }

		float TargetLost() const { return Receiver->MaxDurability - Receiver->GetDurability(); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeDashReachTest, "TypicalShooter.Enemies.Types.KamikazeDashReach", ShootingTest::Flags)
bool FEnemiesTypesKamikazeDashReachTest::RunTest(const FString& Parameters)
{
	{
		const ShootingTest::FWorldFixture F(true);
		const EnemiesTypesKamikazeDashTest::FScene Stealthy(F, false);
		TestFalse(TEXT("Stealthy: no attack"), Stealthy.Drone->CanAttack(Stealthy.Target));
	}
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesKamikazeDashTest::FScene S(F);
	const UEnemyDashAbility& Dash = S.Dash();
	TestEqual(TEXT("Active"), S.Drone->GetMode(), EImpDroneMode::Active);
	TestTrue(TEXT("Active in dash reach: may attack"), S.Drone->CanAttack(S.Target));
	S.Target->SetActorLocation(S.Drone->GetActorLocation() + FVector(Dash.Range + 300.f, 0.f, 0.f));
	TestFalse(TEXT("Out of dash reach: no attack"), S.Drone->CanAttack(S.Target));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeDashHitsTest, "TypicalShooter.Enemies.Types.KamikazeDashHits", ShootingTest::Flags)
bool FEnemiesTypesKamikazeDashHitsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesKamikazeDashTest::FScene S(F);
	const UEnemyDashAbility& Dash = S.Dash();
	const TWeakObjectPtr<AEnemyImpDrone> Drone = S.Drone;
	S.Attack();
	TestEqual(TEXT("Dash mode"), Drone->GetMode(), EImpDroneMode::Dash);
	TestTrue(TEXT("Hovers with a sign"), Drone->GetTelegraph()->GetKind() == EEnemyTelegraphKind::WindUp);
	F.Tick(0.15f);
	const FVector Hovering = Drone->GetActorLocation();
	F.Tick(Dash.DashWindUp - 0.25f);
	TestTrue(TEXT("Hangs in place while the sign runs"), FVector::Dist(Drone->GetActorLocation(), Hovering) < 30.f);
	TestEqual(TEXT("Still dashing"), Drone->GetMode(), EImpDroneMode::Dash);

	bool bFuse = false;
	for (float Waited = 0.f; !bFuse && Waited < 0.2f + Dash.MaxDashTime + 0.3f; Waited += 1.f / 60.f)
	{
		F.Tick(1.f / 60.f);
		bFuse = Drone->GetTelegraph()->GetKind() == EEnemyTelegraphKind::Fuse;
	}
	TestTrue(TEXT("Fuse lit after the dash"), bFuse);
	TestTrue(TEXT("Reached the player"), FVector::Dist(Drone->GetActorLocation(), S.Target->GetActorLocation()) <= Dash.ContactDistance + 30.f);
	TestEqual(TEXT("Not yet: time to run"), S.TargetLost(), 0.f, 0.01f);
	F.Tick(Dash.FuseTime + 0.1f);
	TestTrue(TEXT("Exploded on the player"), S.TargetLost() > 0.f);
	TestTrue(TEXT("Gone with it"), !Drone.IsValid() || Drone->IsDead());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeDashDodgeTest, "TypicalShooter.Enemies.Types.KamikazeDashDodge", ShootingTest::Flags)
bool FEnemiesTypesKamikazeDashDodgeTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesKamikazeDashTest::FScene S(F);
	const UEnemyDashAbility& Dash = S.Dash();
	S.Attack();
	F.Tick(Dash.DashWindUp + 0.05f);
	// The dash goes for where the player stood; the player steps well aside.
	S.Target->SetActorLocation(S.Target->GetActorLocation() + FVector(0.f, S.Drone->GetBlast().Radius + 300.f, 0.f));
	F.Tick(Dash.MaxDashTime + Dash.FuseTime + 0.3f);
	TestTrue(TEXT("It blew up anyway"), !S.Drone.IsValid() || S.Drone->IsDead());
	TestEqual(TEXT("Out of the blast"), S.TargetLost(), 0.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesKamikazeDashStopTest, "TypicalShooter.Enemies.Types.KamikazeDashStop", ShootingTest::Flags)
bool FEnemiesTypesKamikazeDashStopTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesKamikazeDashTest::FScene S(F);
	const UEnemyDashAbility& Dash = S.Dash();
	S.Attack();
	F.Tick(Dash.DashWindUp * 0.5f);
	S.Drone->StopAttack(); // staggered / combat left while hovering
	TestEqual(TEXT("Back to flying"), S.Drone->GetMode(), EImpDroneMode::Active);
	TestFalse(TEXT("No sign"), S.Drone->GetTelegraph()->IsTelegraphing());
	F.Tick(Dash.DashWindUp + Dash.MaxDashTime + Dash.FuseTime);
	TestFalse(TEXT("No explosion"), S.Drone->IsDead());
	TestEqual(TEXT("Nobody hurt"), S.TargetLost(), 0.f, 0.01f);

	TestTrue(TEXT("Again"), S.Attack());
	F.Tick(Dash.DashWindUp + 0.05f);
	S.Drone->StopAttack();
	TestEqual(TEXT("Dashing already: goes on"), S.Drone->GetMode(), EImpDroneMode::Dash);
	F.Tick(Dash.MaxDashTime + Dash.FuseTime + 0.3f);
	TestTrue(TEXT("... to the blast"), !S.Drone.IsValid() || S.Drone->IsDead());
	return true;
}

#endif
