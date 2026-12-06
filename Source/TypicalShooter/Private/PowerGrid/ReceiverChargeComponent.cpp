#include "PowerGrid/ReceiverChargeComponent.h"

#include "InventoryItem.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerSourceCharge.h"

UReceiverChargeComponent::UReceiverChargeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 UReceiverChargeComponent::GetFullCharge(const FPowerReceiverParams& Receiver)
{
	return 1;
}

void UReceiverChargeComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	UPowerGridComponent* Grid = Owner ? Owner->FindComponentByClass<UPowerGridComponent>() : nullptr;
	if (!Grid || !Owner->HasAuthority())
	{
		return;
	}
	PowerGrid = Grid;
	GridChangedHandle = Grid->GetPowerGridChangedDelegate().AddUObject(this, &ThisClass::HandleGridChanged);
	ChargeReceivers();
}

void UReceiverChargeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPowerGridComponent* Grid = PowerGrid.Get())
	{
		Grid->GetPowerGridChangedDelegate().Remove(GridChangedHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void UReceiverChargeComponent::HandleGridChanged(UPowerGridComponent* Grid)
{
	ChargeReceivers();
}

void UReceiverChargeComponent::ChargeReceivers()
{
	UPowerGridComponent* Grid = PowerGrid.Get();
	if (!Grid || bCharging)
	{
		return;
	}
	TGuardValue<bool> Guard(bCharging, true);
	for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
	{
		// Re-read per slot: charging one receiver may switch sources off for the next.
		if (UInventoryItem* Receiver = Grid->GetActiveReceiver(Slot); Receiver && Receiver->GetCharge() <= 0)
		{
			Charge(*Grid, *Receiver);
		}
	}
}

void UReceiverChargeComponent::Charge(UPowerGridComponent& Grid, UInventoryItem& Receiver)
{
	const FPowerReceiverParams* Params = FPowerReceiverParams::Find(&Receiver);
	if (!Params)
	{
		return;
	}
	// Charged first, so the grid changes caused by the payment never charge it twice; every feeding source pays 1 (R8).
	Receiver.SetCharge(GetFullCharge(*Params));
	PowerSourceCharge::SpendForUse(Grid, Receiver);
}
