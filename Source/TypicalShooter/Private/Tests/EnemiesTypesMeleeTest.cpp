// Tests for an enemy that lunges (enemy tactics R14, R23): the bite's reach and arc, the type's roles / bands / speed / low head,
// the wind-up -> lunge -> bite -> recover cycle (once started it goes on), a step aside dodging the bite, no lunge
// out of range, and a stop cancelling the wind-up.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CapsuleComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyLungeAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyLunger.h"
#include "Enemies/Types/EnemyMeleeBite.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesMeleeTest
{
	struct FScene
	{
		AEnemyLunger* Lunger = nullptr;
		ACharacter* Target = nullptr;
		USimpleDamageReceiverComponent* Receiver = nullptr;

		explicit FScene(const ShootingTest::FWorldFixture& F, const float TargetDistance = 350.f)
		{
			EnemiesTest::SpawnFloor(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Lunger = F.World->SpawnActor<ATestEnemyLunger>(FVector(0.f, 0.f, 60.f), FRotator::ZeroRotator, Params);
			Target = F.World->SpawnActor<ACharacter>(FVector(TargetDistance, 0.f, 100.f), FRotator::ZeroRotator, Params);
			Receiver = NewObject<USimpleDamageReceiverComponent>(Target);
			Receiver->MaxDurability = 100.f;
			Receiver->RegisterComponent();
			F.Tick(0.3f); // both stand on the floor
		}

		UEnemyLungeAbility& Lunge() const { return *TestEnemies::Ability<UEnemyLungeAbility>(*Lunger, EnemyTags::Ability_Lunge); }

		bool Attack() const { return Lunger->GetAbilities()->Use(EnemyTags::Ability_Lunge, Target); }

		float Bitten() const { return Receiver->MaxDurability - Receiver->GetDurability(); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesMeleeArcTest, "TypicalShooter.Enemies.Types.Melee.BiteArc", ShootingTest::Flags)
bool FEnemiesTypesMeleeArcTest::RunTest(const FString& Parameters)
{
	using EnemyMeleeBite::CanBite;
	const FVector Forward = FVector::ForwardVector;
	TestTrue(TEXT("In front, in reach"), CanBite(FVector::ZeroVector, Forward, FVector(100.f, 0.f, 40.f), 130.f, 50.f));
	TestTrue(TEXT("Slightly aside"), CanBite(FVector::ZeroVector, Forward, FVector(100.f, 60.f, 0.f), 130.f, 50.f));
	TestFalse(TEXT("Too far"), CanBite(FVector::ZeroVector, Forward, FVector(200.f, 0.f, 0.f), 130.f, 50.f));
	TestFalse(TEXT("Beside: out of the arc"), CanBite(FVector::ZeroVector, Forward, FVector(20.f, 110.f, 0.f), 130.f, 50.f));
	TestFalse(TEXT("Behind"), CanBite(FVector::ZeroVector, Forward, FVector(-80.f, 0.f, 0.f), 130.f, 50.f));
	TestTrue(TEXT("Right on top of it"), CanBite(FVector::ZeroVector, Forward, FVector(1.f, 0.f, 0.f), 130.f, 50.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesMeleeDefaultsTest, "TypicalShooter.Enemies.Types.Melee.Defaults", ShootingTest::Flags)
bool FEnemiesTypesMeleeDefaultsTest::RunTest(const FString& Parameters)
{
	const AEnemyLunger* Lunger = GetDefault<ATestEnemyLunger>();
	const AEnemyCharacter* Shooter = GetDefault<ATestEnemy>();
	TestTrue(TEXT("Pressure / Flank only"), Lunger->AllowedRoles.Num() == 2 && Lunger->AllowedRoles.Contains(EEnemyRole::Pressure)
		&& Lunger->AllowedRoles.Contains(EEnemyRole::Flank));
	for (const EEnemyRole Role : {EEnemyRole::Pressure, EEnemyRole::Flank})
	{
		const FEnemyDistanceBand Band = Lunger->GetRoleBand(Role);
		TestTrue(TEXT("Band 0-150 cm"), Band.Min == 0.f && Band.Max == 150.f);
	}
	TestTrue(TEXT("Clearly faster than the shooter"),
		Lunger->GetCharacterMovement()->MaxWalkSpeed >= 1.5f * Shooter->GetCharacterMovement()->MaxWalkSpeed);
	TestTrue(TEXT("Lower than the shooter"),
		Lunger->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() < 0.7f * Shooter->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight());
	const UEnemyWeakSpotComponent* Head = Lunger->GetHeadWeakSpot();
	TestTrue(TEXT("Its head is a weak spot, at the front"), Head && Head->Kind == EEnemyWeakSpotKind::Head
		&& Head->GetRelativeLocation().X > 0.f);
	TestTrue(TEXT("The head lies within the capsule's reach (a capsule hit finds it)"), Head
		&& Head->GetRelativeLocation().X + Head->GetUnscaledSphereRadius() <= Lunger->GetCapsuleComponent()->GetUnscaledCapsuleRadius() + 1.f);
	TestNotNull(TEXT("A telegraph"), Lunger->GetTelegraph());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesMeleeLungeTest, "TypicalShooter.Enemies.Types.Melee.LungeBites", ShootingTest::Flags)
bool FEnemiesTypesMeleeLungeTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesMeleeTest::FScene S(F);
	AEnemyLunger* Lunger = S.Lunger;
	TestTrue(TEXT("In leap range and sight"), Lunger->CanAttack(S.Target));

	S.Attack();
	TestEqual(TEXT("Crouches"), Lunger->GetMeleeState(), EEnemyMeleeState::WindUp);
	TestTrue(TEXT("Telegraphed"), Lunger->GetTelegraph()->GetKind() == EEnemyTelegraphKind::WindUp);
	TestTrue(TEXT("The AI leaves it alone"), Lunger->IsAttackLocked());
	const FVector Crouched = Lunger->GetActorLocation();
	F.Tick(S.Lunge().WindUpTime * 0.5f);
	TestEqual(TEXT("Still crouched"), Lunger->GetMeleeState(), EEnemyMeleeState::WindUp);
	TestTrue(TEXT("Stands still while crouching"), FVector::Dist2D(Lunger->GetActorLocation(), Crouched) < 5.f);

	F.Tick(S.Lunge().WindUpTime * 0.5f + 0.05f);
	TestEqual(TEXT("Lunges"), Lunger->GetMeleeState(), EEnemyMeleeState::Lunge);
	// The lunge ends at contact or after MaxLungeTime: step until it does, the pause starts there.
	for (float Waited = 0.f; Lunger->GetMeleeState() == EEnemyMeleeState::Lunge && Waited < S.Lunge().MaxLungeTime + 0.1f; Waited += 1.f / 60.f)
	{
		F.Tick(1.f / 60.f);
	}
	TestEqual(TEXT("Recovers after the lunge"), Lunger->GetMeleeState(), EEnemyMeleeState::Recover);
	TestEqual(TEXT("Bitten once"), S.Bitten(), S.Lunge().BiteDamage, 0.01f);
	TestTrue(TEXT("Lunged close to the target"), FVector::Dist2D(Lunger->GetActorLocation(), S.Target->GetActorLocation()) <= S.Lunge().BiteReach);
	const FVector Recovering = Lunger->GetActorLocation();
	F.Tick(S.Lunge().RecoverTime * 0.8f);
	TestTrue(TEXT("Still while recovering"), Lunger->IsAttackLocked() && FVector::Dist2D(Lunger->GetActorLocation(), Recovering) < 5.f);
	F.Tick(S.Lunge().RecoverTime * 0.2f + 0.1f);
	TestEqual(TEXT("Ready again"), Lunger->GetMeleeState(), EEnemyMeleeState::Idle);
	TestEqual(TEXT("Still one bite"), S.Bitten(), S.Lunge().BiteDamage, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesMeleeDodgeTest, "TypicalShooter.Enemies.Types.Melee.StepAsideDodges", ShootingTest::Flags)
bool FEnemiesTypesMeleeDodgeTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesMeleeTest::FScene S(F);
	S.Attack();
	F.Tick(S.Lunge().WindUpTime + 0.05f);
	TestEqual(TEXT("Lunging"), S.Lunger->GetMeleeState(), EEnemyMeleeState::Lunge);
	S.Target->SetActorLocation(S.Target->GetActorLocation() + FVector(0.f, 250.f, 0.f)); // the player steps aside
	F.Tick(S.Lunge().MaxLungeTime + 0.1f);
	TestEqual(TEXT("The lunge ends anyway"), S.Lunger->GetMeleeState(), EEnemyMeleeState::Recover);
	TestEqual(TEXT("Missed"), S.Bitten(), 0.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesMeleeHoldTest, "TypicalShooter.Enemies.Types.Melee.StopAndRange", ShootingTest::Flags)
bool FEnemiesTypesMeleeHoldTest::RunTest(const FString& Parameters)
{
	{
		const ShootingTest::FWorldFixture F(true);
		const EnemiesTypesMeleeTest::FScene S(F);
		S.Attack();
		F.Tick(S.Lunge().WindUpTime * 0.5f);
		S.Lunger->StopAttack();
		TestEqual(TEXT("A stop cancels the wind-up"), S.Lunger->GetMeleeState(), EEnemyMeleeState::Idle);
		TestFalse(TEXT("No sign left"), S.Lunger->GetTelegraph()->IsTelegraphing());
		F.Tick(S.Lunge().WindUpTime + S.Lunge().MaxLungeTime);
		TestEqual(TEXT("No lunge after a cancel"), S.Lunger->GetMeleeState(), EEnemyMeleeState::Idle);
		TestEqual(TEXT("No bite"), S.Bitten(), 0.f, 0.01f);
	}
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesMeleeTest::FScene Far(F, 900.f);
	TestFalse(TEXT("Out of leap range"), Far.Lunger->CanAttack(Far.Target));
	TestFalse(TEXT("... so it does not start"), Far.Attack());
	TestEqual(TEXT("Out of range: no wind-up"), Far.Lunger->GetMeleeState(), EEnemyMeleeState::Idle);
	return true;
}

#endif
