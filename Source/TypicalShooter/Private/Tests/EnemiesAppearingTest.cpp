// An enemy in the materialization circle (Docs/Features/Materialization.md R9-R12, R17): it waits, takes nothing and then fights;
// a vanishing one stops at once and is no death.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyMaterializationComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materialization/MaterializationSettings.h"
#include "Push/Push.h"
#include "Push/PushableComponent.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/HitMarkerComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestMaterializationListener.h"
#include "Tests/TestShooting.h"
#include "UObject/StrongObjectPtr.h"

namespace EnemiesAppearingTest
{
	using EPass = EMaterializationPass;

	/** A shooter that appears before a player it sees. */
	struct FDuel
	{
		ShootingTest::FWorldFixture F{true};
		TStrongObjectPtr<UTestMaterializationListener> Heard{NewObject<UTestMaterializationListener>()};
		TSharedRef<int32> Shots = EnemiesTest::CountProjectiles(F);
		const float BodyTime = GetDefault<UMaterializationSettings>()->GetBodyTime();
		AEnemyCharacter* Enemy = nullptr;

		explicit FDuel(const bool bAppears)
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ACharacter* Player = F.World->SpawnActor<ACharacter>(FVector(1200.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
			F.World->SpawnActor<APlayerController>()->Possess(Player);

			const FTransform Transform(FVector(0.0, 0.0, 100.0));
			Enemy = F.World->SpawnActorDeferred<ATestEnemy>(ATestEnemy::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->Behavior = EnemiesTest::LoadBehavior();
			Heard->Listen(*Enemy->GetMaterialization());
			Enemy->GetMaterialization()->OnHitBlocked.AddUniqueDynamic(Heard.Get(), &UTestMaterializationListener::HandleHitBlocked);
			if (bAppears)
			{
				Enemy->GetMaterialization()->Appear();
			}
			Enemy->FinishSpawning(Transform);
		}

		bool HasToken() const { return F.World->GetSubsystem<UEnemyDirectorSubsystem>()->HasAttackToken(Enemy); }

		/** Every kind of thing that hurts it: a shot, a push, a stun. */
		void Hurt() const
		{
			EnemiesTest::Shoot(*Enemy, FVector::BackwardVector, 10.f);
			FPush Push;
			Push.Direction = FVector::RightVector;
			Push.Strength = 300.f;
			Push.ApplyTo(*Enemy);
			Enemy->GetPushable()->StunAtOnce();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesAppearingWaitsTest, "TypicalShooter.Enemies.Appearing.WaitsAndTakesNoDamage", ShootingTest::Flags)
bool FEnemiesAppearingWaitsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAppearingTest;
	FDuel Duel(true);
	const AEnemyCharacter& Enemy = *Duel.Enemy;
	const float Whole = Enemy.GetHealth()->GetMaxHealth();
	Duel.F.Tick(0.5f * Duel.BodyTime);
	const FVector Stood = Enemy.GetActorLocation();
	Duel.Hurt();
	Duel.F.Tick(0.5f * Duel.BodyTime - 0.1f);
	TestTrue(TEXT("It is still appearing"), Enemy.GetMaterialization()->GetPass() == EPass::Appear);
	TestTrue(TEXT("It is invulnerable"), Enemy.IsInvulnerable());
	TestEqual(TEXT("A shot does nothing"), Enemy.GetHealth()->GetHealth(), Whole);
	TestTrue(TEXT("It stands where it appears"), FVector::Dist2D(Stood, Enemy.GetActorLocation()) < 1.0);
	TestFalse(TEXT("No stun"), Enemy.IsStaggered());
	TestEqual(TEXT("The blocked shot is told"), Duel.Heard->Blocked, 1);
	TestTrue(TEXT("... and where it flew"), Duel.Heard->LastDirection.Equals(FVector::BackwardVector, 0.01));
	TestEqual(TEXT("It does not shoot"), *Duel.Shots, 0);
	TestFalse(TEXT("It takes no attack token"), Duel.HasToken());

	Duel.F.Tick(0.2f);
	TestTrue(TEXT("It is there"), Enemy.GetMaterialization()->GetPass() == EPass::None);
	TestFalse(TEXT("It is vulnerable"), Enemy.IsInvulnerable());
	EnemiesTest::Shoot(*Duel.Enemy, FVector::BackwardVector, 10.f);
	TestTrue(TEXT("A shot hurts"), Enemy.GetHealth()->GetHealth() < Whole);
	TestEqual(TEXT("... and is not told as blocked"), Duel.Heard->Blocked, 1);
	Duel.F.Tick(3.f);
	TestTrue(TEXT("It fights"), *Duel.Shots > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesAppearingStopsShotsTest, "TypicalShooter.Enemies.Appearing.ShotIsStoppedWithoutHitMarker", ShootingTest::Flags)
bool FEnemiesAppearingStopsShotsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAppearingTest;
	const FDuel Duel(true);
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACharacter* Shooter = Duel.F.World->SpawnActor<ACharacter>(FVector(-600.0, 0.0, 100.0), FRotator::ZeroRotator, SpawnParams);
	UHitMarkerComponent* Markers = NewObject<UHitMarkerComponent>(Shooter);
	Markers->RegisterComponent();
	const auto Fire = [&]
	{
		FProjectileShotParams Params = TestShooting::ShotParams();
		Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 1.f);
		Params.Damage.Tags.AddTag(ShootingTags::Damage_Trait_Piercing);
		const TWeakObjectPtr<AShotProjectile> Shot = AShotProjectile::SpawnShot(Duel.F.World, ATestShotProjectile::StaticClass(),
			FTransform(Duel.Enemy->GetActorLocation() - FVector(200.0, 0.0, 0.0)), Params, Shooter, Shooter);
		Duel.F.Tick(0.2f);
		return Shot.IsValid() && !Shot->IsActorBeingDestroyed() && Shot->GetActorLocation().X > Duel.Enemy->GetActorLocation().X;
	};
	TestFalse(TEXT("A piercing shot does not fly on"), Fire());
	TestEqual(TEXT("It is told as blocked"), Duel.Heard->Blocked, 1);
	TestEqual(TEXT("No hit marker"), Markers->GetReceivedCount(), 0);
	Duel.F.Tick(Duel.BodyTime);
	Fire();
	TestEqual(TEXT("A hit marker once it is there"), Markers->GetReceivedCount(), 1);
	TestEqual(TEXT("... and nothing blocked"), Duel.Heard->Blocked, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesVanishingTest, "TypicalShooter.Enemies.Appearing.VanishingIsNoDeath", ShootingTest::Flags)
bool FEnemiesVanishingTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAppearingTest;
	FDuel Duel(false);
	const TWeakObjectPtr<AEnemyCharacter> Enemy = Duel.Enemy;
	int32 Deaths = 0;
	Enemy->GetDiedDelegate().AddLambda([&Deaths](AEnemyCharacter*) { ++Deaths; });
	Duel.F.Tick(3.f);
	TestTrue(TEXT("It fights"), *Duel.Shots > 0);

	TestTrue(TEXT("It vanishes"), Enemy->GetMaterialization()->Vanish());
	const int32 ShotsBefore = *Duel.Shots;
	const float Health = Enemy->GetHealth()->GetHealth();
	const FVector Stood = Enemy->GetActorLocation();
	Duel.Hurt();
	TestFalse(TEXT("It gives the token back"), Duel.HasToken());
	Duel.F.Tick(Duel.BodyTime);
	TestEqual(TEXT("It shoots no more"), *Duel.Shots, ShotsBefore);
	TestEqual(TEXT("It takes no damage"), Enemy->GetHealth()->GetHealth(), Health);
	TestTrue(TEXT("It stays where it was"), FVector::Dist2D(Stood, Enemy->GetActorLocation()) < 10.0);
	Duel.F.Tick(GetDefault<UMaterializationSettings>()->FadeTime + 0.1f);
	TestFalse(TEXT("It is gone"), Enemy.IsValid() && !Enemy->IsActorBeingDestroyed());
	TestEqual(TEXT("It did not die"), Deaths, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeadDoNotVanishTest, "TypicalShooter.Enemies.Appearing.TheDeadDoNotVanish", ShootingTest::Flags)
bool FEnemiesDeadDoNotVanishTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAppearingTest;
	FDuel Duel(false);
	EnemiesTest::Hit(Duel.Enemy, 100000.f);
	TestTrue(TEXT("It is dead"), Duel.Enemy->IsDead());
	TestFalse(TEXT("It does not vanish"), Duel.Enemy->GetMaterialization()->Vanish());
	TestTrue(TEXT("Nothing is told"), Duel.Heard->Started.IsEmpty());
	return true;
}

#endif
