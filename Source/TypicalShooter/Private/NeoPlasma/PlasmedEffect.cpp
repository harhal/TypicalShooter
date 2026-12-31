#include "NeoPlasma/PlasmedEffect.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "Misc/DataValidation.h"
#include "NeoPlasma/NeoPlasmaTags.h"
#include "NeoPlasma/PlasmedDamageExecution.h"

UPlasmedEffect::UPlasmedEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	bExecutePeriodicEffectOnApplication = false;

	// One status whoever gives it: the next one starts the duration anew, the burning goes on in its own time.
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	StackingType = EGameplayEffectStackingType::AggregateByTarget;
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
	StackLimitCount = 1;
	StackDurationRefreshPolicy = EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication;
	StackPeriodResetPolicy = EGameplayEffectStackingPeriodPolicy::NeverReset;

	UTargetTagsGameplayEffectComponent* Tags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("Tags"));
	GEComponents.Add(Tags);
	FInheritedTagContainer Granted;
	Granted.AddTag(NeoPlasmaTags::State_Plasmed);
	Tags->SetAndApplyTargetTagChanges(Granted);

	Executions.AddDefaulted_GetRef().CalculationClass = UPlasmedDamageExecution::StaticClass();
}

FShotDamage UPlasmedEffect::GetPeriodDamage() const
{
	FShotDamage Damage = DamagePerSecond;
	Damage.Scale(GetPeriod());
	return Damage;
}

float UPlasmedEffect::GetDuration() const
{
	float Duration = 0.f;
	DurationMagnitude.GetStaticMagnitudeIfPossible(1.f, Duration);
	return Duration;
}

void UPlasmedEffect::Give(AActor& Actor, const TSubclassOf<UPlasmedEffect> Status, AActor* Source)
{
	UAbilitySystemComponent* Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(&Actor);
	if (!Asc || !Status)
	{
		return;
	}
	FGameplayEffectContextHandle Context = Asc->MakeEffectContext();
	Context.AddInstigator(Source, Source);
	Asc->ApplyGameplayEffectToSelf(Status.GetDefaultObject(), 1.f, Context);
}

#if WITH_EDITOR
EDataValidationResult UPlasmedEffect::IsDataValid(FDataValidationContext& Context) const
{
	if (GetClass()->HasAnyClassFlags(CLASS_Abstract)) // its numbers are the blueprint's
	{
		return Super::IsDataValid(Context);
	}
	if (GetDuration() <= 0.f)
	{
		Context.AddError(INVTEXT("The status does not last: Duration Magnitude."));
	}
	if (!GetPeriodDamage().HasDamage())
	{
		Context.AddError(INVTEXT("The status does not burn: Period, Damage Per Second."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
