// The count of the bench: the item in the slot and every item that upgrades it, with the parts of their numbers.

#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class UItemBench;

class SItemBenchCount : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SItemBenchCount) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UItemBench& InBench);

private:
	void Refresh();
	void AddItem(int32 Node);
	void AddText(const FText& Text, FName Style);

	TWeakObjectPtr<UItemBench> Bench;
	TSharedPtr<SVerticalBox> Rows;
};
