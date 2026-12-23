#include "PowerGrid/PowerSourceResource.h"

#include "AbilitySystemComponent.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "Math/UnitConversion.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "Shooting/HealthAttributeSet.h"

bool PowerSourceResource::TryTakeHealth(UAbilitySystemComponent& Asc, const float HealthCostPercent)
{
	const FGameplayAttribute Health = UHealthAttributeSet::GetHealthAttribute();
	if (!Asc.HasAttributeSetForAttribute(Health))
	{
		return false;
	}
	// Straight off the health, past shield and armor.
	const float Cost = Asc.GetNumericAttribute(UHealthAttributeSet::GetMaxHealthAttribute()) 
		* FUnitConversion::Convert(HealthCostPercent, EUnit::Percentage, EUnit::Multiplier);
	const float Left = Asc.GetNumericAttributeBase(Health) - Cost;
	if (Left <= 0.f)
	{
		return false;
	}
	Asc.SetNumericAttributeBase(Health, Left);
	return true;
}

TArray<UInventoryItem*> PowerSourceResource::FindItems(const UInventoryComponent& Inventory, const EPowerSourceRefill Refill, const int32 Count)
{
	TArray<UInventoryItem*> Found;
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Inventory.GetPlacedItems())
	{
		const bool bFits = Refill == EPowerSourceRefill::Battery ? PowerResource::IsChargedBattery(Placed.Key)
			: Refill == EPowerSourceRefill::Soul && PowerResource::IsOfKind(Placed.Key, EPowerResourceKind::Soul);
		if (bFits && Found.Num() < Count)
		{
			Found.Add(Placed.Key);
		}
	}
	return Found;
}

bool PowerSourceResource::TryTakeItems(UInventoryComponent& Inventory, const EPowerSourceRefill Refill, const int32 Count)
{
	const TArray<UInventoryItem*> Taken = FindItems(Inventory, Refill, FMath::Max(1, Count));
	if (Taken.Num() < FMath::Max(1, Count))
	{
		return false;
	}
	UInventoryComponent::FScopedLayoutBatch Batch(&Inventory); // the souls go in one layout event
	for (UInventoryItem* Item : Taken)
	{
		if (Refill == EPowerSourceRefill::Battery)
		{
			Item->SetCharge(0); // the battery stays, discharged (R4b)
		}
		else
		{
			Inventory.RemoveItem(Item); // the soul is consumed (R4c)
		}
	}
	return true;
}

bool PowerSourceResource::TryTake(const FPowerSourceParams& Source, UAbilitySystemComponent* Asc, UInventoryComponent& Inventory)
{
	switch (Source.Refill)
	{
	case EPowerSourceRefill::Pain:
		return Asc && TryTakeHealth(*Asc, Source.HealthCostPercent);
	case EPowerSourceRefill::Battery:
	case EPowerSourceRefill::Soul:
		return TryTakeItems(Inventory, Source.Refill, Source.ItemsPerRefill);
	default:
		return false;
	}
}
