#include "Enemies/Types/EnemyHack.h"

#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InventoryComponent.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/SlotHeatComponent.h"

TOptional<int32> EnemyHack::JamRandomSlot(AActor& Target, const FGameplayTagContainer& Roles)
{
	const UInventoryComponent* Inventory = Target.FindComponentByClass<UInventoryComponent>();
	const UInventorySlotLayout* Layout = Inventory ? Inventory->GetSlotLayout() : nullptr;
	USlotHeatComponent* Heat = Target.FindComponentByClass<USlotHeatComponent>();
	if (!Layout || !Heat)
	{
		return {};
	}
	TArray<int32> Working;
	for (int32 Slot = 0; Slot < Layout->Slots.Num(); ++Slot)
	{
		if (Roles.HasTag(Layout->Slots[Slot].Role) && Heat->GetRoom(Slot) > 0.f)
		{
			Working.Add(Slot);
		}
	}
	if (Working.IsEmpty())
	{
		return {};
	}
	const int32 Picked = Working[FMath::RandHelper(Working.Num())];
	Heat->AddHeat(Picked, Heat->GetLimit(Picked)); // the whole limit, so it jams for certain, whatever the rounding
	return Picked;
}
