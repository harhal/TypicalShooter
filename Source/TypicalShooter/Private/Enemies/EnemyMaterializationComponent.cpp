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
		Receiver->GetProtection().BindWeakLambda(this, [this] { return GetPass() != EMaterializationPass::None; });
		Receiver->GetHitBlockedDelegate().AddUObject(this, &UEnemyMaterializationComponent::HandleHitBlocked);
	}
	Super::BeginPlay();
}

bool UEnemyMaterializationComponent::CanVanish() const
{
	return !GetOwner<AEnemyCharacter>()->IsDead();
}

void UEnemyMaterializationComponent::HandleStarted(const EMaterializationPass Pass)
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
	AEnemyCharacter& Enemy = *GetOwner<AEnemyCharacter>();
	if (!Enemy.HasAuthority() || Pass != EMaterializationPass::Appear)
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

void UEnemyMaterializationComponent::MulticastHitBlocked_Implementation(const FVector_NetQuantize Location, const FVector_NetQuantizeNormal Direction)
{
	OnHitBlocked.Broadcast(Location, Direction);
}
