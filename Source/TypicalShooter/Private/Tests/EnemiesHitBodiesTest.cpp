// Shots hit the colliders on an enemy's bones, not its capsule (EnemyHitBodies): every enemy blueprint with a skinned body
// has colliders that fit the mesh, a shot through the empty corner of the capsule misses, a shot at a limb wounds once, the
// colliders move with the pose, a dead body lets shots through (a ragdoll too: no hit marker for it), and an enemy without a body still takes them with its capsule.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyHitBodies.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/HitMarkerComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TestShooting.h"

namespace EnemiesHitBodiesTest
{
	constexpr ECollisionChannel ShotChannel = ECC_GameTraceChannel1;

	/** The enemy blueprints with a skinned body. */
	TArray<UClass*> BodyClasses()
	{
		TArray<UClass*> Classes = {LoadClass<AEnemyCharacter>(nullptr, EnemyTypesTestContent::ShooterPath)};
		TArray<const TCHAR*> Names = EnemyTypesTestContent::GetTypeNames();
		Names.Append({EnemyTypesTestContent::Enforcer, EnemyTypesTestContent::Scavenger});
		for (const TCHAR* Name : Names)
		{
			Classes.Add(EnemyTypesTestContent::LoadTypeClass(Name));
		}
		Classes.RemoveAll([](const UClass* Class)
		{
			return !Class || !Class->GetDefaultObject<ACharacter>()->GetMesh()->GetSkeletalMeshAsset();
		});
		return Classes;
	}

	/** Held in the air at the origin, without AI. */
	AEnemyCharacter* Spawn(const ShootingTest::FWorldFixture& F, UClass* Class)
	{
		AEnemyCharacter* Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(Class, FTransform::Identity, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Enemy->AutoPossessAI = EAutoPossessAI::Disabled;
		Enemy->FinishSpawning(FTransform::Identity);
		Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		F.Tick(0.1f);
		return Enemy;
	}

	/** The reference pose of the whole body: a body may be made of several skinned parts (the buffer and its chair). */
	FBox GetBodyBox(const AEnemyCharacter& Enemy)
	{
		FBox Box(ForceInit);
		TInlineComponentArray<USkeletalMeshComponent*> Parts(&Enemy);
		for (const USkeletalMeshComponent* Part : Parts)
		{
			if (Part->GetSkeletalMeshAsset())
			{
				Box += Part->GetSkeletalMeshAsset()->GetBounds().TransformBy(Part->GetComponentTransform()).GetBox();
			}
		}
		return Box;
	}

	/** Half the longest side of the body's largest shape: a chair is one body of several shapes that follow its form. */
	double GetLargestShape(const FBodyInstance& Body)
	{
		double Largest = 0.0;
		const FKAggregateGeom& Shapes = Body.GetBodySetup()->AggGeom;
		const FTransform Place = Body.GetUnrealWorldTransform();
		const auto Measure = [&Largest, &Place](const auto& Elements)
		{
			for (const auto& Element : Elements)
			{
				Largest = FMath::Max(Largest, Element.CalcAABB(Place, 1.f).GetExtent().GetMax());
			}
		};
		Measure(Shapes.SphereElems);
		Measure(Shapes.SphylElems);
		Measure(Shapes.BoxElems);
		for (const FKConvexElem& Convex : Shapes.ConvexElems)
		{
			Largest = FMath::Max(Largest, Convex.CalcAABB(Place, FVector::OneVector).GetExtent().GetMax());
		}
		return Largest;
	}

	float Lost(const AEnemyCharacter& Enemy)
	{
		return Enemy.GetHealth()->GetMaxHealth() - Enemy.GetHealth()->GetHealth();
	}

	/** A 1 damage shot along -X through Point; DamageLoss 0 = it pierces everything. */
	void FireThrough(const ShootingTest::FWorldFixture& F, const FVector& Point, const float DamageLoss = 1.f, const float Damage = 1.f,
		AActor* Shooter = nullptr)
	{
		FProjectileShotParams Params = TestShooting::ShotParams(DamageLoss);
		Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage);
		Params.Damage.Instigator = Shooter;
		Params.Speed = 5000.f;
		const FTransform From(FRotator(0.f, 180.f, 0.f), Point + FVector(300.f, 0.f, 0.f));
		AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), From, Params);
		F.Tick(0.2f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitBodiesFitTest, "TypicalShooter.Enemies.HitBodies.FitTheMesh", ShootingTest::Flags)
bool FEnemiesHitBodiesFitTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitBodiesTest;
	const ShootingTest::FWorldFixture F(true);
	for (UClass* Class : BodyClasses())
	{
		const FString Name = Class->GetName();
		AEnemyCharacter* Enemy = Spawn(F, Class);
		const USkeletalMeshComponent* Mesh = Enemy->GetMesh();
		if (TestTrue(Name + TEXT(": colliders on its bones"), EnemyHitBodies::Has(*Enemy)))
		{
			TestTrue(Name + TEXT(": more than a body lump"), Mesh->Bodies.Num() >= 5);
			const double Largest = GetBodyBox(*Enemy).GetExtent().GetMax();
			for (const FBodyInstance* Body : Mesh->Bodies)
			{
				TestTrue(FString::Printf(TEXT("%s: every shape of %s is a part of the body, not all of it"), *Name, *Body->GetBodyDebugName()),
					GetLargestShape(*Body) < 0.75 * Largest);
			}
		}
		Enemy->Destroy();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitBodiesCapsuleTest, "TypicalShooter.Enemies.HitBodies.ShotThroughTheCapsuleCornerMisses", ShootingTest::Flags)
bool FEnemiesHitBodiesCapsuleTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitBodiesTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCharacter* Enemy = Spawn(F, EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer));
	const UCapsuleComponent* Capsule = Enemy->GetCapsuleComponent();
	// Beside the head: inside the capsule, away from the body.
	const FVector Corner(0.f, Capsule->GetScaledCapsuleRadius() - 6.f, Capsule->GetScaledCapsuleHalfHeight_WithoutHemisphere() + 8.f);
	FireThrough(F, Corner);
	TestEqual(TEXT("Beside the head: a miss"), Lost(*Enemy), 0.f);
	TestEqual(TEXT("The capsule still blocks pawns"), Capsule->GetCollisionResponseToChannel(ECC_Pawn), ECR_Block);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitBodiesLimbTest, "TypicalShooter.Enemies.HitBodies.ShotAtABoneWoundsOnce", ShootingTest::Flags)
bool FEnemiesHitBodiesLimbTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitBodiesTest;
	const ShootingTest::FWorldFixture F(true);
	for (UClass* Class : BodyClasses())
	{
		AEnemyCharacter* Enemy = Spawn(F, Class);
		if (TestTrue(Class->GetName() + TEXT(": has colliders"), Enemy->GetMesh()->Bodies.Num() > 0))
		{
			// The lowest collider: a leg, far from the weak spots.
			const FBodyInstance* Lowest = Enemy->GetMesh()->Bodies[0];
			for (const FBodyInstance* Body : Enemy->GetMesh()->Bodies)
			{
				Lowest = Body->GetBodyBounds().GetCenter().Z < Lowest->GetBodyBounds().GetCenter().Z ? Body : Lowest;
			}
			FireThrough(F, Lowest->GetBodyBounds().GetCenter(), 0.f);
			TestEqual(Class->GetName() + TEXT(": a piercing shot through the leg wounds once"), Lost(*Enemy), 1.f);
		}
		Enemy->Destroy();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitBodiesPoseTest, "TypicalShooter.Enemies.HitBodies.FollowThePose", ShootingTest::Flags)
bool FEnemiesHitBodiesPoseTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitBodiesTest;
	const ShootingTest::FWorldFixture F(true);
	for (UClass* Class : BodyClasses())
	{
		AEnemyCharacter* Enemy = Spawn(F, Class);
		const USkeletalMeshComponent* Mesh = Enemy->GetMesh();
		TestEqual(Class->GetName() + TEXT(": the pose is updated unseen (dedicated server)"),
			Mesh->VisibilityBasedAnimTickOption, EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones);
		Enemy->SetActorLocation(FVector(0.f, 500.f, 0.f));
		F.Tick(0.1f);
		for (const FBodyInstance* Body : Mesh->Bodies)
		{
			const FName Bone = Body->BodySetup.IsValid() ? Body->BodySetup->BoneName : NAME_None;
			TestTrue(FString::Printf(TEXT("%s: collider %s is at its bone"), *Class->GetName(), *Bone.ToString()),
				Body->GetUnrealWorldTransform().GetLocation().Equals(Mesh->GetBoneLocation(Bone), 5.f));
		}
		Enemy->Destroy();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitBodiesDeadTest, "TypicalShooter.Enemies.HitBodies.DeadBodyStopsNoShots", ShootingTest::Flags)
bool FEnemiesHitBodiesDeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitBodiesTest;
	const ShootingTest::FWorldFixture F(true);
	// Dies by its clip: the body stays where it is and is not a ragdoll.
	AEnemyCharacter* Summoner = Spawn(F, EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Summoner));
	TestEqual(TEXT("Alive: the body takes shots"), Summoner->GetMesh()->GetCollisionResponseToChannel(ShotChannel), ECR_Block);
	TestEqual(TEXT("Alive: queries only"), Summoner->GetMesh()->GetCollisionEnabled(), ECollisionEnabled::QueryOnly);
	EnemiesTest::Hit(Summoner, 1000.f);
	TestTrue(TEXT("Dead"), Summoner->IsDead());
	TestEqual(TEXT("Dead: no collision"), Summoner->GetMesh()->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitBodiesRagdollTest, "TypicalShooter.Enemies.HitBodies.RagdollStopsNoShots", ShootingTest::Flags)
bool FEnemiesHitBodiesRagdollTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitBodiesTest;
	const ShootingTest::FWorldFixture F(true);
	for (UClass* Class : BodyClasses())
	{
		const FString Name = Class->GetName();
		AEnemyCharacter* Enemy = Spawn(F, Class);
		const USkeletalMeshComponent* Mesh = Enemy->GetMesh();
		EnemiesTest::Hit(Enemy, 100.f * Enemy->GetHealth()->GetMaxHealth());
		TestTrue(Name + TEXT(": dead"), Enemy->IsDead());
		TestTrue(Name + TEXT(": the dead body lets shots through"), Mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision
			|| Mesh->GetCollisionResponseToChannel(ShotChannel) == ECR_Ignore);
		Enemy->Destroy();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitBodiesDeadMarkerTest, "TypicalShooter.Enemies.HitBodies.DeadBodyGivesNoHitMarker", ShootingTest::Flags)
bool FEnemiesHitBodiesDeadMarkerTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitBodiesTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCharacter* Enemy = Spawn(F, LoadClass<AEnemyCharacter>(nullptr, EnemyTypesTestContent::ShooterPath));
	const UHitMarkerComponent* Markers = F.SpawnWithComponent<UHitMarkerComponent>();
	const USkeletalMeshComponent* Mesh = Enemy->GetMesh();
	if (!TestTrue(TEXT("Has colliders"), Mesh->Bodies.Num() > 0))
	{
		return false;
	}
	const auto FireAtBody = [&]
	{
		FireThrough(F, Mesh->Bodies[0]->GetBodyBounds().GetCenter(), 1.f, 100.f * Enemy->GetHealth()->GetMaxHealth(), Markers->GetOwner());
	};
	FireAtBody();
	TestTrue(TEXT("Killed, falls as a ragdoll"), Enemy->IsDead() && Mesh->IsAnySimulatingPhysics());
	TestEqual(TEXT("The killing shot gives a marker"), Markers->GetReceivedCount(), 1);
	FireAtBody();
	TestEqual(TEXT("A shot at the dead body gives none"), Markers->GetReceivedCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHitBodiesNoBodyTest, "TypicalShooter.Enemies.HitBodies.WithoutABodyTheCapsuleTakesShots", ShootingTest::Flags)
bool FEnemiesHitBodiesNoBodyTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHitBodiesTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCharacter* Enemy = Spawn(F, ATestEnemy::StaticClass());
	TestFalse(TEXT("No colliders on bones"), EnemyHitBodies::Has(*Enemy));
	FireThrough(F, FVector::ZeroVector);
	TestEqual(TEXT("The capsule takes the shot"), Lost(*Enemy), 1.f);
	return true;
}

#endif
