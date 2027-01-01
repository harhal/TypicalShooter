#include "Enemies/Tactics/EnemyStaggerComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AIController.h"
#include "Enemies/Abilities/EnemyStaggerEffect.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyPhasesComponent.h"
#include "Engine/World.h"
#include "Push/PushableComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "TypicalShooter.h"

bool UEnemyStaggerComponent::IsStaggered() const
{
	const UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	return Asc && Asc->HasMatchingGameplayTag(EnemyTags::State_Staggered);
}

bool UEnemyStaggerComponent::IsStunned() const
{
	const UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	return Asc && Asc->HasMatchingGameplayTag(EnemyTags::State_Stunned);
}

void UEnemyStaggerComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	if (UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()))
	{
		Asc->GetGameplayAttributeValueChangeDelegate(UHealthAttributeSet::GetHealthAttribute())
			.AddUObject(this, &UEnemyStaggerComponent::OnHealthChanged);
		Asc->RegisterGameplayTagEvent(EnemyTags::State_Stunned).AddUObject(this, &UEnemyStaggerComponent::HandleStunned);
	}
	if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner()))
	{
		Enemy->GetPushable()->GetStunnedDelegate().AddUObject(this, &UEnemyStaggerComponent::Stun);
		Enemy->GetPushable()->StunTimeScale.BindWeakLambda(Enemy, [Enemy] { return UEnemyPhasesComponent::Of(Enemy).StunScale; });
		Enemy->GetDiedDelegate().AddUObject(this, &UEnemyStaggerComponent::EndStun);
	}
}

void UEnemyStaggerComponent::OnHealthChanged(const FOnAttributeChangeData& Data)
{
	const AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner());
	const UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!Enemy || Enemy->IsDead() || !Asc)
	{
		return;
	}
	const float Damage = Data.OldValue - Data.NewValue;
	if (Damage > 0.f)
	{
		LastDamageTime = GetWorld()->GetTimeSeconds();
	}
	if (IsStunned())
	{
		return;
	}
	const float MaxHealth = Asc->GetNumericAttribute(UHealthAttributeSet::GetMaxHealthAttribute());
	if (Meter.AddDamage(Damage, MaxHealth, GetWorld()->GetTimeSeconds(), Settings))
	{
		Stagger(Settings.Duration);
	}
}

void UEnemyStaggerComponent::Stagger(const float Duration)
{
	Apply(Duration);
}

void UEnemyStaggerComponent::Stun(const float Duration)
{
	Apply(Duration, FGameplayTagContainer(EnemyTags::State_Stunned));
}

void UEnemyStaggerComponent::HandleStunned(const FGameplayTag Tag, const int32 Count)
{
	AEnemyCharacter* Enemy = CastChecked<AEnemyCharacter>(GetOwner());
	Enemy->HoldFacing(Count > 0);
	// At once, not when its tree looks next.
	AAIController* Controller = Cast<AAIController>(Enemy->GetController());
	if (Controller && Count > 0)
	{
		Controller->StopMovement();
	}
}

void UEnemyStaggerComponent::EndStun(AEnemyCharacter* Dead)
{
	Dead->GetPushable()->ResetStun();
	Dead->GetAbilitySystemComponent()->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(EnemyTags::State_Stunned));
}

void UEnemyStaggerComponent::Apply(const float Duration, const FGameplayTagContainer& Extra)
{
	if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner()))
	{
		// The attack in progress stops at once (a burst is an active ability).
		Enemy->StopAttack();
		if (UAbilitySystemComponent* Asc = Enemy->GetAbilitySystemComponent())
		{
			Asc->CancelAllAbilities();
			const FGameplayEffectSpecHandle Spec = Asc->MakeOutgoingSpec(UEnemyStaggerEffect::StaticClass(), Enemy->GetEnemyLevel(), Asc->MakeEffectContext());
			Spec.Data->SetSetByCallerMagnitude(EnemyTags::Data_Duration, Duration);
			Spec.Data->DynamicGrantedTags.AppendTags(Extra);
			Asc->ApplyGameplayEffectSpecToSelf(*Spec.Data);
		}
	}
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: staggered for %.2f s"), *GetNameSafe(GetOwner()), Duration);
	StaggeredDelegate.Broadcast();
}
