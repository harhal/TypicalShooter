#include "ItemAbilities/SlotHeatTriggers.h"

#include "ItemAbilities/ItemTrigger.h"
#include "ItemBuild/SlotHeatComponent.h"

void FSlotHeatTriggers::Listen(USlotHeatComponent* Heat, const bool bJams, const FHandler& Handler)
{
	Source = Heat;
	if (!Heat)
	{
		return;
	}
	OverheatHandle = Heat->GetOverheatDelegate().AddLambda([Handler](const int32 Slot, const float LostHeat)
	{
		Handler.ExecuteIfBound(Slot, ItemTriggerTags::Item_Trigger_Overheat, LostHeat);
	});
	if (bJams)
	{
		JamHandle = Heat->GetJamDelegate().AddLambda([Handler](const int32 Slot, const bool bJammed)
		{
			Handler.ExecuteIfBound(Slot, bJammed ? ItemTriggerTags::Item_Trigger_Heat_Jammed : ItemTriggerTags::Item_Trigger_Heat_Cold, 0.f);
		});
	}
}

void FSlotHeatTriggers::Stop()
{
	if (USlotHeatComponent* Heat = Source.Get())
	{
		Heat->GetOverheatDelegate().Remove(OverheatHandle);
		Heat->GetJamDelegate().Remove(JamHandle);
	}
	Source.Reset();
}
