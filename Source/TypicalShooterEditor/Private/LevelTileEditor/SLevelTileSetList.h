// The tile list of the tile set editor (LevelTiles R12): role, name, weight, filters and an issue mark per tile.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class ALevelTileActor;

class SLevelTileSetList : public SCompoundWidget
{
public:
	DECLARE_DELEGATE_OneParam(FOnTile, const TSubclassOf<ALevelTileActor>&);
	struct FTileRow
	{
		TWeakObjectPtr<UClass> Tile;
		ELevelTileRole Role = ELevelTileRole::Floor;
		float Weight = 0.f;
		float Probability = 0.f;
	};

	SLATE_BEGIN_ARGS(SLevelTileSetList) {}
		/** The user picked a tile. */
		SLATE_EVENT(FOnTile, OnSelected)
		/** The user double-clicked a tile. */
		SLATE_EVENT(FOnTile, OnOpened)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Shows role groups with their entries' weights and chances, Selected highlighted. */
	void SetRoles(const TArray<FLevelTileSetRole>& Roles, const TSubclassOf<ALevelTileActor>& Selected);

private:
	using FRow = TSharedPtr<FTileRow>;

	TSharedRef<ITableRow> MakeRow(FRow Row, const TSharedRef<STableViewBase>& Owner) const;

	TArray<FRow> Rows;
	TSharedPtr<SListView<FRow>> List;
	FOnTile OnSelected;
	FOnTile OnOpened;
};
