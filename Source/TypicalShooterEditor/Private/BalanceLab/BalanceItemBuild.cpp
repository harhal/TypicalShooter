#include "BalanceLab/BalanceItemBuild.h"

#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemUpgradeTree.h"
#include "Items/ItemDefinition.h"

const UInventorySlotLayout* BalanceItemBuild::GetLayout()
{
	const TSoftObjectPtr<UInventorySlotLayout>& Layout = GetDefault<UItemBuildSettings>()->SlotLayout;
	return IsInGameThread() ? Layout.LoadSynchronous() : Layout.Get();
}

TOptional<FBalanceItemBuild> BalanceItemBuild::Find(const TConstArrayView<FBalanceSetupItem> Items, const FInventorySlot& Slot)
{
	TArray<FItemBuildPlacement> Placements;
	for (const FBalanceSetupItem& Item : Items)
	{
		Placements.Add({ Item.Location, Item.Rotation, Item.Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() });
	}
	int32 Base = Placements.IndexOfByPredicate([&Slot](const FItemBuildPlacement& Placed)
	{
		return Placed.Location == Slot.Location && Placed.Build && Placed.Build->HasRole(Slot.Role);
	});
	if (Base == INDEX_NONE && Slot.BuiltInItem)
	{
		Base = Placements.Add({ Slot.Location, 0, Slot.BuiltInItem->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() });
	}
	if (!Placements.IsValidIndex(Base) || !Placements[Base].Build)
	{
		return {};
	}
	const UItemBuildSettings& Settings = *GetDefault<UItemBuildSettings>();
	const TArray<FItemUpgradeNode> Nodes = ItemUpgradeTree::Build(Placements, Base, Settings.MaxUpgradeDepth);
	return FBalanceItemBuild{ Placements[Base].Build, ItemBuildSolver::Solve(Placements, Nodes, Settings, Slot.Supply.Get(0))[0] };
}
