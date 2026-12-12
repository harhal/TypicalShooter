// The tile list of the tile set editor (LevelTiles R12): role, name, weight, filters and an issue mark per tile.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class ULevelTile;

class SLevelTileSetList : public SCompoundWidget
{
public:
	DECLARE_DELEGATE_OneParam(FOnTile, const ULevelTile*);

	SLATE_BEGIN_ARGS(SLevelTileSetList) {}
		/** The user picked a tile. */
		SLATE_EVENT(FOnTile, OnSelected)
		/** The user double-clicked a tile. */
		SLATE_EVENT(FOnTile, OnOpened)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Shows Tiles (in this order) with Selected highlighted. */
	void SetTiles(const TArray<const ULevelTile*>& Tiles, const ULevelTile* Selected);

private:
	using FRow = TSharedPtr<TWeakObjectPtr<const ULevelTile>>;

	TSharedRef<ITableRow> MakeRow(FRow Row, const TSharedRef<STableViewBase>& Owner) const;

	TArray<FRow> Rows;
	TSharedPtr<SListView<FRow>> List;
	FOnTile OnSelected;
	FOnTile OnOpened;
};
