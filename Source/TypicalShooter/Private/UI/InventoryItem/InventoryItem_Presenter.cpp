#include "UI/InventoryItem/InventoryItem_Presenter.h"

#include "InventoryItem.h"
#include "UI/InventoryItem/InventoryItem_View.h"

void UInventoryItem_Presenter::SetModel(const TScriptInterface<IInventoryItem_Model>& InModel)
{
	UnbindItem();
	Model = InModel;
	BindItem();
	UpdateView();
}

void UInventoryItem_Presenter::SetView(const TSharedPtr<IInventoryItem_View>& InView)
{
	View = InView;
	UpdateView();
}

void UInventoryItem_Presenter::BeginDestroy()
{
	UnbindItem();
	Super::BeginDestroy();
}

void UInventoryItem_Presenter::BindItem()
{
	if (UInventoryItem* Item = Cast<UInventoryItem>(Model.GetObject()))
	{
		BoundItem = Item;
		ItemChangedHandle = Item->GetStateChangedDelegate().AddWeakLambda(this, [this]() { UpdateView(); });
	}
}

void UInventoryItem_Presenter::UnbindItem()
{
	if (UInventoryItem* Item = BoundItem.Get())
	{
		Item->GetStateChangedDelegate().Remove(ItemChangedHandle);
	}
	BoundItem.Reset();
	ItemChangedHandle.Reset();
}

void UInventoryItem_Presenter::UpdateView() const
{
	const TSharedPtr<IInventoryItem_View> PinnedView = View.Pin();
	if (!PinnedView.IsValid())
	{
		return;
	}

	FSlateBrush Icon;
	FText Name;
	FText Description;
	int32 Count = 0;
	TOptional<FItemRarityDisplay> Rarity;

	if (IsValid(Model.GetObject()))
	{
		Icon = Model->GetItemIcon();
		Name = Model->GetItemName();
		Description = Model->GetItemDescription();
		Count = Model->GetItemCount();
		Rarity = Model->GetItemRarity();
	}

	PinnedView->SetIcon(Icon);
	PinnedView->SetName(Name);
	PinnedView->SetDescription(Description);
	PinnedView->SetCount(Count);
	PinnedView->SetRarity(Rarity);
}
