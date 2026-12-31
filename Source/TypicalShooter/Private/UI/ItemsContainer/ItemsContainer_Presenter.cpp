// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/ItemsContainer/ItemsContainer_Presenter.h"

#include "InventoryItem.h"
#include "UI/InventoryItem/InventoryItem_Presenter.h"
#include "UI/ItemGrid/ItemGridFeed.h"
#include "UI/ItemsContainer/ItemsContainer_View.h"
#include "InventoryComponent.h"
#include "PowerGrid/PowerGridComponent.h"
#include "UI/PowerGrid/PowerGridDisplay.h"

UItemsContainer_Presenter* UItemsContainer_Presenter::CreatePresenter(const TScriptInterface<IItemsContainer_Model>& InModel)
{
	UItemsContainer_Presenter* Presenter = NewObject<UItemsContainer_Presenter>(GetTransientPackage());
	Presenter->SetModel(InModel);
	return Presenter;
}

void UItemsContainer_Presenter::BeginDestroy()
{
	UnbindModel();
	Super::BeginDestroy();
}

void UItemsContainer_Presenter::SetModel(const TScriptInterface<IItemsContainer_Model>& InModel)
{
	UnbindModel();

	Model = InModel;
	if (IsValid(Model.GetObject()))
	{
		Model->GetItemAddedDelegate().AddUObject(this, &UItemsContainer_Presenter::OnItemAdded);
		Model->GetItemRemovedDelegate().AddUObject(this, &UItemsContainer_Presenter::OnItemRemoved);
		Model->GetItemMovedDelegate().AddUObject(this, &UItemsContainer_Presenter::OnItemMoved);
		if (FSimpleMulticastDelegate* CaptionChanged = Model->GetCaptionChangedDelegate())
		{
			CaptionChangedHandle = CaptionChanged->AddWeakLambda(this, [this]() { UpdateCaptionView(); });
		}
		if (FSimpleMulticastDelegate* RadiusChanged = Model->GetGridRadiusChangedDelegate())
		{
			GridRadiusChangedHandle = RadiusChanged->AddUObject(this, &UItemsContainer_Presenter::UpdateGridRadiusView);
		}
	}
	BindPowerGrid();
	ItemGrid = MakeShared<FItemGridFeed>([this]() { UpdateItemGridView(); });
	ItemGrid->Follow(UInventoryComponent::FindInventory(Model.GetObject()));

	RebuildView();
}

void UItemsContainer_Presenter::SetView(const TSharedPtr<IItemsContainer_View>& InView)
{
	View = InView;
	if (InView.IsValid())
	{
		InView->SetPresenter(this);
	}
	RebuildView();
}

UInventoryItem* UItemsContainer_Presenter::GetItemInSlot(const FGuid& SlotGuid) const
{
	const TWeakObjectPtr<UInventoryItem>* Item = ItemsBySlot.Find(SlotGuid);
	return Item ? Item->Get() : nullptr;
}

FGuid UItemsContainer_Presenter::GetSlotOfItem(const UInventoryItem* Item) const
{
	const FGuid* SlotGuid = Item ? SlotsByItem.Find(Item) : nullptr;
	return SlotGuid ? *SlotGuid : FGuid();
}

bool UItemsContainer_Presenter::HandleItemDropped(UItemsContainer_Presenter* SourcePresenter, const FGuid& SourceSlot, const FHhAxialCoord& Location)
{
	if (!SourcePresenter || !IsValid(Model.GetObject()))
	{
		return false;
	}

	UInventoryItem* Item = SourcePresenter->GetItemInSlot(SourceSlot);
	const TScriptInterface<IItemsContainer_Model>& SourceModel = SourcePresenter->GetModel();
	if (!Item || !IsValid(SourceModel.GetObject()))
	{
		return false;
	}

	SourceModel->RequestTransferItem(Item, Model, Location);
	return true;
}

void UItemsContainer_Presenter::HandleItemHovered(const FGuid& SlotGuid)
{
	OnItemHovered.Broadcast(GetItemInSlot(SlotGuid));
}

void UItemsContainer_Presenter::HandleItemDragged(const FGuid& SlotGuid)
{
	OnItemDragged.Broadcast(GetItemInSlot(SlotGuid));
}

void UItemsContainer_Presenter::HandleCellPointed(const TOptional<FHhAxialCoord>& Location)
{
	OnCellPointed.Broadcast(Location);
}

void UItemsContainer_Presenter::HandleCellClicked(const FHhAxialCoord& Location)
{
	OnCellClicked.Broadcast(Location);
}

void UItemsContainer_Presenter::HandleCellDoubleClicked(const FHhAxialCoord& Location)
{
	OnCellDoubleClicked.Broadcast(Location);
}

void UItemsContainer_Presenter::UnbindModel()
{
	if (IsValid(Model.GetObject()))
	{
		Model->GetItemAddedDelegate().RemoveAll(this);
		Model->GetItemRemovedDelegate().RemoveAll(this);
		Model->GetItemMovedDelegate().RemoveAll(this);
		if (FSimpleMulticastDelegate* CaptionChanged = Model->GetCaptionChangedDelegate())
		{
			CaptionChanged->Remove(CaptionChangedHandle);
		}
		if (FSimpleMulticastDelegate* RadiusChanged = Model->GetGridRadiusChangedDelegate())
		{
			RadiusChanged->Remove(GridRadiusChangedHandle);
		}
	}
	CaptionChangedHandle.Reset();
	GridRadiusChangedHandle.Reset();
	UnbindPowerGrid();
	ItemGrid.Reset();
	Model = nullptr;
}

void UItemsContainer_Presenter::RebuildView()
{
	PresentersBySlot.Reset();
	SlotsByItem.Reset();
	ItemsBySlot.Reset();

	const TSharedPtr<IItemsContainer_View> PinnedView = View.Pin();
	if (!PinnedView.IsValid())
	{
		return;
	}

	PinnedView->ClearInventoryItems();
	UpdatePowerGridView();
	UpdateItemGridView();
	UpdateCaptionView();

	if (!IsValid(Model.GetObject()))
	{
		return;
	}

	UpdateGridRadiusView();

	for (const TPair<UInventoryItem*, FHhAxialCoord>& PlacedItem : Model->GetPlacedItems())
	{
		AddItemToView(PlacedItem.Key, PlacedItem.Value);
	}
}

void UItemsContainer_Presenter::UpdateGridRadiusView()
{
	const TSharedPtr<IItemsContainer_View> PinnedView = View.Pin();
	if (PinnedView.IsValid() && IsValid(Model.GetObject()))
	{
		TArray<FHhAxialCoord> Closed;
		const int32 NumCells = UHhGridFunctions::GetHexSpiralLength(Model->GetGridRadius());
		for (int32 N = 0; N < NumCells; ++N)
		{
			const FHhAxialCoord Location = UHhGridFunctions::MakeHexAxialCoordFromSpiral(N);
			if (!Model->IsLocationInBounds(Location))
			{
				Closed.Add(Location);
			}
		}
		PinnedView->SetGridRadius(Model->GetGridRadius(), Model->GetMaxGridRadius(), Closed);
	}
}

void UItemsContainer_Presenter::AddItemToView(const UInventoryItem* Item, const FHhAxialCoord& Location)
{
	const TSharedPtr<IItemsContainer_View> PinnedView = View.Pin();
	if (!PinnedView.IsValid() || !IsValid(Item) || SlotsByItem.Contains(Item))
	{
		return;
	}

	// Model delegates hand out const items; the presenter only reads from them and passes them back to the model.
	UInventoryItem* MutableItem = const_cast<UInventoryItem*>(Item);

	UInventoryItem_Presenter* ItemPresenter = NewObject<UInventoryItem_Presenter>(this);
	ItemPresenter->SetModel(MutableItem);

	const FGuid SlotGuid = PinnedView->AddInventoryItem(ItemPresenter, Location);
	PresentersBySlot.Add(SlotGuid, ItemPresenter);
	SlotsByItem.Add(Item, SlotGuid);
	ItemsBySlot.Add(SlotGuid, MutableItem);
}

void UItemsContainer_Presenter::OnItemAdded(const UInventoryItem* Item, const FHhAxialCoord& Location)
{
	AddItemToView(Item, Location);
	UpdateCaptionView();
}

void UItemsContainer_Presenter::OnItemRemoved(const UInventoryItem* Item)
{
	FGuid SlotGuid;
	if (!SlotsByItem.RemoveAndCopyValue(Item, SlotGuid))
	{
		return;
	}

	PresentersBySlot.Remove(SlotGuid);
	ItemsBySlot.Remove(SlotGuid);

	if (const TSharedPtr<IItemsContainer_View> PinnedView = View.Pin())
	{
		PinnedView->RemoveInventoryItem(SlotGuid);
	}

	OnItemViewRemoved.Broadcast(const_cast<UInventoryItem*>(Item));
	UpdateCaptionView();
}

void UItemsContainer_Presenter::OnItemMoved(const UInventoryItem* Item, const FHhAxialCoord& Location, const FHhAxialCoord& PrevLocation)
{
	const FGuid* SlotGuid = SlotsByItem.Find(Item);
	if (!SlotGuid)
	{
		return;
	}

	if (const TSharedPtr<IItemsContainer_View> PinnedView = View.Pin())
	{
		PinnedView->MoveInventoryItem(*SlotGuid, Location);
	}
}

void UItemsContainer_Presenter::BindPowerGrid()
{
	const UInventoryComponent* Inventory = UInventoryComponent::FindInventory(Model.GetObject());
	const AActor* Owner = Inventory ? Inventory->GetOwner() : nullptr;
	TArray<UPowerGridComponent*> Grids;
	if (Owner)
	{
		Owner->GetComponents(Grids);
	}
	UPowerGridComponent* const* Found = Grids.FindByPredicate([Inventory](const UPowerGridComponent* Grid) { return Grid->GetInventory() == Inventory; });
	if (!Found)
	{
		return;
	}
	PowerGrid = *Found;
	PowerGridChangedHandle = (*Found)->GetPowerGridChangedDelegate().AddWeakLambda(this, [this](UPowerGridComponent*)
	{
		UpdatePowerGridView();
	});
}

void UItemsContainer_Presenter::UnbindPowerGrid()
{
	if (UPowerGridComponent* Grid = PowerGrid.Get())
	{
		Grid->GetPowerGridChangedDelegate().Remove(PowerGridChangedHandle);
	}
	PowerGrid.Reset();
	PowerGridChangedHandle.Reset();
}

void UItemsContainer_Presenter::UpdatePowerGridView() const
{
	if (const TSharedPtr<IItemsContainer_View> PinnedView = View.Pin())
	{
		const UPowerGridComponent* Grid = PowerGrid.Get();
		PinnedView->SetPowerGrid(Grid ? PowerGridDisplay::Build(*Grid) : FPowerGridDisplay());
	}
}

void UItemsContainer_Presenter::UpdateItemGridView() const
{
	if (const TSharedPtr<IItemsContainer_View> PinnedView = View.Pin())
	{
		PinnedView->SetItemGrid(ItemGrid ? ItemGrid->Get() : FItemGridDisplay());
	}
}

void UItemsContainer_Presenter::UpdateCaptionView() const
{
	if (const TSharedPtr<IItemsContainer_View> PinnedView = View.Pin())
	{
		PinnedView->SetCaption(IsValid(Model.GetObject()) ? Model->GetCaption() : FItemsContainerCaption());
	}
}
