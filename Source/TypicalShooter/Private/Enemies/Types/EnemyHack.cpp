#include "Enemies/Types/EnemyHack.h"

#include "GameFramework/Actor.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"

TOptional<EReceiverSlot> EnemyHack::DisableRandomSlot(AActor& Target, const float Duration)
{
	UReceiverCooldownsComponent* Cooldowns = Target.FindComponentByClass<UReceiverCooldownsComponent>();
	if (!Cooldowns)
	{
		return {};
	}
	const UPowerGridComponent* Grid = Target.FindComponentByClass<UPowerGridComponent>();
	TArray<EReceiverSlot> Ready;
	TArray<EReceiverSlot> Working;
	for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
	{
		if (Cooldowns->IsReady(Slot))
		{
			Ready.Add(Slot);
			if (Grid && Grid->GetActiveReceiver(Slot))
			{
				Working.Add(Slot);
			}
		}
	}
	const TArray<EReceiverSlot>& Pool = Working.IsEmpty() ? Ready : Working;
	if (Pool.IsEmpty())
	{
		return {};
	}
	const EReceiverSlot Slot = Pool[FMath::RandRange(0, Pool.Num() - 1)];
	Cooldowns->StartCooldown(Slot, Duration);
	return Slot;
}
