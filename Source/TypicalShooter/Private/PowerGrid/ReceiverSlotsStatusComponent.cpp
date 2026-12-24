#include "PowerGrid/ReceiverSlotsStatusComponent.h"

#include "Engine/World.h"
#include "PowerGrid/PowerGridSettings.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "Shield/ShieldComponent.h"
#include "TimerManager.h"

UReceiverSlotsStatusComponent::UReceiverSlotsStatusComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FReceiverSlotStatus UReceiverSlotsStatusComponent::GetHudReceiverSlot(const EReceiverSlot Slot) const
{
	const AActor* Owner = GetOwner();
	return Owner ? ReceiverStatusDisplay::GetStatus(*Owner, Slot) : FReceiverSlotStatus();
}

void UReceiverSlotsStatusComponent::BeginPlay()
{
	Super::BeginPlay();
	const AActor* Owner = GetOwner();
	Grid = Owner->FindComponentByClass<UPowerGridComponent>();
	Cooldowns = Owner->FindComponentByClass<UReceiverCooldownsComponent>();
	Shield = Owner->FindComponentByClass<UShieldComponent>();
	if (Grid.IsValid())
	{
		Grid->GetPowerGridChangedDelegate().AddUObject(this, &UReceiverSlotsStatusComponent::HandleGridChanged);
	}
	if (Cooldowns.IsValid())
	{
		Cooldowns->GetChangedDelegate().AddUObject(this, &UReceiverSlotsStatusComponent::HandleChanged);
	}
	if (Shield.IsValid())
	{
		Shield->GetStateChangedDelegate().AddUObject(this, &UReceiverSlotsStatusComponent::HandleChanged);
	}
	// On a client the grid / cooldowns may have replicated before these listeners: push the state now and wait for the
	// end of a running cooldown.
	HandleChanged();
}

void UReceiverSlotsStatusComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Grid.IsValid())
	{
		Grid->GetPowerGridChangedDelegate().RemoveAll(this);
	}
	if (Cooldowns.IsValid())
	{
		Cooldowns->GetChangedDelegate().RemoveAll(this);
	}
	if (Shield.IsValid())
	{
		Shield->GetStateChangedDelegate().RemoveAll(this);
	}
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CooldownEndTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void UReceiverSlotsStatusComponent::HandleChanged()
{
	ScheduleCooldownEnd();
	ChangedDelegate.Broadcast();
}

void UReceiverSlotsStatusComponent::HandleGridChanged(UPowerGridComponent* ChangedGrid)
{
	HandleChanged();
}

void UReceiverSlotsStatusComponent::ScheduleCooldownEnd()
{
	UWorld* World = GetWorld();
	if (!World || !Cooldowns.IsValid())
	{
		return;
	}
	float Next = 0.f;
	for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
	{
		const float Remaining = Cooldowns->GetRemaining(Slot);
		Next = Remaining > 0.f && (Next <= 0.f || Remaining < Next) ? Remaining : Next;
	}
	if (Next > 0.f)
	{
		// A little after the end, so the cooldown reads as over when the timer fires.
		World->GetTimerManager().SetTimer(CooldownEndTimer, this, &UReceiverSlotsStatusComponent::HandleChanged,
			Next + GetDefault<UPowerGridSettings>()->CooldownEndDelay);
	}
	else
	{
		World->GetTimerManager().ClearTimer(CooldownEndTimer);
	}
}
