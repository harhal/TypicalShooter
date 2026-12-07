#include "PowerGrid/ReceiverStatusDisplay.h"

#include "GameFramework/Actor.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/ReceiverChargeComponent.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "Shield/ShieldComponent.h"

#define LOCTEXT_NAMESPACE "ReceiverStatusDisplay"

namespace ReceiverStatusDisplayPrivate
{
	FText Seconds(const float Value)
	{
		FNumberFormattingOptions Options;
		Options.MinimumFractionalDigits = 1;
		Options.MaximumFractionalDigits = 1;
		return FText::Format(LOCTEXT("Seconds", "{0} s"), FText::AsNumber(Value, &Options));
	}

	FText CooldownState(const UReceiverCooldownsComponent* Cooldowns, const EReceiverSlot Slot)
	{
		const float Remaining = Cooldowns ? Cooldowns->GetRemaining(Slot) : 0.f;
		return Remaining > 0.f ? Seconds(Remaining) : LOCTEXT("Ready", "ready");
	}

	FText NoPowerText()
	{
		return LOCTEXT("NoPower", "no power");
	}

	FText ShieldState(const UShieldComponent* Shield, const UReceiverCooldownsComponent* Cooldowns)
	{
		if (!Shield || !Shield->IsUp())
		{
			return CooldownState(Cooldowns, EReceiverSlot::Shield);
		}
		return FText::Format(LOCTEXT("ShieldUp", "{0}/{1}, {2}"), FText::AsNumber(FMath::CeilToInt32(Shield->GetCapacity())),
			FText::AsNumber(FMath::CeilToInt32(Shield->GetMaxCapacity())), Seconds(Shield->GetRemainingTime()));
	}
}

FText ReceiverStatusDisplay::GetText(const AActor& Pawn)
{
	using namespace ReceiverStatusDisplayPrivate;
	const UReceiverCooldownsComponent* Cooldowns = Pawn.FindComponentByClass<UReceiverCooldownsComponent>();
	TArray<FText> Lines;
	const EReceiverSlotState Grenade = GetStatus(Pawn, EReceiverSlot::Grenade).State;
	if (Grenade != EReceiverSlotState::Hidden)
	{
		const FText State = Grenade == EReceiverSlotState::NoPower ? NoPowerText() : CooldownState(Cooldowns, EReceiverSlot::Grenade);
		Lines.Add(FText::Format(LOCTEXT("Grenade", "Grenade: {0}"), State));
	}
	const EReceiverSlotState Shield = GetStatus(Pawn, EReceiverSlot::Shield).State;
	if (Shield != EReceiverSlotState::Hidden)
	{
		const FText State = Shield == EReceiverSlotState::NoPower ? NoPowerText()
			: ShieldState(Pawn.FindComponentByClass<UShieldComponent>(), Cooldowns);
		Lines.Add(FText::Format(LOCTEXT("Shield", "Shield: {0}"), State));
	}
	return FText::Join(FText::FromString(TEXT("\n")), Lines);
}

FReceiverSlotStatus ReceiverStatusDisplay::GetStatus(const AActor& Pawn, const EReceiverSlot Slot)
{
	using namespace ReceiverStatusDisplayPrivate;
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

#undef LOCTEXT_NAMESPACE
