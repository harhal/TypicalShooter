#include "Stats/CharacterStatsStatusComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Shooting/HealthAttributeSet.h"
#include "Stats/CharacterStats.h"
#include "Stats/CharacterStatsAttributeSet.h"

void UCharacterStatsStatusComponent::BeginPlay()
{
	Super::BeginPlay();
	Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!Asc)
	{
		return;
	}
	for (const FGameplayAttribute& Attribute : {UHealthAttributeSet::GetHealthAttribute(), UHealthAttributeSet::GetMaxHealthAttribute(),
		UCharacterStatsAttributeSet::GetArmorAttribute()})
	{
		Asc->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(this, &UCharacterStatsStatusComponent::HandleAttributeChanged);
	}
	// On a client the replicated values may have arrived before these listeners.
	ChangedDelegate.Broadcast();
}

void UCharacterStatsStatusComponent::HandleAttributeChanged(const FOnAttributeChangeData& Data)
{
	ChangedDelegate.Broadcast();
}

FCharacterSheet UCharacterStatsStatusComponent::GetCharacterSheet() const
{
	FCharacterSheet Sheet;
	if (Asc)
	{
		Sheet.Health = {Asc->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute()),
			Asc->GetNumericAttribute(UHealthAttributeSet::GetMaxHealthAttribute())};
		Sheet.Armor = CharacterStats::GetArmor(*Asc);
	}
	return Sheet;
}
