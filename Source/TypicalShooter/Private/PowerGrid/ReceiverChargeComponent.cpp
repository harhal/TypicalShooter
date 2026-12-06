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
	SetIsReplicatedByDefault(true); // for the reload request of the owning client
}

int32 UReceiverChargeComponent::GetFullCharge(const FPowerReceiverParams& Receiver)
{
	// A weapon's charge is its magazine; a grenade / shield charge is one use (R7).
	return Receiver.Type == EReceiverSlot::Weapon ? FMath::Max(Receiver.MagazineSize, 1) : 1;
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
		CompleteReload(*Grid, Slot);
		// Re-read per slot: charging one receiver may switch sources off for the next.
		UInventoryItem* Receiver = Grid->GetActiveReceiver(Slot);
		if (Receiver && Receiver->GetCharge() <= 0 && IsSlotIdle(Slot) && !PendingReloads[static_cast<int32>(Slot)].IsValid())
		{
			Charge(*Grid, Slot, *Receiver);
		}
	}
}

void UReceiverChargeComponent::CompleteReload(const UPowerGridComponent& Grid, const EReceiverSlot Slot)
{
	TWeakObjectPtr<UInventoryItem>& Pending = PendingReloads[static_cast<int32>(Slot)];
	UInventoryItem* Receiver = Pending.Get();
	if (!Receiver)
	{
		Pending.Reset();
		return;
	}
	// A receiver taken out of its slot mid-reload loses the paid magazine.
	if (Grid.GetSlotReceiver(Slot) != Receiver)
	{
		Pending.Reset();
		return;
	}
	const FPowerReceiverParams* Params = FPowerReceiverParams::Find(Receiver);
	if (Params && IsSlotIdle(Slot))
	{
		// Paid already: it loads even if the power is gone meanwhile (R10).
		Pending.Reset();
		Receiver->SetCharge(GetFullCharge(*Params));
	}
}

bool UReceiverChargeComponent::IsReloading(const EReceiverSlot Slot) const
{
	return PendingReloads[static_cast<int32>(Slot)].IsValid();
}

bool UReceiverChargeComponent::RequestReload()
{
	UPowerGridComponent* Grid = PowerGrid.Get();
	UInventoryItem* Weapon = Grid ? Grid->GetActiveReceiver(EReceiverSlot::Weapon) : nullptr;
	const FPowerReceiverParams* Params = FPowerReceiverParams::Find(Weapon);
	// Only a powered, partly spent magazine; the rounds left are dropped (R10).
	if (!Params || Weapon->GetCharge() <= 0 || Weapon->GetCharge() >= GetFullCharge(*Params) || !IsSlotIdle(EReceiverSlot::Weapon))
	{
		return false;
	}
	Weapon->SetCharge(0);
	return IsReloading(EReceiverSlot::Weapon) || Weapon->GetCharge() > 0;
}

void UReceiverChargeComponent::Charge(UPowerGridComponent& Grid, const EReceiverSlot Slot, UInventoryItem& Receiver)
{
	const FPowerReceiverParams* Params = FPowerReceiverParams::Find(&Receiver);
	if (!Params)
	{
		return;
	}
	// A weapon loads its magazine over its reload time, run as the weapon slot's cooldown (R10).
	UReceiverCooldownsComponent* CooldownsPtr = Cooldowns.Get();
	const float ReloadTime = Slot == EReceiverSlot::Weapon ? Params->ReloadTime : 0.f;
	if (CooldownsPtr && ReloadTime > 0.f)
	{
		PendingReloads[static_cast<int32>(Slot)] = &Receiver;
		CooldownsPtr->StartCooldown(Slot, ReloadTime);
	}
	else
	{
		// Charged first, so the grid changes caused by the payment never charge it twice.
		Receiver.SetCharge(GetFullCharge(*Params));
	}
	// Every working source feeding it pays 1 (R8).
	PowerSourceCharge::SpendForUse(Grid, Receiver);
}

bool UReceiverChargeComponent::IsSlotIdle(const EReceiverSlot Slot) const
{
	// Not while the slot cools down, nor while the shield it raised is still up (power sources R8, R11).
	const UReceiverCooldownsComponent* CooldownsPtr = Cooldowns.Get();
	// Looked up each time: the shield may be added after this component.
	const UShieldComponent* ShieldPtr = GetOwner() ? GetOwner()->FindComponentByClass<UShieldComponent>() : nullptr;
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

void UReceiverChargeComponent::CompleteReloadsNow()
{
	UReceiverCooldownsComponent* CooldownsPtr = Cooldowns.Get();
	for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
	{
		// Ending the reload's cooldown now loads the magazine (through HandleCooldownsChanged).
		if (CooldownsPtr && IsReloading(Slot))
		{
			CooldownsPtr->StartCooldown(Slot, 0.f);
		}
	}
}

void UReceiverChargeComponent::RequestReloadFromOwner()
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		RequestReload();
	}
	else
	{
		ServerRequestReload();
	}
}

void UReceiverChargeComponent::ServerRequestReload_Implementation()
{
	RequestReload();
}
