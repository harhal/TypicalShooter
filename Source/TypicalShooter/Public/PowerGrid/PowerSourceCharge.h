// Charges of power sources and stored charges of receivers (power sources R2, R7, R8): what charging a receiver costs
// the sources feeding it, and the receiver side of a use. Server only.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpecHandle.h"

struct FGameplayAbilityActorInfo;
class UInventoryItem;
class UPowerGridComponent;
class UInventoryComponent;
struct FPowerSourceParams;

namespace PowerSourceCharge
{
	/** Source parameters of an item whose source has charges, nullptr otherwise. */
	TYPICALSHOOTER_API const FPowerSourceParams* FindChargedSource(const UInventoryItem* Item);

	/** Charging Receiver: every working charged source feeding it in Grid pays 1 charge (power sources R8). */
	TYPICALSHOOTER_API void SpendForUse(const UPowerGridComponent& Grid, const UInventoryItem& Receiver);

	/** Fills every source with charges in Inventory up to its capacity (the starting loadout comes paid for, R16). */
	TYPICALSHOOTER_API void FillSources(const UInventoryComponent& Inventory);

	/** The receiver item granting an ability (its spec's source object) holds a stored charge (power sources R7). */
	TYPICALSHOOTER_API bool IsReceiverCharged(const UObject* ReceiverItem);
	/** Spends Amount of the receiver item's stored charge (power sources R10, R11); server only. */
	TYPICALSHOOTER_API void SpendReceiverCharge(const UObject* ReceiverItem, int32 Amount);
	/** Source object of the ability spec Handle of ActorInfo's ability system: the receiver item granting it. */
	TYPICALSHOOTER_API const UObject* FindSpecSourceObject(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo);
}
