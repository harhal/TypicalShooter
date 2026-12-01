// Clips of the power sources in the owner's inventory (power grid R9, R9b-R9d): a source needing ammo reserves up to its
// capacity from the owner's reserve (UAmmoAttributeSet) when it enters the inventory and returns the rest when it
// leaves; every use of a receiver costs the ammo sources feeding it (R9b); after an idle period the clip refills (R9c).
// Server only; needs an ASC with ammo reserves.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "SourceAmmoComponent.generated.h"

class UAbilitySystemComponent;
class UInventoryComponent;
class UInventoryItem;
struct FHhAxialCoord;

UCLASS(ClassGroup = (PowerGrid), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API USourceAmmoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USourceAmmoComponent();

	/** A receiver was used (one shot of its ability): every working ammo source feeding it pays its cost (R9b). */
	void ReportUse(const UInventoryItem* Receiver);

	/** ReportUse on Avatar's component, if any, for the receiver item granting an ability (its spec's source object). */
	static void ReportUseOf(const AActor* Avatar, const UObject* ReceiverItem);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleItemAdded(const UInventoryItem* Item, const FHhAxialCoord& Location);
	void HandleItemRemoved(const UInventoryItem* Item);
	/** Tops Item's clip up to its capacity from the reserve (as much as there is); no-op for other items. */
	void Refill(UInventoryItem* Item) const;
	/** (Re)starts Item's idle period: after RechargeDelay without uses the clip is topped up, repeatedly until full (R9c). */
	void RestartRecharge(UInventoryItem* Item);
	void StopRecharge(const UInventoryItem* Item);

	static constexpr float MinRechargeDelay = 0.01f;

	TWeakObjectPtr<UInventoryComponent> Inventory;
	TWeakObjectPtr<UAbilitySystemComponent> Asc;
	FDelegateHandle AddedHandle;
	FDelegateHandle RemovedHandle;
	TMap<TObjectKey<UInventoryItem>, FTimerHandle> RechargeTimers;
};
