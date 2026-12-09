#include "Enemies/Tactics/EnemyStaggerComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/World.h"
#include "Shooting/HealthAttributeSet.h"
#include "TypicalShooter.h"

bool UEnemyStaggerComponent::IsStaggered() const
{
	const UWorld* World = GetWorld();
	return World && Meter.IsStaggered(World->GetTimeSeconds());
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
	const float MaxHealth = Asc->GetNumericAttribute(UHealthAttributeSet::GetMaxHealthAttribute());
	if (Meter.AddDamage(Damage, MaxHealth, GetWorld()->GetTimeSeconds(), Settings))
	{
		StartStagger();
	}
}

void UEnemyStaggerComponent::StartStagger()
{
	if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner()))
	{
		// The attack in progress stops at once (a burst is an active ability).
		Enemy->SetFiring(false);
		if (UAbilitySystemComponent* Asc = Enemy->GetAbilitySystemComponent())
		{
			Asc->CancelAllAbilities();
		}
	}
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: staggered for %.2f s"), *GetNameSafe(GetOwner()), Settings.Duration);
	StaggeredDelegate.Broadcast();
}
