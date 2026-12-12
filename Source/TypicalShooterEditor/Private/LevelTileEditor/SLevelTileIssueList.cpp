#include "SLevelTileIssueList.h"

#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

void SLevelTileIssueList::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SAssignNew(List, SListView<TSharedPtr<FLevelTileIssue>>)
			.ListItemsSource(&Rows)
			.OnGenerateRow(this, &SLevelTileIssueList::MakeRow)
			.SelectionMode(ESelectionMode::None)
		]
		+ SOverlay::Slot()
		.Padding(8.f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("NoIssues", "No issues"))
			.Visibility_Lambda([this] { return Rows.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		]
	];
}

void SLevelTileIssueList::SetIssues(const TArray<FLevelTileIssue>& Issues)
{
	Rows.Reset();
	for (const FLevelTileIssue& Issue : Issues)
	{
		Rows.Add(MakeShared<FLevelTileIssue>(Issue));
	}
	// Errors first.
	Rows.StableSort([](const TSharedPtr<FLevelTileIssue>& A, const TSharedPtr<FLevelTileIssue>& B) { return A->Severity > B->Severity; });
	List->RequestListRefresh();
}

TSharedRef<ITableRow> SLevelTileIssueList::MakeRow(TSharedPtr<FLevelTileIssue> Issue, const TSharedRef<STableViewBase>& Owner) const
{
	const bool bError = Issue->Severity == ELevelTileIssueSeverity::Error;
	return SNew(STableRow<TSharedPtr<FLevelTileIssue>>, Owner)
		.Padding(FMargin(4.f, 2.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SImage).Image(FAppStyle::GetBrush(bError ? "Icons.Error" : "Icons.Warning"))
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Issue->Message)).AutoWrapText(true)
			]
		];
}

#undef LOCTEXT_NAMESPACE
