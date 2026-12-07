#include "PowerGrid/PowerSourceStatus.h"

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerSourceCharge.h"
#include "PowerGrid/PowerSourceRefillComponent.h"

#define LOCTEXT_NAMESPACE "PowerSourceStatus"

namespace PowerSourceStatusPrivate
{
	FPowerSourceStatus Make(const UInventoryItem& Item, const FPowerSourceParams& Source, const UPowerSourceRefillComponent* Refill)
	{
		FPowerSourceStatus Status;
		Status.Name = Item.GetItemName();
		Status.Refill = Source.Refill;
		Status.Charge = Item.GetCharge();
		Status.Capacity = Source.Capacity;
		if (const FPowerSourceRefill* Running = Refill ? Refill->FindRefill(&Item) : nullptr)
		{
			Status.State = EPowerSourceState::Refilling;
			const float Left = FMath::Max(static_cast<float>(Running->EndTime - Refill->GetServerTime()), 0.f);
			Status.Fraction = Running->Duration > 0.f ? FMath::Clamp(1.f - Left / Running->Duration, 0.f, 1.f) : 1.f;
			Status.FillRate = Running->Duration > 0.f ? 1.f / Running->Duration : 0.f;
			return Status;
		}
		Status.State = Status.Charge > 0 ? EPowerSourceState::Ready : EPowerSourceState::Waiting;
		Status.Fraction = Status.Capacity > 0 ? FMath::Clamp(static_cast<float>(Status.Charge) / Status.Capacity, 0.f, 1.f) : 0.f;
		return Status;
	}
}

TArray<FPowerSourceStatus> PowerSourceStatus::Build(const UInventoryComponent& Inventory, const UPowerSourceRefillComponent* Refill)
{
	TArray<FPowerSourceStatus> Result;
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Inventory.GetPlacedItems())
	{
		if (const FPowerSourceParams* Source = PowerSourceCharge::FindChargedSource(Placed.Key))
		{
			Result.Add(PowerSourceStatusPrivate::Make(*Placed.Key, *Source, Refill));
		}
	}
	return Result;
}

FText PowerSourceStatus::DescribeLack(const EPowerSourceRefill Refill)
{
	switch (Refill)
	{
	case EPowerSourceRefill::Pain: return LOCTEXT("NoHealth", "NO HEALTH");
	case EPowerSourceRefill::Battery: return LOCTEXT("NoBatteries", "NO BATTERIES");
	case EPowerSourceRefill::Soul: return LOCTEXT("NoSouls", "NO SOULS");
	default: return LOCTEXT("Empty", "EMPTY");
	}
}

#undef LOCTEXT_NAMESPACE
