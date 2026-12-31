#include "ItemBuild/ItemBuildFragment.h"

#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildProblems.h"
#include "ItemBuild/ItemBuildSettings.h"

const FItemOwnProperty* FItemBuild_ItemFragment::FindProperty(const FGameplayTag& Property) const
{
	return Properties.FindByPredicate([&Property](const FItemOwnProperty& Own) { return Own.Property == Property; });
}

const FItemPort* FItemBuild_ItemFragment::FindPort(const EHexFace Face, const int32 Rotation) const
{
	return Ports.FindByPredicate([Face, Rotation](const FItemPort& Port) { return Port.GetFace(Rotation) == Face; });
}

#if WITH_EDITOR
void FItemBuild_ItemFragment::FindProblems(const FInventoryItemManifest& Item, TArray<FString>& Out) const
{
	FGameplayTagContainer SlotRoles;
	if (const UInventorySlotLayout* Layout = GetDefault<UItemBuildSettings>()->SlotLayout.LoadSynchronous())
	{
		SlotRoles = Layout->GetClosedRoles({});
	}
	Out.Append(ItemBuildProblems::Find(*this, SlotRoles));
}
#endif
