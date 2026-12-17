#include "Stats/CharacterStatsStatusComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Shooting/HealthAttributeSet.h"
#include "Stats/CharacterStats.h"

void UCharacterStatsStatusComponent::BeginPlay()
{
	Super::BeginPlay();
	Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!Asc)
	{
		return;
	}
	TArray<FGameplayAttribute> Attributes = {UHealthAttributeSet::GetHealthAttribute(), UHealthAttributeSet::GetMaxHealthAttribute()};
	for (int32 Index = 0; Index < static_cast<int32>(ECharacterStat::Count); ++Index)
	{
		Attributes.Add(UCharacterStatsAttributeSet::GetAttribute(static_cast<ECharacterStat>(Index)));
	}
	for (const FGameplayAttribute& Attribute : Attributes)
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
		for (int32 Index = 0; Index < Sheet.Stats.Num(); ++Index)
		{
			Sheet.Stats[Index] = CharacterStats::Get(*Asc, static_cast<ECharacterStat>(Index));
		}
	}
	return Sheet;
}
