// What is wrong with the item: a row for every problem, a calm line when there is none.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;

class SItemProblemList : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SItemProblemList) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetProblems(const TArray<FString>& Problems);
	int32 GetRowCount() const { return RowCount; }

private:
	void AddRow(EVisibility IconVisibility, const FText& Text);

	TSharedPtr<SVerticalBox> Rows;
	int32 RowCount = 0;
};
