#include "Tests/TestSlotAbilities.h"

#include "ItemBuild/ItemBuildTags.h"

void UTestTriggeredJumpAbility::OnTrigger_Implementation(const FItemTrigger& Trigger)
{
	Triggers.Add(Trigger);
	if (Trigger.Kind == ItemTriggerTags::Item_Trigger_Jump_Landing)
	{
		for (UInventoryItem* Weapon : GetUpgrades(ItemBuildTags::Item_Role_Weapon))
		{
			LinkedShots += FireLinked(Weapon, Trigger.Location, { FVector::RightVector, FVector::LeftVector }, nullptr);
		}
	}
}
