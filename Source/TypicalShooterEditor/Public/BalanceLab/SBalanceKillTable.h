// The table of shots, time and grenades to kill every enemy class (BalanceLab R8).

#pragma once

#include "BalanceLab/BalanceKillTable.h"
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SGridPanel;

class SBalanceKillTable : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBalanceKillTable) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetRows(TConstArrayView<FBalanceKillRow> Rows);

private:
	void AddCell(int32 Column, int32 Row, const FText& Text, bool bHeader = false);

	TSharedPtr<SGridPanel> Grid;
};
