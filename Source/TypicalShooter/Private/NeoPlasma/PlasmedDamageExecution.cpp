#include "NeoPlasma/PlasmedDamageExecution.h"

#include "AbilitySystemComponent.h"
#include "Engine/HitResult.h"
#include "NeoPlasma/PlasmedEffect.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamageReceiver.h"

void UPlasmedDamageExecution::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	const UPlasmedEffect* Status = Cast<UPlasmedEffect>(Spec.Def);
	const UAbilitySystemComponent* Target = ExecutionParams.GetTargetAbilitySystemComponent();
	AActor* Victim = Target ? Target->GetAvatarActor() : nullptr;
	IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(Victim);
	const UHealthComponent* Health = Victim ? Victim->FindComponentByClass<UHealthComponent>() : nullptr;
	if (!Status || !Receiver || (Health && Health->IsDepleted())) // a dead body takes no hits
	{
		return;
	}
	FShotDamage Damage = Status->GetPeriodDamage();
	Damage.Tags.AddTag(ShootingTags::Damage_Trait_Burning);
	Damage.Instigator = Spec.GetEffectContext().GetOriginalInstigator();
	Receiver->ReceiveShotDamage(Damage, FHitResult(Victim, nullptr, Victim->GetActorLocation(), FVector::UpVector));
}
