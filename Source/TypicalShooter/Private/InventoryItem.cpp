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

void UInventoryItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ItemManifest);
	DOREPLIFETIME(ThisClass, Rotation);
	DOREPLIFETIME(ThisClass, Count);
	DOREPLIFETIME(ThisClass, StateValues);
}

void UInventoryItem::SetItemManifest(const FInventoryItemManifest& NewItemManifest)
{
	ItemManifest = FInstancedStruct::Make(NewItemManifest);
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
	Clone->Count = Count;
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

void UInventoryItem::SetItemCount(const int32 NewCount)
{
	Count = FMath::Clamp(NewCount, 1, GetMaxItemCount());
	NotifyStateChanged();
}

int32 UInventoryItem::GetMaxItemCount() const
{
	const FInventoryItemManifest* Manifest = GetItemManifest();
	const FStack_ItemFragment* Stack = Manifest ? Manifest->GetFragmentOfType<FStack_ItemFragment>() : nullptr;
	return Stack ? FMath::Max(1, Stack->MaxCount) : 1;
}

bool UInventoryItem::CanStackWith(const UInventoryItem& Other) const
{
	return GetMaxItemCount() > 1 && StateValues.IsEmpty() && Other.StateValues.IsEmpty()
		&& ItemManifest == Other.ItemManifest;
}

TOptional<FItemRarityDisplay> UInventoryItem::GetItemRarity() const
{
	const FInventoryItemManifest* Manifest = GetItemManifest();
	const FLootOrigin_ItemFragment* Origin = Manifest ? Manifest->GetFragmentOfType<FLootOrigin_ItemFragment>() : nullptr;
	if (!Origin || !Origin->Rarity)
	{
		return {};
	}
	return FItemRarityDisplay{Origin->Rarity->DisplayName, Origin->Rarity->Color, Origin->Level};
}
