#include "Animation/CharacterActionAnimComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "GameLoop/GameLoopRules.h"

UCharacterActionAnimComponent::UCharacterActionAnimComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UCharacterActionAnimComponent::BeginPlay()
{
	Super::BeginPlay();
	AttachHeldWeapon();
}

void UCharacterActionAnimComponent::AttachHeldWeapon()
{
	USkeletalMesh* Weapon = AnimSet ? AnimSet->HeldWeaponMesh.Get() : nullptr;
	if (!Weapon || !GameLoopRules::ShowsHeldWeapon(this))
	{
		return;
	}
	TInlineComponentArray<USkeletalMeshComponent*> Meshes(GetOwner());
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	for (USkeletalMeshComponent* Mesh : Meshes)
	{
		if (Mesh->GetSkeletalMeshAsset() == Weapon)
		{
			continue;
		}
		const bool bFirstPerson = Mesh->FirstPersonPrimitiveType == EFirstPersonPrimitiveType::FirstPerson;
		if (!bFirstPerson && !(Character && Mesh == Character->GetMesh()))
		{
			continue;
		}
		USkeletalMeshComponent* Held = NewObject<USkeletalMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Held->SetSkeletalMeshAsset(Weapon);
		Held->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Held->SetupAttachment(Mesh, AnimSet->HeldWeaponSocket);
		// Same view as its hand: the body's copy is hidden from the owner, the arms' copy is seen only by the owner.
		Held->FirstPersonPrimitiveType = Mesh->FirstPersonPrimitiveType;
		Held->SetOwnerNoSee(Mesh->bOwnerNoSee);
		Held->SetOnlyOwnerSee(bFirstPerson);
		Held->SetVisibility(bHeldWeaponShown);
		Held->RegisterComponent();
		HeldWeapons.Add(Held);
	}
}

void UCharacterActionAnimComponent::SetHeldWeaponShown(const bool bShown)
{
	bHeldWeaponShown = bShown;
	for (USkeletalMeshComponent* Held : HeldWeapons)
	{
		Held->SetVisibility(bShown);
	}
}

void UCharacterActionAnimComponent::PlayAction(const FGameplayTag Action)
{
	if (GetOwner()->HasAuthority())
	{
		MulticastPlayAction(Action, false);
	}
}

void UCharacterActionAnimComponent::PlayLocalAction(const FGameplayTag Action)
{
	if (GetOwner()->HasAuthority())
	{
		MulticastPlayAction(Action, false);
		return;
	}
	PlayActionHere(Action);
	ServerPlayAction(Action);
}

void UCharacterActionAnimComponent::ServerPlayAction_Implementation(const FGameplayTag Action)
{
	MulticastPlayAction(Action, true);
}

void UCharacterActionAnimComponent::MulticastPlayAction_Implementation(const FGameplayTag Action, const bool bSkipLocalOwner)
{
	if (bSkipLocalOwner && IsLocallyControlledOwner() && !GetOwner()->HasAuthority())
	{
		return;
	}
	PlayActionHere(Action);
}

void UCharacterActionAnimComponent::PlayActionHere(const FGameplayTag Action)
{
	ActionPlayed.Broadcast(Action);
	TInlineComponentArray<USkeletalMeshComponent*> Meshes(GetOwner());
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	for (USkeletalMeshComponent* Mesh : Meshes)
	{
		if (Mesh->FirstPersonPrimitiveType == EFirstPersonPrimitiveType::FirstPerson)
		{
			PlayOnMesh(*Mesh, Action, ECharacterView::FirstPerson);
		}
		else if (Character && Mesh == Character->GetMesh())
		{
			PlayOnMesh(*Mesh, Action, ECharacterView::ThirdPerson);
		}
	}
}

void UCharacterActionAnimComponent::PlayOnMesh(USkeletalMeshComponent& Mesh, const FGameplayTag Action, const ECharacterView View) const
{
	UAnimMontage* Montage = AnimSet ? AnimSet->FindMontage(Action, View) : nullptr;
	UAnimInstance* AnimInstance = Mesh.GetAnimInstance();
	if (Montage && AnimInstance)
	{
		AnimInstance->Montage_Play(Montage);
	}
}

bool UCharacterActionAnimComponent::IsLocallyControlledOwner() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn && Pawn->IsLocallyControlled();
}
