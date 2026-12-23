#include "PowerGrid/ReceiverStatusDisplay.h"

#include "GameFramework/Actor.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/ReceiverChargeComponent.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "Shield/ShieldComponent.h"

FReceiverSlotStatus ReceiverStatusDisplay::GetStatus(const AActor& Pawn, const EReceiverSlot Slot)
{
	FReceiverSlotStatus Status;
	const UPowerGridComponent* Grid = Pawn.FindComponentByClass<UPowerGridComponent>();
	const UInventoryItem* Receiver = Grid ? Grid->GetSlotReceiver(Slot) : nullptr;
	const FPowerReceiverParams* Params = FPowerReceiverParams::Find(Receiver);
	if (!Params || Params->Type != Slot)
	{
		return Status;
	}
	if (Slot == EReceiverSlot::Weapon)
	{
		Status.Rounds = Receiver->GetCharge();
		Status.Magazine = UReceiverChargeComponent::GetFullCharge(*Params);
	}
	const UShieldComponent* Shield = Slot == EReceiverSlot::Shield ? Pawn.FindComponentByClass<UShieldComponent>() : nullptr;
	if (Shield && Shield->IsUp())
	{
		const float Max = Shield->GetMaxCapacity();
		Status.State = EReceiverSlotState::Active;
		Status.Fraction = Max > 0.f ? FMath::Clamp(Shield->GetCapacity() / Max, 0.f, 1.f) : 0.f;
		return Status;
	}
	const UReceiverCooldownsComponent* Cooldowns = Pawn.FindComponentByClass<UReceiverCooldownsComponent>();
	const float Remaining = Cooldowns ? Cooldowns->GetRemaining(Slot) : 0.f;
	const float Duration = Cooldowns ? Cooldowns->GetDuration(Slot) : 0.f;
	if (Remaining > 0.f)
	{
		Status.State = EReceiverSlotState::Cooldown;
		Status.Fraction = Duration > 0.f ? FMath::Clamp(1.f - Remaining / Duration, 0.f, 1.f) : 1.f;
		Status.FillRate = Duration > 0.f ? 1.f / Duration : 0.f;
		return Status;
	}
	// Uncharged and unpowered: it waits for power (R14); powered, it charges at once.
	const bool bNoPower = Receiver->GetCharge() <= 0 && Grid->GetActiveReceiver(Slot) != Receiver;
	Status.State = bNoPower ? EReceiverSlotState::NoPower : EReceiverSlotState::Ready;
	Status.Fraction = bNoPower ? 0.f : Status.Magazine > 0 ? FMath::Clamp(static_cast<float>(Status.Rounds) / Status.Magazine, 0.f, 1.f) : 1.f;
	return Status;
}
