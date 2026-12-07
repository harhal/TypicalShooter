// HUD state of the power sources (power sources R13): one entry per source with charges in an inventory, in placement
// order - its name, refill kind, charges / capacity and whether it works, refills (with progress) or waits for its
// resource. Computed the same on the server and on clients from replicated state.

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/PowerGridFragment.h"

class UInventoryComponent;
class UPowerSourceRefillComponent;

enum class EPowerSourceState : uint8
{
	/** Has charges: works. */
	Ready,
	/** Took its resource, off until the refill time is over. */
	Refilling,
	/** Empty and lacking its resource (or never refilling): off. */
	Waiting,
};

struct FPowerSourceStatus
{
	FText Name;
	EPowerSourceRefill Refill = EPowerSourceRefill::None;
	EPowerSourceState State = EPowerSourceState::Ready;
	int32 Charge = 0;
	int32 Capacity = 0;
	/** Bar fill 0..1: charges / capacity, or the elapsed part of a refill. */
	float Fraction = 0.f;
	/** Fill change per second, so a view can advance the bar between updates: 1 / refill time while refilling, else 0. */
	float FillRate = 0.f;
};

namespace PowerSourceStatus
{
	/** Every source with charges in Inventory; Refill (may be null) tells the running refills apart. */
	TYPICALSHOOTER_API TArray<FPowerSourceStatus> Build(const UInventoryComponent& Inventory, const UPowerSourceRefillComponent* Refill);

	/** What a waiting source lacks: "NO HEALTH" / "NO BATTERIES" / "NO SOULS"; "EMPTY" without a refill kind. */
	TYPICALSHOOTER_API FText DescribeLack(EPowerSourceRefill Refill);
}
