#include "ItemEditor/ItemBench.h"

#include "Abilities/GameplayAbility.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootGenerator.h"
#include "Loot/LootRarity.h"

namespace ItemBenchPrivate
{
	const FItemBuild_ItemFragment* GetBuild(const UItemDefinition* Item)
	{
		return Item ? Item->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	}

	/** A port of Base for an item of any of Roles. */
	const FItemPort* FindPort(const UItemDefinition* Base, const FGameplayTagContainer& Roles)
	{
		const FItemBuild_ItemFragment* Build = GetBuild(Base);
		return Build ? Build->Ports.FindByPredicate([&Roles](const FItemPort& Port) { return Roles.HasTagExact(Port.Role); }) : nullptr;
	}

	/** What the first slot for the item gives from the start of the game. */
	FItemSupply GetSupply(const FItemBuild_ItemFragment& Base)
	{
		const UInventorySlotLayout* Layout = GetDefault<UItemBuildSettings>()->SlotLayout.LoadSynchronous();
		const FInventorySlot* Slot = Layout ? Layout->Slots.FindByPredicate([&Base](const FInventorySlot& Each) { return Base.HasRole(Each.Role); }) : nullptr;
		return Slot ? Slot->Supply.Get(0) : FItemSupply();
	}
}

void UItemBench::Start(const UItemDefinition& Edited)
{
	Items.Reset();
	const FItemBuild_ItemFragment* Build = ItemBenchPrivate::GetBuild(&Edited);
	if (Build && !Build->Ability)
	{
		for (const FItemEditorPreset& Preset : UItemEditorSettings::Get().Presets)
		{
			const UItemDefinition* Base = Preset.Item.LoadSynchronous();
			if (const FItemPort* Port = Base != &Edited ? ItemBenchPrivate::FindPort(Base, Build->Roles) : nullptr)
			{
				Items.Add({ Base, GetSlot() });
				Items.Add({ &Edited, HexFaces::GetNeighbor(GetSlot(), Port->Face) });
				Refresh();
				return;
			}
		}
	}
	Put(GetSlot(), Edited);
}

void UItemBench::Put(const FHhAxialCoord& Location, const UItemDefinition& Definition)
{
	Items.RemoveAll([&Location](const FItemBenchItem& Item) { return Item.Location == Location; });
	Items.Add({ &Definition, Location });
	Refresh();
}

void UItemBench::Remove(const FHhAxialCoord& Location)
{
	Items.RemoveAll([&Location](const FItemBenchItem& Item) { return Item.Location == Location; });
	Refresh();
}

void UItemBench::Rotate(const FHhAxialCoord& Location)
{
	if (FItemBenchItem* Item = Items.FindByPredicate([&Location](const FItemBenchItem& Each) { return Each.Location == Location; }))
	{
		Item->Rotation = HexFaces::Wrap(Item->Rotation + 1);
		Refresh();
	}
}

void UItemBench::Refresh()
{
	TArray<FItemBuildPlacement> Placements;
	for (FItemBenchItem& Item : Items)
	{
		if (Item.Definition)
		{
			Item.Manifest = bAsLoot ? LootGenerator::Generate(*Item.Definition, { Level, Seed, Rarity }) : Item.Definition->Manifest;
		}
		Placements.Add({ Item.Location, Item.Rotation, Item.Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() });
	}
	const UItemBuildSettings& Settings = *GetDefault<UItemBuildSettings>();
	const int32 Base = Placements.IndexOfByPredicate([](const FItemBuildPlacement& Placed) { return Placed.Location == GetSlot(); });
	Nodes = ItemUpgradeTree::Build(Placements, Base, Settings.MaxUpgradeDepth);
	const FItemSupply Supply = Nodes.IsEmpty() ? FItemSupply() : ItemBenchPrivate::GetSupply(*Placements[Base].Build);
	Values = ItemBuildSolver::Solve(Placements, Nodes, Settings, Supply);
	OnCounted.Broadcast();
}

const FItemBenchItem* UItemBench::Find(const FHhAxialCoord& Location) const
{
	return Items.FindByPredicate([&Location](const FItemBenchItem& Item) { return Item.Location == Location; });
}

bool UItemBench::IsWorking(const FHhAxialCoord& Location) const
{
	return Nodes.ContainsByPredicate([this, &Location](const FItemUpgradeNode& Node) { return Items[Node.Item].Location == Location; });
}

void UItemBench::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	Refresh();
}
