#include "Animation/DeathRagdollComponent.h"

#include "Animation/DeathRagdoll.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthComponent.h"

UDeathRagdollComponent::UDeathRagdollComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UDeathRagdollComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UDeathRagdollComponent, State);
}

void UDeathRagdollComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	if (UGasDamageReceiverComponent* Receiver = GetOwner()->FindComponentByClass<UGasDamageReceiverComponent>())
	{
		Receiver->GetDamageReceivedDelegate().AddUObject(this, &UDeathRagdollComponent::OnDamageReceived);
	}
	if (UHealthComponent* Health = GetOwner()->FindComponentByClass<UHealthComponent>())
	{
		Health->GetDepletedDelegate().AddUObject(this, &UDeathRagdollComponent::StartRagdoll);
	}
}

void UDeathRagdollComponent::OnDamageReceived(const FShotDamage& Damage, const FHitResult& Hit)
{
	LastPushDirection = DeathRagdoll::PushDirection(Hit);
}

void UDeathRagdollComponent::StartRagdoll()
{
	if (!bRagdollOnDeath || State.bActive || !GetOwner()->HasAuthority())
	{
		return;
	}
	State.bActive = true;
	State.Impulse = LastPushDirection * ImpulseSpeed;
	GetOwner()->ForceNetUpdate();
	ApplyRagdoll();
}

void UDeathRagdollComponent::OnRep_State()
{
	if (State.bActive)
	{
		ApplyRagdoll();
	}
}

void UDeathRagdollComponent::ApplyRagdoll()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (bApplied || !Mesh)
	{
		return;
	}
	bApplied = true;
	Character->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCollisionProfileName(RagdollProfile);
	Mesh->SetAllBodiesSimulatePhysics(true);
	Mesh->SetSimulatePhysics(true);
	Mesh->WakeAllRigidBodies();
	if (!State.Impulse.IsNearlyZero())
	{
		Mesh->AddImpulseToAllBodiesBelow(State.Impulse, NAME_None, true, true);
	}
}
