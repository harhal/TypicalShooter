// The issue list of the level tile asset editors: one row per error / warning, "No issues" when there are none.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class SLevelTileIssueList : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLevelTileIssueList) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetIssues(const TArray<FLevelTileIssue>& Issues);
	int32 GetRowCount() const { return Rows.Num(); }

private:
	TSharedRef<ITableRow> MakeRow(TSharedPtr<FLevelTileIssue> Issue, const TSharedRef<STableViewBase>& Owner) const;

	TArray<TSharedPtr<FLevelTileIssue>> Rows;
	TSharedPtr<SListView<TSharedPtr<FLevelTileIssue>>> List;
};
