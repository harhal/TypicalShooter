#include "PowerGrid/ReceiverChargeComponent.h"

#include "InventoryItem.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerSourceCharge.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "Shield/ShieldComponent.h"
#include "TimerManager.h"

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
	if (UReceiverCooldownsComponent* CooldownsPtr = Owner->FindComponentByClass<UReceiverCooldownsComponent>())
	{
		Cooldowns = CooldownsPtr;
		CooldownsChangedHandle = CooldownsPtr->GetChangedDelegate().AddUObject(this, &ThisClass::HandleCooldownsChanged);
	}
	Shield = Owner->FindComponentByClass<UShieldComponent>();
	ChargeReceivers();
}

void UReceiverChargeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPowerGridComponent* Grid = PowerGrid.Get())
	{
		Grid->GetPowerGridChangedDelegate().Remove(GridChangedHandle);
	}
	if (UReceiverCooldownsComponent* CooldownsPtr = Cooldowns.Get())
	{
		CooldownsPtr->GetChangedDelegate().Remove(CooldownsChangedHandle);
	}
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CooldownEndTimer);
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
		if (UInventoryItem* Receiver = Grid->GetActiveReceiver(Slot); Receiver && Receiver->GetCharge() <= 0 && IsSlotIdle(Slot))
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

bool UReceiverChargeComponent::IsSlotIdle(const EReceiverSlot Slot) const
{
	// Not while the slot cools down, nor while the shield it raised is still up (power sources R8, R11).
	const UReceiverCooldownsComponent* CooldownsPtr = Cooldowns.Get();
	const UShieldComponent* ShieldPtr = Shield.Get();
	return (!CooldownsPtr || CooldownsPtr->IsReady(Slot)) && !(Slot == EReceiverSlot::Shield && ShieldPtr && ShieldPtr->IsUp());
}

void UReceiverChargeComponent::HandleCooldownsChanged()
{
	// A slot may be idle now (a zero cooldown, a lowered shield); otherwise charge once the soonest running cooldown is
	// over (a later one re-arms the timer from there).
	ChargeReceivers();
	const UReceiverCooldownsComponent* CooldownsPtr = Cooldowns.Get();
	UWorld* World = GetWorld();
	if (!CooldownsPtr || !World)
	{
		return;
	}
	float Soonest = 0.f;
	for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
	{
		const float Remaining = CooldownsPtr->GetRemaining(Slot);
		Soonest = Remaining > 0.f && (Soonest <= 0.f || Remaining < Soonest) ? Remaining : Soonest;
	}
	World->GetTimerManager().ClearTimer(CooldownEndTimer);
	if (Soonest > 0.f)
	{
		World->GetTimerManager().SetTimer(CooldownEndTimer, FTimerDelegate::CreateWeakLambda(this, [this]
		{
			HandleCooldownsChanged();
		}), Soonest + KINDA_SMALL_NUMBER, false);
	}
}
