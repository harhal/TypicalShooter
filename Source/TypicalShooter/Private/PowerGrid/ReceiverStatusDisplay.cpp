#include "PowerGrid/ReceiverStatusDisplay.h"

#include "GameFramework/Actor.h"
#include "PowerGrid/PowerGridComponent.h"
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
	const UPowerGridComponent* Grid = Pawn.FindComponentByClass<UPowerGridComponent>();
	const UReceiverCooldownsComponent* Cooldowns = Pawn.FindComponentByClass<UReceiverCooldownsComponent>();
	TArray<FText> Lines;
	if (Grid && Grid->GetActiveReceiver(EReceiverSlot::Grenade))
	{
		Lines.Add(FText::Format(LOCTEXT("Grenade", "Grenade: {0}"), CooldownState(Cooldowns, EReceiverSlot::Grenade)));
	}
	if (Grid && Grid->GetActiveReceiver(EReceiverSlot::Shield))
	{
		Lines.Add(FText::Format(LOCTEXT("Shield", "Shield: {0}"), ShieldState(Pawn.FindComponentByClass<UShieldComponent>(), Cooldowns)));
	}
	return FText::Join(FText::FromString(TEXT("\n")), Lines);
}

FReceiverSlotStatus ReceiverStatusDisplay::GetStatus(const AActor& Pawn, const EReceiverSlot Slot)
{
	FReceiverSlotStatus Status;
	const UPowerGridComponent* Grid = Pawn.FindComponentByClass<UPowerGridComponent>();
	if (!Grid || !Grid->GetActiveReceiver(Slot))
	{
		return Status;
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
	Status.State = Remaining > 0.f ? EReceiverSlotState::Cooldown : EReceiverSlotState::Ready;
	Status.Fraction = Remaining > 0.f && Duration > 0.f ? FMath::Clamp(1.f - Remaining / Duration, 0.f, 1.f) : 1.f;
	Status.FillRate = Remaining > 0.f && Duration > 0.f ? 1.f / Duration : 0.f;
	return Status;
}

#undef LOCTEXT_NAMESPACE
