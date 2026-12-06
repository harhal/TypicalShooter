// Stored charges of the receivers (power sources R7, R8): after every power grid change, an uncharged receiver working
// in its slot (powered with its required power) charges, every working charged source feeding it paying 1 charge. The
// stored charge is the receiver item's Charge. Server only.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ReceiverChargeComponent.generated.h"

class UInventoryItem;
class UPowerGridComponent;
struct FPowerReceiverParams;

UCLASS(ClassGroup = (PowerGrid), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UReceiverChargeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UReceiverChargeComponent();

	/** Charge of a fully charged receiver (R7). */
	static int32 GetFullCharge(const FPowerReceiverParams& Receiver);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleGridChanged(UPowerGridComponent* Grid);
	/** Charges every uncharged receiver working in its slot. */
	void ChargeReceivers();
	void Charge(UPowerGridComponent& Grid, UInventoryItem& Receiver);

	TWeakObjectPtr<UPowerGridComponent> PowerGrid;
	FDelegateHandle GridChangedHandle;
	/** Charging changes charges, which re-solves the grid and calls back. */
	bool bCharging = false;
};
