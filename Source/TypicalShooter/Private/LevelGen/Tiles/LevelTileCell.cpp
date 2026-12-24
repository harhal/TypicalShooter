#include "LevelGen/Tiles/LevelTileCell.h"

#include "LevelGen/Tiles/LevelCoreFootprint.h"
#include "LevelGen/Tiles/LevelTilePreviewSettings.h"

bool LevelTileCells::IsBlocking(const ELevelTileCellRole Role)
{
	return Role == ELevelTileCellRole::Solid || Role == ELevelTileCellRole::Cover;
}

TArray<FHhAxialCoord> LevelTileCells::GetOffsets(const TArray<FLevelTileCell>& Cells)
{
	TArray<FHhAxialCoord> Offsets;
	for (const FLevelTileCell& Cell : Cells)
	{
		Offsets.Add(Cell.Offset);
	}
	return Offsets;
}

TArray<FLevelPlacedTileCell> LevelTileCells::Place(const TArray<FLevelTileCell>& Cells, const FLevelCell& Anchor, const int32 Steps)
{
	TArray<FLevelPlacedTileCell> Placed;
	if (Cells.IsEmpty())
	{
		Placed.Add({Anchor, ELevelTileCellRole::Solid});
		return Placed;
	}
	for (const FLevelTileCell& Cell : Cells)
	{
		const FHhAxialCoord Rotated = LevelCoreFootprint::Rotate(Cell.Offset, Steps);
		const FLevelCell Target(Anchor.Hex.CellCoord.X + Rotated.CellCoord.X, Anchor.Hex.CellCoord.Y + Rotated.CellCoord.Y, Anchor.Layer);
		if (!Placed.ContainsByPredicate([&Target](const FLevelPlacedTileCell& Other) { return Other.Cell == Target; }))
		{
			Placed.Add({Target, Cell.Role});
		}
	}
	return Placed;
}

FLinearColor LevelTileCells::GetColor(const ELevelTileCellRole Role)
{
	const FLinearColor* Color = ULevelTilePreviewSettings::Get().CellRoleColors.Find(Role);
	return Color ? *Color : FLinearColor::White;
}
