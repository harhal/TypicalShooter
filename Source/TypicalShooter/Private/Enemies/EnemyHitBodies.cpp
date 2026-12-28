#include "Enemies/EnemyHitBodies.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyBodyPartComponent.h"
#include "GameFramework/Character.h"
#include "PhysicsEngine/PhysicsAsset.h"

namespace
{
	/** What finds an enemy's body: projectiles, and sight (aim traces, enemies in each other's line of fire). */
	constexpr ECollisionChannel EnemyHitChannels[] = {ECC_GameTraceChannel1, ECC_Visibility};

	bool HasMeshColliders(const ACharacter& Character)
	{
		const USkeletalMeshComponent* Mesh = Character.GetMesh();
		const UPhysicsAsset* Colliders = Mesh && Mesh->GetSkeletalMeshAsset() ? Mesh->GetPhysicsAsset() : nullptr;
		return Colliders && !Colliders->SkeletalBodySetups.IsEmpty();
	}

	/** Shots and sight hit Collider, nothing else does. */
	void TakeShots(UPrimitiveComponent& Collider)
	{
		Collider.SetCollisionObjectType(ECC_Pawn);
		Collider.SetCollisionResponseToAllChannels(ECR_Ignore);
		for (const ECollisionChannel Channel : EnemyHitChannels)
		{
			Collider.SetCollisionResponseToChannel(Channel, ECR_Block);
		}
		Collider.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
}

bool EnemyHitBodies::Has(const ACharacter& Character)
{
	return HasMeshColliders(Character) || Character.FindComponentByClass<UEnemyBodyPartComponent>();
}

void EnemyHitBodies::Apply(ACharacter& Character)
{
	if (!Has(Character))
	{
		return;
	}
	for (const ECollisionChannel Channel : EnemyHitChannels)
	{
		Character.GetCapsuleComponent()->SetCollisionResponseToChannel(Channel, ECR_Ignore);
	}
	for (UEnemyBodyPartComponent* Part : TInlineComponentArray<UEnemyBodyPartComponent*>(&Character))
	{
		TakeShots(*Part);
	}
	if (HasMeshColliders(Character))
	{
		USkeletalMeshComponent& Mesh = *Character.GetMesh();
		TakeShots(Mesh);
		// The server decides hits: its colliders follow the animation even when nobody sees the body there.
		Mesh.VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	}
}

void EnemyHitBodies::Disable(ACharacter& Character)
{
	for (UEnemyBodyPartComponent* Part : TInlineComponentArray<UEnemyBodyPartComponent*>(&Character))
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	USkeletalMeshComponent* Mesh = Character.GetMesh();
	if (Mesh && !Mesh->IsAnySimulatingPhysics())
	{
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}
