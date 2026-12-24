#include "BalanceLab/SBalanceKillTable.h"

#include "BalanceLab/BalanceAxis.h"
#include "BalanceLab/BalanceLabLookSettings.h"
#include "EditorLook/EditorLook.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

namespace BalanceKillTablePanelPrivate
{
	/** "12.4 (10-15)": on average, without crits as the upper or lower end, 9 kills of 10. */
	FText FormatShots(const TOptional<FBalanceShotsToKill>& Shots)
	{
		return Shots ? FText::Format(BalanceText::Get(EBalanceText::ShotsFormat), BalanceAxes::FormatValue(Shots->Average), FText::AsNumber(Shots->WithoutCrits),
			FText::AsNumber(Shots->WorstTail)) : BalanceText::Get(EBalanceText::Missing);
	}

	FText FormatTime(const TOptional<FBalanceTimeToKill>& Time)
	{
		return Time ? FText::Format(BalanceText::Get(EBalanceText::TimeFormat), BalanceAxes::FormatValue(Time->Average)) : BalanceText::Get(EBalanceText::Missing);
	}

	FText FormatCost(const TOptional<FBalanceTimeToKill>& Time)
	{
		return Time ? FText::Format(BalanceText::Get(EBalanceText::CostFormat), BalanceAxes::FormatValue(Time->Magazines), BalanceAxes::FormatValue(Time->SourceCharges)) : BalanceText::Get(EBalanceText::Missing);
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
	const FText Headers[] = { BalanceText::Get(EBalanceText::EnemyColumn), BalanceText::Get(EBalanceText::HealthColumn), BalanceText::Get(EBalanceText::BodyShotsColumn),
		BalanceText::Get(EBalanceText::BodyTimeColumn), BalanceText::Get(EBalanceText::HeadShotsColumn), BalanceText::Get(EBalanceText::HeadTimeColumn),
		BalanceText::Get(EBalanceText::CostColumn), BalanceText::Get(EBalanceText::GrenadesColumn) };
	for (int32 Column = 0; Column < UE_ARRAY_COUNT(Headers); ++Column)
	{
		AddCell(Column, 0, Headers[Column], true);
	}
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FBalanceKillRow& Row = Rows[Index];
		const FText Cells[] = { Row.Enemy, BalanceAxes::FormatValue(Row.Health), FormatShots(Row.Body), FormatTime(Row.BodyTime), FormatShots(Row.Head),
			FormatTime(Row.HeadTime), FormatCost(Row.BodyTime), Row.Grenades ? FText::AsNumber(*Row.Grenades) : BalanceText::Get(EBalanceText::Missing) };
		for (int32 Column = 0; Column < UE_ARRAY_COUNT(Cells); ++Column)
		{
			AddCell(Column, Index + 1, Cells[Column]);
		}
	}
}

void SBalanceKillTable::AddCell(const int32 Column, const int32 Row, const FText& Text, const bool bHeader)
{
	Grid->AddSlot(Column, Row).Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::Tiny)).HAlign(Column == 0 ? HAlign_Left : HAlign_Right)
	[
		SNew(STextBlock).Text(Text).ColorAndOpacity(bHeader ? FSlateColor::UseSubduedForeground() : FSlateColor::UseForeground())
	];
}
