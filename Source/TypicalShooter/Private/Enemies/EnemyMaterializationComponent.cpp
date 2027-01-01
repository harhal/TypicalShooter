#include "Enemies/EnemyMaterializationComponent.h"

#include "AbilitySystemComponent.h"
#include "Animation/DeathRagdoll.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyInvulnerableEffect.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/HitResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/GasDamageReceiverComponent.h"

void UEnemyMaterializationComponent::BeginPlay()
{
	// On every machine: the shot asks on its own one whether it flies on.
	if (UGasDamageReceiverComponent* Receiver = GetOwner()->FindComponentByClass<UGasDamageReceiverComponent>())
	{
		Receiver->GetProtection().BindWeakLambda(this, [this] { return IsHeld(); });
		Receiver->GetHitBlockedDelegate().AddUObject(this, &UEnemyMaterializationComponent::HandleHitBlocked);
	}
	Super::BeginPlay();
}

bool UEnemyMaterializationComponent::CanVanish() const
{
	return !GetOwner<AEnemyCharacter>()->IsDead();
}

void UEnemyMaterializationComponent::RideIn(UMaterializationComponent* NewCarrier)
{
	if (Carrier == NewCarrier)
	{
		return;
	}
	const bool bWasHeld = IsHeld();
	if (Carrier.IsValid())
	{
		Carrier->OnDone.RemoveDynamic(this, &UEnemyMaterializationComponent::HandleCarrierDone);
	}
	Carrier = NewCarrier;
	if (NewCarrier)
	{
		NewCarrier->OnDone.AddUniqueDynamic(this, &UEnemyMaterializationComponent::HandleCarrierDone);
	}
	if (IsHeld() && !bWasHeld)
	{
		Hold();
	}
	else if (bWasHeld && !IsHeld())
	{
		Release();
	}
}

void UEnemyMaterializationComponent::HandleCarrierDone(const EMaterializationPass Pass)
{
	if (Pass == EMaterializationPass::Appear)
	{
		Release();
	}
}

void UEnemyMaterializationComponent::HandleStarted(const EMaterializationPass Pass)
{
	Hold();
}

void UEnemyMaterializationComponent::Hold()
{
	AEnemyCharacter& Enemy = *GetOwner<AEnemyCharacter>();
	if (!Enemy.HasAuthority())
	{
		return;
	}
	UAbilitySystemComponent& Gas = *Enemy.GetAbilitySystemComponent();
	Invulnerable = Gas.ApplyGameplayEffectToSelf(GetDefault<UEnemyInvulnerableEffect>(), Enemy.GetEnemyLevel(), Gas.MakeEffectContext());
	Enemy.StopAttack();
	Enemy.GetAbilities()->EndAll();
	Gas.CancelAllAbilities();
	Enemy.GetCharacterMovement()->StopMovementImmediately();
	if (AEnemyAIController* Controller = Enemy.GetController<AEnemyAIController>())
	{
		Controller->StopBehavior();
	}
}

void UEnemyMaterializationComponent::HandleDone(const EMaterializationPass Pass)
{
	if (Pass == EMaterializationPass::Appear)
	{
		Release();
	}
}

void UEnemyMaterializationComponent::Release()
{
	AEnemyCharacter& Enemy = *GetOwner<AEnemyCharacter>();
	if (!Enemy.HasAuthority())
	{
		return;
	}
	Enemy.GetAbilitySystemComponent()->RemoveActiveGameplayEffect(Invulnerable);
	if (AEnemyAIController* Controller = Enemy.GetController<AEnemyAIController>())
	{
		Controller->StartBehavior();
	}
}

void UEnemyMaterializationComponent::HandleHitBlocked(const FShotDamage& Damage, const FHitResult& Hit)
{
	MulticastHitBlocked(Hit.ImpactPoint, DeathRagdoll::PushDirection(Hit));
}
