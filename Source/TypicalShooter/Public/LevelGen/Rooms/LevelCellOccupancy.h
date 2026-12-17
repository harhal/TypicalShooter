// One tile per cell (TileOccupancy R1): which tile took each cell of a layered level. Every tile placement claims its cells
// here and skips taken ones; slot objects (mechanisms, puzzle triggers) stand in tiles' slots and take no cell.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelCell.h"
#include "LevelGen/Tiles/LevelTile.h"

struct FLevelRoomLayout;

struct TYPICALSHOOTER_API FLevelCellOccupancy
{
	bool IsFree(const FLevelCell& Cell) const { return !Roles.Contains(Cell); }

	/** Whether every one of Cells is free. */
	bool AreFree(const TArray<FLevelCell>& Cells) const;

	/** Takes Cells for a tile of Role if all of them are free; takes nothing otherwise. */
	bool Claim(const TArray<FLevelCell>& Cells, ELevelTileRole Role);

	/** The role of the tile on Cell, unset if it is free. */
	TOptional<ELevelTileRole> GetRole(const FLevelCell& Cell) const;

	/** Every taken cell. */
	TSet<FLevelCell> GetCells() const;

private:
	TMap<FLevelCell, ELevelTileRole> Roles;
};

namespace LevelCellOccupancy
{
	/** The structure, first of all (TileOccupancy R2): every ramp and stair cell, as the Elevator role. */
	TYPICALSHOOTER_API FLevelCellOccupancy ClaimStructure(const FLevelRoomLayout& Layout);
}
