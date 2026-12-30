// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryItem.h"
#include "Engine/Texture2D.h"
#include "Hex/HexFaces.h"
#include "InventoryComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildText.h"
#include "Loot/LootOriginFragment.h"
#include "Loot/LootRarity.h"
#include "Net/UnrealNetwork.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerResourceFragment.h"
#include "UI/Style/HudStyleSettings.h"

void UInventoryItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ItemManifest);
	DOREPLIFETIME(ThisClass, Rotation);
	DOREPLIFETIME(ThisClass, Charge);
	DOREPLIFETIME(ThisClass, StateValues);
}

void UInventoryItem::SetItemManifest(const FInventoryItemManifest& NewItemManifest)
{
	ItemManifest = FInstancedStruct::Make(NewItemManifest);
	// A new source starts full, a new battery charged (power sources R2, R6).
	const FPowerGrid_ItemFragment* PowerGrid = NewItemManifest.GetFragmentOfType<FPowerGrid_ItemFragment>();
	const FPowerResource_ItemFragment* Resource = NewItemManifest.GetFragmentOfType<FPowerResource_ItemFragment>();
	Charge = PowerGrid && PowerGrid->ItemType == EPowerItemType::Source ? PowerGrid->Source.Capacity
		: Resource && Resource->Kind == EPowerResourceKind::Battery ? 1 : 0;
}

void UInventoryItem::SetRotation(const int32 NewRotation)
{
	Rotation = static_cast<int32>(HexFaces::FromIndex(NewRotation));
}

void UInventoryItem::OnRep_Rotation()
{
	if (UInventoryComponent* Inventory = GetTypedOuter<UInventoryComponent>())
	{
		Inventory->FlushLayoutChange();
	}
}

void UInventoryItem::SetCharge(const int32 NewCharge)
{
	Charge = FMath::Max(0, NewCharge);
	NotifyStateChanged();
}

void UInventoryItem::OnRep_Charge()
{
	NotifyStateChanged();
}

float UInventoryItem::GetStateValue(const FGameplayTag& Key) const
{
	const FItemStateValue* Found = StateValues.FindByPredicate([&Key](const FItemStateValue& State) { return State.Key == Key; });
	return Found ? Found->Value : 0.f;
}

void UInventoryItem::SetStateValue(const FGameplayTag& Key, const float Value)
{
	if (GetStateValue(Key) == Value)
	{
		return;
	}
	FItemStateValue* Found = StateValues.FindByPredicate([&Key](const FItemStateValue& State) { return State.Key == Key; });
	(Found ? *Found : StateValues.Add_GetRef({ Key })).Value = Value;
	NotifyStateChanged();
}

void UInventoryItem::NotifyStateChanged()
{
	StateChangedDelegate.Broadcast();
	if (UInventoryComponent* Inventory = GetTypedOuter<UInventoryComponent>())
	{
		Inventory->NotifyItemStateChanged(this);
	}
}

UInventoryItem* UInventoryItem::CloneFor(UObject* Outer) const
{
	UInventoryItem* Clone = NewObject<UInventoryItem>(Outer);
	Clone->ItemManifest = ItemManifest;
	Clone->Rotation = Rotation;
	Clone->Charge = Charge;
	Clone->StateValues = StateValues;
	return Clone;
}

const FInfo_ItemFragment* UInventoryItem::GetInfoFragment() const
{
	const FInventoryItemManifest* Manifest = GetItemManifest();
	return Manifest ? Manifest->GetFragmentOfType<FInfo_ItemFragment>() : nullptr;
}

FSlateBrush UInventoryItem::GetItemIcon() const
{
	FSlateBrush Brush;
	if (const FInfo_ItemFragment* Info = GetInfoFragment(); Info && Info->Icon)
	{
		Brush.SetResourceObject(Info->Icon);
		Brush.ImageSize = FVector2D(Info->Icon->GetSizeX(), Info->Icon->GetSizeY());
	}
	// A discharged battery looks spent (power sources R6).
	const FInventoryItemManifest* Manifest = GetItemManifest();
	const FPowerResource_ItemFragment* Resource = Manifest ? Manifest->GetFragmentOfType<FPowerResource_ItemFragment>() : nullptr;
	if (Resource && Resource->Kind == EPowerResourceKind::Battery && Charge <= 0)
	{
		Brush.TintColor = GetDefault<UHudStyleSettings>()->SpentItemTint;
	}
	return Brush;
}

FText UInventoryItem::GetItemName() const
{
	const FInfo_ItemFragment* Info = GetInfoFragment();
	return Info ? Info->DisplayName : FText::FromString(GetName());
}

FText UInventoryItem::GetItemDescription() const
{
	const FInfo_ItemFragment* Info = GetInfoFragment();
	const FInventoryItemManifest* Manifest = GetItemManifest();
	const FItemBuild_ItemFragment* Build = Manifest ? Manifest->GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	if (Info && Build)
	{
		return ItemBuildText::Describe(Info->Description, *Build);
	}
	return Info ? Info->Description : FText::GetEmpty();
}

int32 UInventoryItem::GetItemCount() const
{
	// Stacking is not implemented yet: every item is a single unit.
	return 1;
}

TOptional<FItemRarityDisplay> UInventoryItem::GetItemRarity() const
{
	const FInventoryItemManifest* Manifest = GetItemManifest();
	const FLootOrigin_ItemFragment* Origin = Manifest ? Manifest->GetFragmentOfType<FLootOrigin_ItemFragment>() : nullptr;
	if (!Origin || !Origin->Rarity)
	{
		return {};
	}
	return FItemRarityDisplay{Origin->Rarity->DisplayName, Origin->Rarity->Color};
}
