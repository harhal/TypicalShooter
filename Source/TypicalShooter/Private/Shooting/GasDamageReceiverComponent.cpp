#include "Shooting/GasDamageReceiverComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Shooting/IncomingDamage.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageEffect.h"

UGasDamageReceiverComponent::UGasDamageReceiverComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	DamageEffect = UShotDamageEffect::StaticClass();
}

void UGasDamageReceiverComponent::ReceiveShotDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	const AActor* Owner = GetOwner();
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	if (!Owner || !Owner->HasAuthority() || !Asc || !DamageEffect)
	{
		return;
	}
	DamageReceived.Broadcast(Damage, Hit);

	FGameplayEffectContextHandle Context = Asc->MakeEffectContext();
	Context.AddInstigator(Damage.Instigator.Get(), Damage.Instigator.Get());
	Context.AddHitResult(Hit);

	const FGameplayEffectSpecHandle Spec = Asc->MakeOutgoingSpec(DamageEffect, 1.f, Context);
	if (!Spec.IsValid())
	{
		return;
	}
	FShotDamage Scaled = Damage;
	Scaled.Scale(GetIncomingScale());
	const FShotDamage Taken = IncomingDamage::Mitigate(Scaled, *Asc);
	for (const FGameplayTag& Type : ShootingTags::GetDamageTypes())
	{
		Spec.Data->SetSetByCallerMagnitude(Type, FMath::Max(0.f, Taken.Get(Type)));
	}
	Asc->ApplyGameplayEffectSpecToSelf(*Spec.Data);
}

void UGasDamageReceiverComponent::SetIncomingScale(const UObject* Source, const float Scale)
{
	IncomingScales.Add(TObjectKey<UObject>(Source), FMath::Max(Scale, 0.f));
}

void UGasDamageReceiverComponent::ClearIncomingScale(const UObject* Source)
{
	IncomingScales.Remove(TObjectKey<UObject>(Source));
}

float UGasDamageReceiverComponent::GetIncomingScale() const
{
	float Scale = 1.f;
	for (const TPair<TObjectKey<UObject>, float>& Entry : IncomingScales)
	{
		Scale *= Entry.Value;
	}
	return Scale;
}