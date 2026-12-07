// Item fragment of the items power sources refill from (power sources R6): batteries (charged / discharged = the item's
// Charge 1 / 0, so the state replicates and moves with the item) and souls. They take no part in the power grid.

#pragma once

#include "CoreMinimal.h"
#include "ItemFragment.h"
#include "PowerResourceFragment.generated.h"

class UInventoryItem;

UENUM(BlueprintType)
enum class EPowerResourceKind : uint8
{
	/** Taken by the energy converter, which discharges it (R4b). */
	Battery,
	/** Taken by the soul converter, which destroys it (R4c). */
	Soul,
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FPowerResource_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Fragment")
	EPowerResourceKind Kind = EPowerResourceKind::Battery;
};

namespace PowerResource
{
	/** Item is a resource of Kind. */
	TYPICALSHOOTER_API bool IsOfKind(const UInventoryItem* Item, EPowerResourceKind Kind);
	/** Item is a battery with its charge. */
	TYPICALSHOOTER_API bool IsChargedBattery(const UInventoryItem* Item);
}
