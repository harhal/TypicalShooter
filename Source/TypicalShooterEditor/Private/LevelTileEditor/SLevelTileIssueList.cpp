#include "SLevelTileIssueList.h"

#include "EditorLook/EditorLook.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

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
		.Padding(EditorLook::Padding(EEditorSpace::Normal))
		[
			SNew(STextBlock)
			.Text(LevelTileEditorText::Get(ELevelTileEditorText::NoIssues))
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
		.Padding(EditorLook::Padding(EEditorSpace::Small, EEditorSpace::Tiny))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(EditorLook::Padding(EEditorSpace::None, EEditorSpace::None, EEditorSpace::Medium, EEditorSpace::None))
			[
				SNew(SImage).Image(EditorLook::GetBrush(bError ? EEditorIcon::Error : EEditorIcon::Warning))
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Issue->Message)).AutoWrapText(true)
			]
		];
}
