#include "UI/CombatHud/GridMapStatusComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "HhGridFunctions.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemBuild/CellOutage.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "NeoPlasma/NeoPlasmaTags.h"

namespace GridMapStatusLocal
{
	/** Of its kind - the last one, the most exact: a soul is junk first -, else of its role. */
	FLinearColor GetColor(const UInventoryItem& Item)
	{
		const FInventoryItemManifest* Manifest = Item.GetItemManifest();
		const FTags_ItemFragment* Kinds = Manifest ? Manifest->GetFragmentOfType<FTags_ItemFragment>() : nullptr;
		const FItemBuild_ItemFragment* Build = Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		FGameplayTag Shown;
		if (Kinds && !Kinds->Tags.IsEmpty())
		{
			Shown = Kinds->Tags.Last();
		}
		else if (Build && !Build->Roles.IsEmpty())
		{
			Shown = Build->Roles.First();
		}
		const FItemTagLook* Look = GetDefault<UItemBuildSettings>()->FindLook(Shown);
		return Look ? Look->Color : FLinearColor::White;
	}
}

UGridMapStatusComponent::UGridMapStatusComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UGridMapStatusComponent::OnRegister()
{
	Super::OnRegister();
	const AActor* Owner = GetOwner();
	Builds = Owner ? Owner->FindComponentByClass<UItemBuildComponent>() : nullptr;
	Heat = Owner ? Owner->FindComponentByClass<USlotHeatComponent>() : nullptr;
	Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
	if (UItemBuildComponent* BuildsPtr = Builds.Get())
	{
		BuildsPtr->GetBuildsChangedDelegate().AddUObject(this, &ThisClass::HandleBuildsChanged);
	}
	if (USlotHeatComponent* HeatPtr = Heat.Get())
	{
		HeatPtr->GetChangedDelegate().AddUObject(this, &ThisClass::HandleChanged);
	}
	if (UAbilitySystemComponent* AscPtr = Asc.Get())
	{
		StatusHandle = AscPtr->RegisterGameplayTagEvent(NeoPlasmaTags::State_Plasmed).AddUObject(this, &ThisClass::HandleStatus);
	}
}

void UGridMapStatusComponent::OnUnregister()
{
	if (UItemBuildComponent* BuildsPtr = Builds.Get())
	{
		BuildsPtr->GetBuildsChangedDelegate().RemoveAll(this);
	}
	if (USlotHeatComponent* HeatPtr = Heat.Get())
	{
		HeatPtr->GetChangedDelegate().RemoveAll(this);
	}
	if (UAbilitySystemComponent* AscPtr = Asc.Get())
	{
		AscPtr->UnregisterGameplayTagEvent(StatusHandle, NeoPlasmaTags::State_Plasmed);
	}
	Super::OnUnregister();
}

FGridMap UGridMapStatusComponent::GetGridMap() const
{
	FGridMap Map;
	const UInventoryComponent* Inventory = Builds.IsValid() ? Builds->GetInventory() : nullptr;
	if (!Inventory || !Inventory->GetSlotLayout())
	{
		return Map;
	}
	Map.Radius = Inventory->GetGridRadius();
	Map.bPlasmed = Asc.IsValid() && Asc->HasMatchingGameplayTag(NeoPlasmaTags::State_Plasmed);
	const TArray<CellOutage::FPlacedItem> Items = Inventory->GetPlacedItems();
	const TArray<FHhAxialCoord> Disabled = CellOutage::GetDisabled(*Inventory, Items);
	const TArray<FHhAxialCoord> Protected = CellOutage::GetProtected(*Inventory, Items);
	const int32 NumCells = UHhGridFunctions::GetHexSpiralLength(Map.Radius);
	for (int32 N = 0; N < NumCells; ++N)
	{
		FGridMapCell& Cell = Map.Cells.AddDefaulted_GetRef();
		Cell.Location = UHhGridFunctions::MakeHexAxialCoordFromSpiral(N);
		Cell.bOpen = Inventory->IsLocationInBounds(Cell.Location);
		Cell.bDisabled = Disabled.Contains(Cell.Location);
		Cell.bProtected = Protected.Contains(Cell.Location);
		if (const UInventoryItem* Item = Inventory->GetItemAt(Cell.Location))
		{
			Cell.Item = GridMapStatusLocal::GetColor(*Item);
		}
	}
	AddSlots(Map);
	return Map;
}

void UGridMapStatusComponent::AddSlots(FGridMap& Map) const
{
	const UInventorySlotLayout& Layout = *Builds->GetInventory()->GetSlotLayout();
	for (int32 Slot = 0; Slot < Layout.Slots.Num(); ++Slot)
	{
		if (!Builds->GetInventory()->IsAreaOpen(Slot))
		{
			continue;
		}
		FGridMapSlot& Shown = Map.Slots.AddDefaulted_GetRef();
		Shown.Location = Layout.Slots[Slot].Location;
		if (const FItemTagLook* Look = GetDefault<UItemBuildSettings>()->FindLook(Layout.Slots[Slot].Role))
		{
			Shown.Color = Look->Color;
		}
		const float Limit = Heat.IsValid() ? Heat->GetLimit(Slot) : 0.f;
		Shown.Heat.bHeats = Limit > 0.f;
		if (Shown.Heat.bHeats)
		{
			Shown.Heat.Fraction = Heat->GetHeat(Slot) / Limit;
			Shown.Heat.CoolingRate = Heat->GetCooling(Slot) / Limit;
			Shown.Heat.bJammed = Heat->IsJammed(Slot);
		}
	}
}
