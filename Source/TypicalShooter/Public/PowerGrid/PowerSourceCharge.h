// Charges of power sources (power sources R1, R2): what a use of a receiver costs the sources feeding it. Server only.

#pragma once

#include "CoreMinimal.h"

class AActor;
class UInventoryItem;
class UPowerGridComponent;
struct FPowerSourceParams;

namespace PowerSourceCharge
{
	/** Source parameters of an item whose source has charges, nullptr otherwise. */
	TYPICALSHOOTER_API const FPowerSourceParams* FindChargedSource(const UInventoryItem* Item);

	/** A use of Receiver: every working charged source feeding it in Grid pays 1 charge. */
	TYPICALSHOOTER_API void SpendForUse(const UPowerGridComponent& Grid, const UInventoryItem& Receiver);

	/** SpendForUse on Avatar's power grid for the receiver item granting an ability (its spec's source object). */
	TYPICALSHOOTER_API void SpendForUseOf(const AActor* Avatar, const UObject* ReceiverItem);
}
