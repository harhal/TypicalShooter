#include "GameLoop/PlayerLifeComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Animation/DeathRagdollComponent.h"
#include "Carry/HandsComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/RunSession.h"
#include "GameLoop/RunSession.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/HealthComponent.h"
#include "TypicalShooter.h"

UPlayerLifeComponent::UPlayerLifeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UPlayerLifeComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UPlayerLifeComponent, bDead);
	DOREPLIFETIME(UPlayerLifeComponent, bMortal);
}

UPlayerLifeComponent* UPlayerLifeComponent::Find(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UPlayerLifeComponent>() : nullptr;
}

void UPlayerLifeComponent::BeginPlay()
{
	Super::BeginPlay();
	UHealthComponent* Health = FindHealth();
	if (Health && GetOwner()->HasAuthority())
	{
		bRefillWhenImmortal = Health->bRefillWhenDepleted;
		Health->GetDepletedDelegate().AddUObject(this, &UPlayerLifeComponent::OnHealthDepleted);
		ApplyMortality();
	}
	if (URunSession* Session = GetOwner()->HasAuthority() ? URunSession::Get(this) : nullptr)
	{
		Session->RegisterLife(*this);
	}
}

void UPlayerLifeComponent::SetMortal(const bool bInMortal)
{
	bMortal = bInMortal;
	if (HasBegunPlay())
	{
		ApplyMortality();
	}
}

void UPlayerLifeComponent::ApplyMortality() const
{
	if (UHealthComponent* Health = FindHealth())
	{
		Health->bRefillWhenDepleted = !bMortal && bRefillWhenImmortal;
	}
}

void UPlayerLifeComponent::OnHealthDepleted()
{
	if (bMortal)
	{
		Die();
	}
}

void UPlayerLifeComponent::Die()
{
	if (bDead)
	{
		return;
	}
	bDead = true;
	UE_LOG(LogTypicalShooter, Log, TEXT("%s died"), *GetNameSafe(GetOwner()));
	if (UHandsComponent* Hands = UHandsComponent::Find(GetOwner()))
	{
		Hands->Drop();
	}
	if (UDeathRagdollComponent* Ragdoll = GetOwner()->FindComponentByClass<UDeathRagdollComponent>(); Ragdoll && !Ragdoll->IsRagdolling())
	{
		Ragdoll->StartRagdoll();
	}
	ApplyDeath();
}

void UPlayerLifeComponent::OnRep_Dead()
{
	if (bDead)
	{
		ApplyDeath();
	}
}

void UPlayerLifeComponent::ApplyDeath()
{
	if (bDeathApplied)
	{
		return;
	}
	bDeathApplied = true;
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Character->GetCharacterMovement()->DisableMovement();
	}
	if (UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()))
	{
		Asc->CancelAllAbilities();
	}
	if (APawn* Pawn = Cast<APawn>(GetOwner()); Pawn && Pawn->IsLocallyControlled())
	{
		Pawn->DisableInput(Cast<APlayerController>(Pawn->GetController()));
	}
	DiedDelegate.Broadcast(*this);
}

UHealthComponent* UPlayerLifeComponent::FindHealth() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UHealthComponent>() : nullptr;
}
