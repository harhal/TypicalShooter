#include "UI/PowerGrid/PowerGridDisplay.h"

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerEffectsFragment.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "PowerGrid/ReceiverChargeComponent.h"
#include "PowerGrid/ReceiverAbilitiesComponent.h"
#include "UI/InventoryUISettings.h"

namespace PowerGridDisplayPrivate
{
	template <typename FragmentType>
	const FragmentType* FindFragment(const UInventoryItem& Item)
	{
		const FInventoryItemManifest* Manifest = Item.GetItemManifest();
		return Manifest ? Manifest->GetFragmentOfType<FragmentType>() : nullptr;
	}

	TOptional<FIntPoint> GetCharge(const UInventoryItem& Item, const FPowerGrid_ItemFragment& Fragment)
	{
		const bool bCharged = Fragment.ItemType == EPowerItemType::Source && Fragment.Source.UsesCharge();
		return bCharged ? FIntPoint(Item.GetCharge(), Fragment.Source.Capacity) : TOptional<FIntPoint>();
	}

	FPowerCellDisplay MakeCell(const FPowerGridNode& Node, const FPowerGridNodeResult& Result, const UInventoryItem* Item)
	{
		FPowerCellDisplay Cell;
		Cell.Location = Node.Location;
		Cell.Type = Node.Type;
		Cell.OpenFaces = Node.OpenFaces;
		Cell.Power = Result.Power;
		Cell.bPowered = Result.bPowered;
		const FPowerGrid_ItemFragment* Fragment = Item ? FindFragment<FPowerGrid_ItemFragment>(*Item) : nullptr;
		if (Fragment)
		{
			Cell.RequiredPower = Node.Type == EPowerItemType::Receiver ? Fragment->Receiver.RequiredPower : 0;
			Cell.Charge = GetCharge(*Item, *Fragment);
		}
		return Cell;
	}

	/** A receiver's stored charge: weapon rounds "rounds 8/12", else "charged" / "empty" (power sources R15). */
	FText DescribeStoredCharge(const UInventoryItem& Item, const FPowerReceiverParams& Receiver)
	{
		if (Receiver.Type == EReceiverSlot::Weapon)
		{
			return FText::Format(UInventoryUISettings::Get().RoundsFormat, Item.GetCharge(), UReceiverChargeComponent::GetFullCharge(Receiver));
		}
		return Item.GetCharge() > 0 ? UInventoryUISettings::Get().ReceiverChargedText : UInventoryUISettings::Get().ReceiverEmptyText;
	}

	/** Batteries and souls: a type line, a battery its state (power sources R6). */
	void DescribeResource(const UInventoryItem& Item, const FPowerResource_ItemFragment& Resource, FItemPowerInfo& Info)
	{
		Info.TypeText = StaticEnum<EPowerResourceKind>()->GetDisplayNameTextByValue(static_cast<int64>(Resource.Kind));
		if (Resource.Kind == EPowerResourceKind::Battery)
		{
			Info.PowerText = Item.GetCharge() > 0 ? UInventoryUISettings::Get().BatteryChargedText : UInventoryUISettings::Get().BatteryDischargedText;
		}
	}

	FText DescribePower(const UInventoryItem& Item, const FPowerGrid_ItemFragment& Fragment, const int32 Power)
	{
		FText Text = Fragment.ItemType == EPowerItemType::Receiver
			? FText::Format(UInventoryUISettings::Get().ReceiverPowerFormat, Power, Fragment.Receiver.RequiredPower)
			: FText::Format(UInventoryUISettings::Get().PowerFormat, Power);
		if (const TOptional<FIntPoint> Charge = GetCharge(Item, Fragment))
		{
			Text = FText::Format(UInventoryUISettings::Get().ChargeFormat, Text, FText::AsNumber(Charge->X), FText::AsNumber(Charge->Y));
		}
		if (Fragment.ItemType == EPowerItemType::Receiver)
		{
			Text = FText::Format(UInventoryUISettings::Get().StoredChargeFormat, Text, DescribeStoredCharge(Item, Fragment.Receiver));
		}
		return Text;
	}

	/** Receiver type in the type line, the curse lines (receiver abilities R1, R20). */
	void DescribeReceiver(const FPowerReceiverParams& Receiver, FItemPowerInfo& Info)
	{
		const FText Type = StaticEnum<EReceiverSlot>()->GetDisplayNameTextByValue(static_cast<int64>(Receiver.Type));
		Info.TypeText = FText::Format(UInventoryUISettings::Get().ReceiverTypeFormat, Info.TypeText, Type);
		if (const FReceiverCurse* Curse = Receiver.Curse.GetPtr<FReceiverCurse>())
		{
			Info.CurseName = Curse->GetDisplayName();
			Info.CurseText = Curse->GetDescription(Receiver.Type);
		}
	}

	FText DescribeStep(const FPowerThresholdEffect& Step)
	{
		TArray<FText> Parts;
		for (const FCharacterStatBonus& Bonus : Step.StatBonuses)
		{
			Parts.Add(Bonus.Describe());
		}
		if (Step.CharacterEffect)
		{
			Parts.Add(Step.CharacterEffect->GetDisplayNameText());
		}
		return FText::Format(UInventoryUISettings::Get().PowerStepFormat, Step.Threshold, FText::Join(UInventoryUISettings::Get().EffectSeparator, Parts));
	}
}

const FPowerCellDisplay* FPowerGridDisplay::FindCell(const FHhAxialCoord& Location) const
{
	return Cells.FindByPredicate([&Location](const FPowerCellDisplay& Cell) { return Cell.Location == Location; });
}

bool FPowerGridDisplay::operator==(const FPowerGridDisplay& Other) const
{
	auto SameCell = [](const FPowerCellDisplay& A, const FPowerCellDisplay& B)
	{
		return A.Location == B.Location && A.Type == B.Type && A.OpenFaces == B.OpenFaces && A.Power == B.Power
			&& A.bPowered == B.bPowered && A.RequiredPower == B.RequiredPower && A.Charge == B.Charge;
	};
	auto SameLink = [](const FPowerLinkDisplay& A, const FPowerLinkDisplay& B)
	{
		return A.From == B.From && A.To == B.To && A.bPowered == B.bPowered;
	};
	if (bShowSlots != Other.bShowSlots || Cells.Num() != Other.Cells.Num() || Links.Num() != Other.Links.Num())
	{
		return false;
	}
	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		if (!SameCell(Cells[Index], Other.Cells[Index]))
		{
			return false;
		}
	}
	for (int32 Index = 0; Index < Links.Num(); ++Index)
	{
		if (!SameLink(Links[Index], Other.Links[Index]))
		{
			return false;
		}
	}
	return true;
}

namespace PowerGridDisplay
{
	FPowerGridDisplay Build(const UPowerGridComponent& Grid)
	{
		using namespace PowerGridDisplayPrivate;
		FPowerGridDisplay Display;
		const TArray<FPowerGridNode>& Nodes = Grid.GetNodes();
		const FPowerGridSolution& Solution = Grid.GetSolution();
		const TArray<UInventoryItem*> Items = Grid.GetNodeItems();
		for (int32 Index = 0; Index < Nodes.Num() && Index < Solution.Nodes.Num(); ++Index)
		{
			Display.Cells.Add(MakeCell(Nodes[Index], Solution.Nodes[Index], Items.IsValidIndex(Index) ? Items[Index] : nullptr));
		}
		for (const FPowerGridEdge& Edge : Solution.Edges)
		{
			Display.Links.Add({ Nodes[Edge.From].Location, Nodes[Edge.To].Location, Edge.bPowered });
		}
		const AActor* Owner = Grid.GetOwner();
		// Slots of the item builds (ItemUpgrades R1) take the place of the receivers' ones.
		const bool bHasOwnSlots = Grid.GetInventory() && Grid.GetInventory()->GetSlotLayout();
		Display.bShowSlots = !bHasOwnSlots && Owner && Owner->FindComponentByClass<UReceiverAbilitiesComponent>();
		return Display;
	}

	FItemPowerInfo DescribeItem(const UInventoryItem& Item, const UPowerGridComponent* Grid)
	{
		using namespace PowerGridDisplayPrivate;
		FItemPowerInfo Info;
		const int32 Power = Grid ? Grid->GetItemPower(&Item) : 0;
		if (const FPowerGrid_ItemFragment* Fragment = FindFragment<FPowerGrid_ItemFragment>(Item))
		{
			Info.TypeText = StaticEnum<EPowerItemType>()->GetDisplayNameTextByValue(static_cast<int64>(Fragment->ItemType));
			Info.PowerText = DescribePower(Item, *Fragment, Power);
			if (Fragment->ItemType == EPowerItemType::Receiver)
			{
				DescribeReceiver(Fragment->Receiver, Info);
			}
		}
		if (const FPowerResource_ItemFragment* Resource = FindFragment<FPowerResource_ItemFragment>(Item))
		{
			DescribeResource(Item, *Resource, Info);
		}
		if (const FPowerEffects_ItemFragment* Effects = FindFragment<FPowerEffects_ItemFragment>(Item))
		{
			for (const FPowerThresholdEffect& Step : Effects->Effects)
			{
				// Outside the grid the power is 0: only threshold 0 is reached (R13).
				Info.Steps.Add({ DescribeStep(Step), Step.Threshold <= Power });
			}
		}
		return Info;
	}

	UPowerGridComponent* FindGridOf(const UInventoryItem& Item)
	{
		const UInventoryComponent* Inventory = Item.GetTypedOuter<UInventoryComponent>();
		const AActor* Owner = Inventory ? Inventory->GetOwner() : nullptr;
		TArray<UPowerGridComponent*> Grids;
		if (Owner)
		{
			Owner->GetComponents(Grids);
		}
		UPowerGridComponent* const* Found = Grids.FindByPredicate([Inventory](const UPowerGridComponent* Grid) { return Grid->GetInventory() == Inventory; });
		return Found ? *Found : nullptr;
	}
}
