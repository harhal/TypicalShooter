// Debug tool over the player's grid (ItemUpgrades R28a): an "Open" button on the slot of every closed area. Not made in
// Shipping builds. Follows the inventory by itself; who opens the area is the maker's business (OnPressed).

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SCompoundWidget.h"

class SHhGridPanel;
class UInventoryComponent;

DECLARE_DELEGATE_OneParam(FOnInventoryAreaPressed, int32);

class TYPICALSHOOTER_API SInventoryAreaButtons : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SInventoryAreaButtons)
		: _HexSize(0.f)
	{ }
		/** Of the grid below, which may fit itself to its space. */
		SLATE_ATTRIBUTE(float, HexSize)
		SLATE_EVENT(FOnInventoryAreaPressed, OnPressed)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Null = no buttons. */
	void SetInventory(UInventoryComponent* InInventory);

	/** Areas that have a button. */
	const TArray<int32>& GetAreas() const { return Areas; }
	/** What a click on the area's button does; ignored if the area has none. */
	void Press(int32 Area);

	virtual void Tick(const FGeometry& AllottedGeometry, double InCurrentTime, float InDeltaTime) override;

private:
	void Refresh();
	TSharedRef<SWidget> MakeButton(int32 Area);

	TWeakObjectPtr<UInventoryComponent> Inventory;
	FDelegateHandle CellsChangedHandle;
	TArray<int32> Areas;
	TAttribute<float> HexSize;
	float ShownHexSize = 0.f;
	FOnInventoryAreaPressed OnPressed;
	FButtonStyle ButtonStyle;
	TSharedPtr<SHhGridPanel> Panel;
};
