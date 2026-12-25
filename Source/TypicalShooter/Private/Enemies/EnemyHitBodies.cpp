#include "Enemies/EnemyHitBodies.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "PhysicsEngine/PhysicsAsset.h"

namespace
{
	/** What finds an enemy's body: projectiles, and sight (aim traces, enemies in each other's line of fire). */
	constexpr ECollisionChannel EnemyHitChannels[] = {ECC_GameTraceChannel1, ECC_Visibility};
}

bool EnemyHitBodies::Has(const ACharacter& Character)
{
	const USkeletalMeshComponent* Mesh = Character.GetMesh();
	const UPhysicsAsset* Colliders = Mesh && Mesh->GetSkeletalMeshAsset() ? Mesh->GetPhysicsAsset() : nullptr;
	return Colliders && !Colliders->SkeletalBodySetups.IsEmpty();
}

void EnemyHitBodies::Apply(ACharacter& Character)
{
	if (!Has(Character))
	{
		return;
	}
	USkeletalMeshComponent& Mesh = *Character.GetMesh();
	Mesh.SetCollisionObjectType(ECC_Pawn);
	Mesh.SetCollisionResponseToAllChannels(ECR_Ignore);
	for (const ECollisionChannel Channel : EnemyHitChannels)
	{
		Mesh.SetCollisionResponseToChannel(Channel, ECR_Block);
		Character.GetCapsuleComponent()->SetCollisionResponseToChannel(Channel, ECR_Ignore);
	}
	Mesh.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	// The server decides hits: its colliders follow the animation even when nobody sees the body there.
	Mesh.VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

void EnemyHitBodies::Disable(ACharacter& Character)
{
	USkeletalMeshComponent* Mesh = Character.GetMesh();
	if (Mesh && !Mesh->IsAnySimulatingPhysics())
	{
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}
