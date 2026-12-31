// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Widget/InventoryItemInfoWidget.h"

#include "Engine/LocalPlayer.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "UI/InventoryItem/InventoryItem_Presenter.h"
#include "UI/InventoryUISubsystem.h"
#include "UI/ItemGrid/ItemCarrySubsystem.h"
#include "UI/ItemGrid/ItemGridFeed.h"
#include "UI/ItemInfo/ItemInfoDisplay.h"
#include "UI/Slate/InventoryItemInfo.h"

UInventoryItemInfoWidget::UInventoryItemInfoWidget()
	: Builds(MakeShared<FItemGridFeed>([this]() { ShowBuildInfo(); }))
{
}

void UInventoryItemInfoWidget::SetItem(UInventoryItem* Item)
{
	ShownItem = Item;
	if (Presenter)
	{
		Presenter->SetModel(Item);
	}
	Builds->Follow(Item ? Item->GetTypedOuter<UInventoryComponent>() : nullptr);
	ShowBuildInfo();
}

void UInventoryItemInfoWidget::ShowBuildInfo()
{
	if (!SlateInfo)
	{
		return;
	}
	const UInventoryItem* Item = ShownItem.Get();
	FItemInfoDisplay Info = Item ? ItemInfoDisplay::Build(*Item, Builds->GetBuilds()) : FItemInfoDisplay();
	const UItemCarrySubsystem* Carry = GetCarry();
	if (const TOptional<FInventoryMove> Move = Carry ? Carry->GetMove() : TOptional<FInventoryMove>(); Move && Move->Item == Item)
	{
		Info.Compared = ItemCompare::Preview(*Move);
	}
	SlateInfo->SetBuildInfo(Info);
}

void UInventoryItemInfoWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	Builds->Follow(nullptr);

	if (const ULocalPlayer* LocalPlayer = GetOwningLocalPlayer())
	{
		if (UInventoryUISubsystem* UISubsystem = LocalPlayer->GetSubsystem<UInventoryUISubsystem>())
		{
			UISubsystem->OnSelectionChanged.Remove(SelectionChangedHandle);
		}
	}
	SelectionChangedHandle.Reset();
	if (UItemCarrySubsystem* Carry = GetCarry())
	{
		Carry->OnChanged.RemoveAll(this);
	}

	if (Presenter)
	{
		Presenter->SetView(nullptr);
	}
	SlateInfo.Reset();
}

TSharedRef<SWidget> UInventoryItemInfoWidget::RebuildWidget()
{
	SlateInfo = SNew(SInventoryItemInfo).IconSize(IconSize).InfoWidth(InfoWidth).Compact(Compact);

	if (!Presenter)
	{
		Presenter = NewObject<UInventoryItem_Presenter>(this);
	}
	Presenter->SetView(SlateInfo);

	const ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	UInventoryUISubsystem* UISubsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UInventoryUISubsystem>() : nullptr;
	if (bFollowInventorySelection && UISubsystem)
	{
		if (!SelectionChangedHandle.IsValid())
		{
			SelectionChangedHandle = UISubsystem->OnSelectionChanged.AddUObject(this, &UInventoryItemInfoWidget::HandleSelectionChanged);
			GetCarry()->OnChanged.AddUObject(this, &UInventoryItemInfoWidget::HandleSelectionChanged);
		}
		HandleSelectionChanged();
	}
	else
	{
		SetItem(ShownItem.Get());
	}

	return SlateInfo.ToSharedRef();
}

void UInventoryItemInfoWidget::HandleSelectionChanged()
{
	const ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	const UInventoryUISubsystem* UISubsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UInventoryUISubsystem>() : nullptr;
	UInventoryItem* Carried = UISubsystem ? GetCarry()->GetItem() : nullptr; // the mouse may have left a dragged item long ago
	SetItem(Carried || !UISubsystem ? Carried : UISubsystem->GetDisplayedItem());
}

UItemCarrySubsystem* UInventoryItemInfoWidget::GetCarry() const
{
	const ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	return LocalPlayer ? LocalPlayer->GetSubsystem<UItemCarrySubsystem>() : nullptr;
}
