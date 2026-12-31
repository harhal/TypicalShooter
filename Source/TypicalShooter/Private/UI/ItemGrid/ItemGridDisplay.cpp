#include "UI/ItemGrid/ItemGridDisplay.h"

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemBuild/CellOutage.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Items/ItemTags.h"

const FItemCellDisplay* FItemGridDisplay::FindCell(const FHhAxialCoord& Location) const
{
	return Cells.FindByPredicate([&Location](const FItemCellDisplay& Cell) { return Cell.Location == Location; });
}

namespace ItemGridDisplay::Private
{
	const FItemBuild_ItemFragment* GetBuildFragment(const UInventoryItem& Item)
	{
		const FInventoryItemManifest* Manifest = Item.GetItemManifest();
		return Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	}

	/** Who works for whom in all the builds together. */
	struct FWork
	{
		TSet<const UInventoryItem*> Working;
		/** Upgrade and the base it works for. */
		TSet<TPair<const UInventoryItem*, const UInventoryItem*>> Links;

		explicit FWork(const UItemBuildComponent* Builds)
		{
			for (const FItemSlotBuild& Build : Builds ? Builds->GetSlotBuilds() : TConstArrayView<FItemSlotBuild>())
			{
				for (const FItemBuildUse& Use : Build.Uses)
				{
					Working.Add(Use.Item.Get());
					if (Build.Uses.IsValidIndex(Use.Parent))
					{
						Links.Add({ Use.Item.Get(), Build.Uses[Use.Parent].Item.Get() });
					}
				}
			}
		}
	};

	class FBuilder
	{
	public:
		FBuilder(TConstArrayView<TPair<UInventoryItem*, FHhAxialCoord>> InItems, const UItemBuildComponent* InBuilds)
			: Items(InItems)
			, Builds(InBuilds)
			, Inventory(InBuilds ? InBuilds->GetInventory() : nullptr)
			, Work(InBuilds)
		{
		}

		FItemGridDisplay Build()
		{
			for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Items)
			{
				ItemsByCell.Add(Placed.Value, Placed.Key);
			}
			if (Inventory)
			{
				Display.Disabled = CellOutage::GetDisabled(*Inventory, Items);
				Display.Protected = CellOutage::GetProtected(*Inventory, Items);
			}
			for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Items)
			{
				AddItem(*Placed.Key, Placed.Value, false);
			}
			AddSlots();
			// Held for an ability: known only after every port is looked at.
			for (FItemCellDisplay& Cell : Display.Cells)
			{
				Cell.bIdle &= !Held.Contains(Cell.Item.Get());
			}
			return MoveTemp(Display);
		}

	private:
		bool IsWorking(const FHhAxialCoord& Location) const { return Inventory->IsLocationInBounds(Location) && !Display.Disabled.Contains(Location); }

		void AddItem(UInventoryItem& Item, const FHhAxialCoord& Location, const bool bBuiltIn)
		{
			FItemCellDisplay Cell;
			Cell.Location = Location;
			Cell.Item = &Item;
			Cell.bBuiltIn = bBuiltIn;
			if (const TOptional<FItemRarityDisplay> Rarity = Item.GetItemRarity())
			{
				Cell.Rarity = Rarity->Color;
			}
			const FItemBuild_ItemFragment* Build = GetBuildFragment(Item);
			Cell.bIdle = Builds && Build && !Work.Working.Contains(&Item);
			if (Build)
			{
				AddPorts(Item, *Build, Cell);
			}
			if (!bBuiltIn || !ItemsByCell.Contains(Location)) // an item lying in the slot hides the built-in one, its places stay
			{
				Display.Cells.Add(MoveTemp(Cell));
			}
		}

		void AddPorts(const UInventoryItem& Item, const FItemBuild_ItemFragment& Build, FItemCellDisplay& Cell)
		{
			const bool bWorks = Work.Working.Contains(&Item);
			for (const FItemPort& Port : Build.Ports)
			{
				FItemPortDisplay& Shown = Cell.Ports.AddDefaulted_GetRef();
				Shown.Face = Port.GetFace(Item.GetRotation());
				Shown.Takes = Port.Resource.IsValid() ? Port.Resource : Port.Role;
				if (bWorks)
				{
					const FHhAxialCoord Location = HexFaces::GetNeighbor(Cell.Location, Shown.Face);
					Shown.bConnected = Connect(Item, Port, Location);
					AddPlace(Location, Shown.Takes);
				}
			}
		}

		bool Connect(const UInventoryItem& Item, const FItemPort& Port, const FHhAxialCoord& Location)
		{
			UInventoryItem* const* Other = IsWorking(Location) ? ItemsByCell.Find(Location) : nullptr;
			if (!Other)
			{
				return false;
			}
			if (!Port.Resource.IsValid())
			{
				return Work.Links.Contains({ *Other, &Item });
			}
			const bool bHolds = ItemTags::Has(*Other, Port.Resource);
			if (bHolds)
			{
				Held.Add(*Other);
			}
			return bHolds;
		}

		void AddPlace(const FHhAxialCoord& Location, const FGameplayTag& Takes)
		{
			if (!Takes.IsValid() || ItemsByCell.Contains(Location) || !IsWorking(Location))
			{
				return;
			}
			FItemPlaceDisplay* Place = Display.Places.FindByPredicate([&Location](const FItemPlaceDisplay& Each) { return Each.Location == Location; });
			if (!Place)
			{
				Place = &Display.Places.AddDefaulted_GetRef();
				Place->Location = Location;
			}
			Place->Takes.AddUnique(Takes);
		}

		void AddSlots()
		{
			const UInventorySlotLayout* Layout = Inventory ? Inventory->GetSlotLayout() : nullptr;
			for (int32 Slot = 0; Layout && Slot < Layout->Slots.Num(); ++Slot)
			{
				const FInventorySlot& Shown = Layout->Slots[Slot];
				if (!Inventory->IsLocationInBounds(Shown.Location))
				{
					continue;
				}
				Display.Slots.Add({ Shown.Location, Shown.Role });
				const FItemSlotBuild* Build = Builds->GetSlotBuild(Slot);
				if (Build && Build->bBuiltIn && Build->GetBase())
				{
					AddItem(*Build->GetBase(), Shown.Location, true);
				}
			}
		}

		TConstArrayView<TPair<UInventoryItem*, FHhAxialCoord>> Items;
		const UItemBuildComponent* Builds;
		const UInventoryComponent* Inventory;
		const FWork Work;
		TMap<FHhAxialCoord, UInventoryItem*> ItemsByCell;
		/** Lying at a working item's port for a resource. */
		TSet<const UInventoryItem*> Held;
		FItemGridDisplay Display;
	};
}

FItemGridDisplay ItemGridDisplay::Build(const TConstArrayView<TPair<UInventoryItem*, FHhAxialCoord>> Items, const UItemBuildComponent* Builds)
{
	return Private::FBuilder(Items, Builds && Builds->GetInventory() ? Builds : nullptr).Build();
}

TArray<FHhAxialCoord> ItemGridDisplay::FindFits(const FItemGridDisplay& Display, const UInventoryItem& Item)
{
	const FItemBuild_ItemFragment* Build = Private::GetBuildFragment(Item);
	auto Works = [&Item, Build](const FGameplayTag& Takes) { return (Build && Build->HasRole(Takes)) || ItemTags::Has(&Item, Takes); };
	TArray<FHhAxialCoord> Fits;
	for (const FItemSlotDisplay& Slot : Display.Slots)
	{
		if (Build && Build->HasRole(Slot.Role) && !Display.Disabled.Contains(Slot.Location))
		{
			Fits.AddUnique(Slot.Location);
		}
	}
	for (const FItemPlaceDisplay& Place : Display.Places)
	{
		if (Place.Takes.ContainsByPredicate(Works))
		{
			Fits.AddUnique(Place.Location);
		}
	}
	return Fits;
}
