#include "UI/Slate/DestroyZone.h"

#include "InventoryItem.h"
#include "Styling/CoreStyle.h"
#include "UI/ItemsContainer/ItemsContainer_Presenter.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

namespace DestroyZone
{
	UInventoryItem* GetDraggedItem(const FInventoryItemDragPayload& Payload)
	{
		const UItemsContainer_Presenter* Source = Payload.SourcePresenter.Get();
		return Source ? Source->GetItemInSlot(Payload.SourceSlot) : nullptr;
	}
}

void SDestroyZone::Construct(const FArguments& InArgs)
{
	CanDestroy = InArgs._CanDestroy;
	OnItemDropped = InArgs._OnItemDropped;
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(InArgs._FrameBrush ? InArgs._FrameBrush : FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor_Lambda([this]() { return FSlateColor(HudStyle::Color(EHudColor::Danger).CopyWithNewOpacity(bArmed ? 1.f : 0.45f)); })
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(NSLOCTEXT("InventoryScreen", "Destroy", "Destroy"))
			.Font(HudStyle::Font(EHudFont::Body))
			.ColorAndOpacity_Lambda([this]() { return FSlateColor(HudStyle::Color(bArmed ? EHudColor::Text : EHudColor::Danger)); })
		]
	];
}

bool SDestroyZone::CanAccept(const FInventoryItemDragPayload& Payload) const
{
	const UInventoryItem* Item = DestroyZone::GetDraggedItem(Payload);
	return Item && (!CanDestroy.IsBound() || CanDestroy.Execute(Item));
}

bool SDestroyZone::DropPayload(const FInventoryItemDragPayload& Payload)
{
	bArmed = false;
	if (!CanAccept(Payload))
	{
		return false;
	}
	OnItemDropped.ExecuteIfBound(DestroyZone::GetDraggedItem(Payload));
	return true;
}

void SDestroyZone::OnDragEnter(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent)
{
	const TSharedPtr<FInventoryItemDragDropOp> Op = DragDropEvent.GetOperationAs<FInventoryItemDragDropOp>();
	bArmed = Op.IsValid() && CanAccept(Op->Payload);
}

void SDestroyZone::OnDragLeave(const FDragDropEvent& DragDropEvent)
{
	bArmed = false;
}

FReply SDestroyZone::OnDragOver(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent)
{
	return bArmed ? FReply::Handled() : FReply::Unhandled();
}

FReply SDestroyZone::OnDrop(const FGeometry& MyGeometry, const FDragDropEvent& DragDropEvent)
{
	const TSharedPtr<FInventoryItemDragDropOp> Op = DragDropEvent.GetOperationAs<FInventoryItemDragDropOp>();
	return Op.IsValid() && DropPayload(Op->Payload) ? FReply::Handled() : FReply::Unhandled();
}
