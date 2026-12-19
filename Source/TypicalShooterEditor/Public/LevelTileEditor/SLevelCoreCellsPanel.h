// The "Cells" tab of the core editor (CoreEditor R4): a palette of cell roles, a hex grid of offsets around the anchor
// (left click paints the brush's role, right click erases) and "From Prefab". Cells are read from the core when painted.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "InputCoreTypes.h"
#include "LevelGen/Tiles/LevelTileCell.h"
#include "Widgets/SCompoundWidget.h"

class ULevelCellsTile;
class SLevelCoreCell;

class TYPICALSHOOTEREDITOR_API SLevelCoreCellsPanel : public SCompoundWidget
{
public:
	/** Rings of offsets around the anchor the grid shows. */
	static constexpr int32 Radius = 3;

	SLATE_BEGIN_ARGS(SLevelCoreCellsPanel) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ULevelCellsTile>, Core)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	ELevelTileCellRole GetBrush() const { return Brush; }
	void SetBrush(ELevelTileCellRole Role) { Brush = Role; }

	/** What a click on the cell at Offset does: the left button paints the brush, the right one erases. */
	void HandleCellClicked(const FHhAxialCoord& Offset, const FKey& Button);

	/** Marks the cells under the prefab's points (LevelCoreCellsEdit::FillFromPrefab); the cells changed. */
	int32 FillFromPrefab();

	/** The grid's cells, one per offset within Radius. */
	const TArray<TSharedRef<SLevelCoreCell>>& GetCells() const { return Cells; }
	/** The role the grid shows at Offset (unset: not the core's or off the grid). */
	TOptional<ELevelTileCellRole> GetShownRole(const FHhAxialCoord& Offset) const;
	/** The prefab's puzzle slots standing on the cell at Offset (LevelCoreSlots; view only). */
	int32 GetSlotCount(const FHhAxialCoord& Offset) const;
	/** The facings (0-5) of a structure's parts standing on the cell at Offset (CoreEditor R6); empty for cores. */
	TArray<int32> GetPartFacings(const FHhAxialCoord& Offset) const;

private:
	TSharedRef<SWidget> MakePalette();
	TSharedRef<SWidget> MakeGrid();

	TWeakObjectPtr<ULevelCellsTile> Core;
	ELevelTileCellRole Brush = ELevelTileCellRole::Solid;
	TArray<TSharedRef<SLevelCoreCell>> Cells;
	/** Slots per offset of the prefab they were counted for. */
	mutable TMap<FHhAxialCoord, int32> SlotCounts;
	mutable TWeakObjectPtr<const UClass> CountedPrefab;
	mutable bool bSlotsCounted = false;
};
