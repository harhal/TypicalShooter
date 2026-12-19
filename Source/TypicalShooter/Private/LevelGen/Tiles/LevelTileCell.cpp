#include "LevelGen/Tiles/LevelTileCell.h"

#include "LevelGen/Tiles/LevelCoreFootprint.h"

bool LevelTileCells::IsBlocking(const ELevelTileCellRole Role)
{
	return Role == ELevelTileCellRole::Solid || Role == ELevelTileCellRole::Cover;
}

TArray<FLevelTileCell> LevelTileCells::MakeSolid(const TArray<FHhAxialCoord>& Offsets)
{
	TArray<FLevelTileCell> Cells;
	for (const FHhAxialCoord& Offset : Offsets)
	{
		Cells.Add({Offset, ELevelTileCellRole::Solid});
	}
	return Cells;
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
	switch (Role)
	{
	case ELevelTileCellRole::Solid: return FLinearColor(0.35f, 0.35f, 0.38f);
	case ELevelTileCellRole::Cover: return FLinearColor(0.15f, 0.45f, 0.95f);
	case ELevelTileCellRole::Walkable: return FLinearColor(0.25f, 0.75f, 0.35f);
	case ELevelTileCellRole::Free: return FLinearColor(0.85f, 0.85f, 0.85f);
	case ELevelTileCellRole::SpawnPoint: return FLinearColor(0.95f, 0.2f, 0.2f);
	case ELevelTileCellRole::RewardPoint: return FLinearColor(1.f, 0.75f, 0.1f);
	}
	return FLinearColor::White;
}
