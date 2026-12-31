#include "UI/Slate/InventoryItemDragDrop.h"

#include "UI/InventoryUISettings.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"

TSharedRef<FInventoryItemDragDropOp> FInventoryItemDragDropOp::New(const FInventoryItemDragPayload& InPayload, const FSlateBrush& InIcon, const FVector2D& InIconSize)
{
	TSharedRef<FInventoryItemDragDropOp> Op = MakeShared<FInventoryItemDragDropOp>();
	Op->Payload = InPayload;
	Op->Icon = InIcon;
	Op->IconSize = InIconSize;
	Op->Construct();
	return Op;
}

TSharedPtr<SWidget> FInventoryItemDragDropOp::GetDefaultDecorator() const
{
	return SNew(SBox)
		.WidthOverride(IconSize.X)
		.HeightOverride(IconSize.Y)
		[
			SNew(SImage)
			.Image(&Icon)
			.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, UInventoryUISettings::Get().DragIconOpacity))
		];
}
