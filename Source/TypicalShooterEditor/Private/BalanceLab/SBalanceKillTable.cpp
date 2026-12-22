#include "BalanceLab/SBalanceKillTable.h"

#include "BalanceLab/BalanceAxis.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "BalanceLab"

namespace BalanceKillTablePanelPrivate
{
	const FText Missing = FText::FromString(TEXT("-"));

	/** "12.4 (10-15)": on average, without crits as the upper or lower end, 9 kills of 10. */
	FText FormatShots(const TOptional<FBalanceShotsToKill>& Shots)
	{
		return Shots ? FText::Format(LOCTEXT("Shots", "{0}  ({1} / {2})"), BalanceAxes::FormatValue(Shots->Average), FText::AsNumber(Shots->WithoutCrits),
			FText::AsNumber(Shots->Worst10Percent)) : Missing;
	}

	FText FormatTime(const TOptional<FBalanceTimeToKill>& Time)
	{
		return Time ? FText::Format(LOCTEXT("Time", "{0} s"), BalanceAxes::FormatValue(Time->Average)) : Missing;
	}

	FText FormatCost(const TOptional<FBalanceTimeToKill>& Time)
	{
		return Time ? FText::Format(LOCTEXT("Cost", "{0} / {1}"), BalanceAxes::FormatValue(Time->Magazines), BalanceAxes::FormatValue(Time->SourceCharges)) : Missing;
	}
}

void SBalanceKillTable::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot()
		[
			SAssignNew(Grid, SGridPanel)
		]
	];
}

void SBalanceKillTable::SetRows(const TConstArrayView<FBalanceKillRow> Rows)
{
	using namespace BalanceKillTablePanelPrivate;
	Grid->ClearChildren();
	const FText Headers[] = { LOCTEXT("Enemy", "Enemy"), LOCTEXT("Health", "Health"), LOCTEXT("Body", "Body shots (no crits / worst 10%)"),
		LOCTEXT("BodyTime", "Time"), LOCTEXT("Head", "Headshots (no crits / worst 10%)"), LOCTEXT("HeadTime", "Time"),
		LOCTEXT("CostHeader", "Magazines / charges"), LOCTEXT("Grenades", "Grenades") };
	for (int32 Column = 0; Column < UE_ARRAY_COUNT(Headers); ++Column)
	{
		AddCell(Column, 0, Headers[Column], true);
	}
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FBalanceKillRow& Row = Rows[Index];
		const FText Cells[] = { Row.Enemy, BalanceAxes::FormatValue(Row.Health), FormatShots(Row.Body), FormatTime(Row.BodyTime), FormatShots(Row.Head),
			FormatTime(Row.HeadTime), FormatCost(Row.BodyTime), Row.Grenades ? FText::AsNumber(*Row.Grenades) : Missing };
		for (int32 Column = 0; Column < UE_ARRAY_COUNT(Cells); ++Column)
		{
			AddCell(Column, Index + 1, Cells[Column]);
		}
	}
}

void SBalanceKillTable::AddCell(const int32 Column, const int32 Row, const FText& Text, const bool bHeader)
{
	Grid->AddSlot(Column, Row).Padding(8.f, 2.f).HAlign(Column == 0 ? HAlign_Left : HAlign_Right)
	[
		SNew(STextBlock).Text(Text).ColorAndOpacity(bHeader ? FSlateColor::UseSubduedForeground() : FSlateColor::UseForeground())
	];
}

#undef LOCTEXT_NAMESPACE
