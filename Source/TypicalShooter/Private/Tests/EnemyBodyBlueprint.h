// For tests of the skinned bodies in the enemy type blueprints (the summoner, the caster): one of them held in the air, its
// separate parts, and what a shot at a point of it takes.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TestShooting.h"

namespace EnemyBodyBlueprint
{
	/** Held in the air at the origin, without AI. */
	inline AEnemyCharacter* Spawn(const ShootingTest::FWorldFixture& F, const TCHAR* TypeName)
	{
		AEnemyCharacter* Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(EnemyTypesTestContent::LoadTypeClass(TypeName),
			FTransform::Identity, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Enemy->AutoPossessAI = EAutoPossessAI::Disabled;
		Enemy->FinishSpawning(FTransform::Identity);
		Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		F.Tick(0.1f);
		return Enemy;
	}

	inline double HeightOf(const TCHAR* TypeName)
	{
		const USkeletalMesh* Mesh = EnemyTypesTestContent::LoadTypeClass(TypeName)->GetDefaultObject<ACharacter>()->GetMesh()
			->GetSkeletalMeshAsset();
		return Mesh ? Mesh->GetBounds().GetBox().Max.Z : 0.0;
	}

	/** Every part of the body, the character's mesh too, has 4 LODs and materials; the others only follow its pose. */
	inline void TestParts(FAutomationTestBase& Test, const AEnemyCharacter& Enemy, const int32 PartsBesidesMesh)
	{
		TInlineComponentArray<USkeletalMeshComponent*> Parts(&Enemy);
		Test.TestEqual(TEXT("Parts of their own besides the demon"), Parts.Num() - 1, PartsBesidesMesh);
		for (const USkeletalMeshComponent* Part : Parts)
		{
			if (Part != Enemy.GetMesh())
			{
				Test.TestTrue(Part->GetName() + TEXT(" moves with the body's bones"), Part->LeaderPoseComponent.Get() == Enemy.GetMesh());
				Test.TestEqual(Part->GetName() + TEXT(" takes no shots itself"), Part->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
			}
			const USkeletalMesh* Asset = Part->GetSkeletalMeshAsset();
			if (Test.TestNotNull(Part->GetName() + TEXT(" has a mesh"), Asset))
			{
				Test.TestEqual(Part->GetName() + TEXT(": 4 LODs"), Asset->GetLODNum(), 4);
				Test.TestTrue(Part->GetName() + TEXT(" has its material"), !Asset->GetMaterials().IsEmpty()
					&& !Asset->GetMaterials().ContainsByPredicate([](const FSkeletalMaterial& Slot) { return !Slot.MaterialInterface; }));
			}
		}
	}

	inline void TestColliders(FAutomationTestBase& Test, const AEnemyCharacter& Enemy, const TArray<const TCHAR*>& Taking,
		const TArray<const TCHAR*>& NotTaking)
	{
		const USkeletalMeshComponent* Mesh = Enemy.GetMesh();
		const UPhysicsAsset* Colliders = Mesh->GetPhysicsAsset();
		for (const TCHAR* Bone : Taking)
		{
			Test.TestTrue(FString::Printf(TEXT("%s takes shots"), Bone), Colliders && Colliders->FindBodyIndex(Bone) != INDEX_NONE);
		}
		for (const TCHAR* Bone : NotTaking)
		{
			Test.TestTrue(FString::Printf(TEXT("%s is a bone that takes none"), Bone), Mesh->GetBoneIndex(Bone) != INDEX_NONE
				&& Colliders && Colliders->FindBodyIndex(Bone) == INDEX_NONE);
		}
	}

	/** What a 1 damage shot from the front, along -X, through Point takes from a fresh enemy. */
	inline float LostToShotAt(const TCHAR* TypeName, const TFunctionRef<FVector(const AEnemyCharacter&)> Point)
	{
		const ShootingTest::FWorldFixture F(true);
		const AEnemyCharacter* Enemy = Spawn(F, TypeName);
		FProjectileShotParams Params = TestShooting::ShotParams();
		Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 1.f);
		Params.Speed = 5000.f;
		AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(),
			FTransform(FRotator(0.f, 180.f, 0.f), Point(*Enemy) + FVector(300.0, 0.0, 0.0)), Params);
		F.Tick(0.2f);
		return Enemy->GetHealth()->GetMaxHealth() - Enemy->GetHealth()->GetHealth();
	}

	inline float LostToShotAtBone(const TCHAR* TypeName, const TCHAR* Bone, const FVector& Offset = FVector::ZeroVector)
	{
		return LostToShotAt(TypeName, [Bone, &Offset](const AEnemyCharacter& Enemy) { return Enemy.GetMesh()->GetBoneLocation(Bone) + Offset; });
	}
}

#endif
