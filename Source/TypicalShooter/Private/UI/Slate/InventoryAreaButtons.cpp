#include "UI/Slate/InventoryAreaButtons.h"

#include "HhGridPanel.h"
#include "InventoryComponent.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "UI/InventoryUISettings.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

void SInventoryAreaButtons::Construct(const FArguments& InArgs)
{
	HexSize = InArgs._HexSize;
	OnPressed = InArgs._OnPressed;
	ButtonStyle = HudStyle::ButtonStyle(EHudColor::Frame);

	// Everything beside the buttons goes on to the grid below.
	SetVisibility(EVisibility::SelfHitTestInvisible);
	ChildSlot
	[
		SAssignNew(Panel, SHhGridPanel)
		.HexSize(HexSize.Get())
	];
	Panel->SetVisibility(EVisibility::SelfHitTestInvisible);
}

void SInventoryAreaButtons::SetInventory(UInventoryComponent* InInventory)
{
	if (UInventoryComponent* Old = Inventory.Get())
	{
		Old->GetGridRadiusChangedDelegate()->Remove(CellsChangedHandle);
	}
	Inventory = InInventory;
	if (InInventory)
	{
		CellsChangedHandle = InInventory->GetGridRadiusChangedDelegate()->AddSP(this, &SInventoryAreaButtons::Refresh);
	}
	Refresh();
}

void SInventoryAreaButtons::Refresh()
{
	Areas.Reset();
	Panel->ClearChildren();
	const UInventorySlotLayout* Layout = Inventory.IsValid() ? Inventory->GetSlotLayout() : nullptr;
	for (int32 Area = 0; Layout && Area < Layout->Slots.Num(); ++Area)
	{
		if (!Inventory->IsAreaOpen(Area))
		{
			Areas.Add(Area);
			Panel->AddSlot(Layout->Slots[Area].Location)[MakeButton(Area)];
		}
	}
}

TSharedRef<SWidget> SInventoryAreaButtons::MakeButton(const int32 Area)
{
	return SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Visibility(EVisibility::SelfHitTestInvisible)
		[
			// Not focusable: a focused button makes Slate spend Tab / arrows / Enter on navigation (InventoryUI R-S10).
			SNew(SButton)
			.ButtonStyle(&ButtonStyle)
			.IsFocusable(false)
			.OnClicked_Lambda([WeakThis = TWeakPtr<SInventoryAreaButtons>(SharedThis(this)), Area]()
			{
				if (const TSharedPtr<SInventoryAreaButtons> This = WeakThis.Pin())
				{
					This->Press(Area);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(UInventoryUISettings::Get().OpenAreaText)
				.Font(HudStyle::Font(EHudFont::Tiny))
				.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
			]
		];
}

void SInventoryAreaButtons::Press(const int32 Area)
{
	if (Areas.Contains(Area))
	{
		OnPressed.ExecuteIfBound(Area);
	}
}

void SInventoryAreaButtons::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (ShownHexSize != HexSize.Get())
	{
		ShownHexSize = HexSize.Get();
		Panel->SetHexSize(ShownHexSize);
	}
}
