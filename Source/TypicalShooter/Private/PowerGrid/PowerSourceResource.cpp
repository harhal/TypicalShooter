#include "PowerGrid/PowerSourceResource.h"

#include "AbilitySystemComponent.h"
#include "PowerGrid/PowerGridFragment.h"
#include "Shooting/HealthAttributeSet.h"

bool PowerSourceResource::TryTakeHealth(UAbilitySystemComponent& Asc, const float HealthCostPercent)
{
	const FGameplayAttribute Health = UHealthAttributeSet::GetHealthAttribute();
	if (!Asc.HasAttributeSetForAttribute(Health))
	{
		return false;
	}
	// Straight off the health, past shield and armor.
	const float Cost = Asc.GetNumericAttribute(UHealthAttributeSet::GetMaxHealthAttribute()) * HealthCostPercent / 100.f;
	const float Left = Asc.GetNumericAttributeBase(Health) - Cost;
	if (Left <= 0.f)
	{
		return false;
	}
	Asc.SetNumericAttributeBase(Health, Left);
	return true;
}

bool PowerSourceResource::TryTake(const FPowerSourceParams& Source, UAbilitySystemComponent* Asc, UInventoryComponent& Inventory)
{
	switch (Source.Refill)
	{
	case EPowerSourceRefill::Pain:
		return Asc && TryTakeHealth(*Asc, Source.HealthCostPercent);
	default:
		return false;
	}
}
