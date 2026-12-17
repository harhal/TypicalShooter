// The line of key hints under the inventory screen: gold key caps with what they do.

#pragma once

#include "CoreMinimal.h"
#include "UI/InventoryKeyHints.h"
#include "Widgets/SCompoundWidget.h"

class SHorizontalBox;

class TYPICALSHOOTER_API SInventoryKeyHintsLine : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SInventoryKeyHintsLine) { }
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetHints(const TArray<FInventoryKeyHint>& InHints);
	const TArray<FInventoryKeyHint>& GetHints() const { return Hints; }

private:
	TArray<FInventoryKeyHint> Hints;
	TSharedPtr<SHorizontalBox> Line;
};
