// The "Issues" tab of a tile's blueprint window (TileActor R8): where the tile is shown (room kind, layers, a core's turn)
// over the list of its issues.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "Widgets/SCompoundWidget.h"

class FLevelTileBlueprintPreview;
class SLevelTileIssueList;
struct FLevelTilePreviewView;

class SLevelTileBlueprintIssues : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SLevelTileBlueprintIssues) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FLevelTileBlueprintPreview>& InPreview);

private:
	TSharedRef<SWidget> MakeView();
	TSharedRef<SWidget> MakeRoomKindMenu();
	/** A labelled number of the view. */
	TSharedRef<SWidget> MakeNumber(const FText& Label, const FText& Tip, int32 Min, int32 Max, int32 FLevelTilePreviewView::* Value);
	void SetRoomKind(ELevelRoomKind Kind);
	FLevelTilePreviewView GetView() const;
	void ShowIssues();

	TWeakPtr<FLevelTileBlueprintPreview> Preview;
	TSharedPtr<SLevelTileIssueList> List;
};
