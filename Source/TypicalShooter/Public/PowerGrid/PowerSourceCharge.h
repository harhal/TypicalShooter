// Charges of power sources (power sources R1, R2): what a use of a receiver costs the sources feeding it. Server only.

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpecHandle.h"

struct FGameplayAbilityActorInfo;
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

	/** The receiver item granting an ability (its spec's source object) holds a stored charge (power sources R7). */
	TYPICALSHOOTER_API bool IsReceiverCharged(const UObject* ReceiverItem);
	/** Spends Amount of the receiver item's stored charge (power sources R10, R11); server only. */
	TYPICALSHOOTER_API void SpendReceiverCharge(const UObject* ReceiverItem, int32 Amount);
	/** Source object of the ability spec Handle of ActorInfo's ability system: the receiver item granting it. */
	TYPICALSHOOTER_API const UObject* FindSpecSourceObject(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo);
}
