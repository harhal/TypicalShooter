#include "Enemies/Types/EnemyBodyHitsComponent.h"

#include "Animation/DeathRagdoll.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/ShotDamage.h"

UEnemyBodyHitsComponent::UEnemyBodyHitsComponent()
{
	SetIsReplicatedByDefault(true);
}

void UEnemyBodyHitsComponent::BeginPlay()
{
	Super::BeginPlay();
	if (USkeletalMeshComponent* Mesh = HitLayer ? GetOwner()->FindComponentByClass<USkeletalMeshComponent>() : nullptr)
	{
		Mesh->SetOverridePostProcessAnimBP(HitLayer);
	}
	UGasDamageReceiverComponent* Receiver = GetOwner()->FindComponentByClass<UGasDamageReceiverComponent>();
	if (Receiver && GetOwner()->HasAuthority())
	{
		Receiver->GetDamageReceivedDelegate().AddUObject(this, &UEnemyBodyHitsComponent::HandleDamage);
	}
}

void UEnemyBodyHitsComponent::HandleDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	const FVector Direction = DeathRagdoll::PushDirection(Hit);
	if (!Direction.IsZero())
	{
		MulticastHit(Direction, Damage.GetTotal());
	}
}

void UEnemyBodyHitsComponent::MulticastHit_Implementation(const FVector_NetQuantizeNormal Direction, const float Damage)
{
	OnHit.Broadcast(GetOwner()->GetActorRotation().UnrotateVector(Direction), Damage);
}
