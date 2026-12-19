#include "LevelGen/Rooms/LevelCellOccupancy.h"

#include "Algo/AllOf.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

bool FLevelCellOccupancy::AreFree(const TArray<FLevelCell>& Cells) const
{
	return Algo::AllOf(Cells, [this](const FLevelCell& Cell) { return IsFree(Cell); });
}

bool FLevelCellOccupancy::Claim(const TArray<FLevelCell>& Cells, const ELevelTileRole Role)
{
	if (!AreFree(Cells))
	{
		return false;
	}
	for (const FLevelCell& Cell : Cells)
	{
		Roles.Add(Cell, Role);
	}
	return true;
}

TOptional<ELevelTileRole> FLevelCellOccupancy::GetRole(const FLevelCell& Cell) const
{
	const ELevelTileRole* Role = Roles.Find(Cell);
	return Role ? TOptional<ELevelTileRole>(*Role) : TOptional<ELevelTileRole>();
}

TSet<FLevelCell> FLevelCellOccupancy::GetCells() const
{
	TSet<FLevelCell> Cells;
	Roles.GetKeys(Cells);
	return Cells;
}

FLevelCellOccupancy LevelCellOccupancy::ClaimStructure(const FLevelRoomLayout& Layout)
{
	FLevelCellOccupancy Occupancy;
	for (const FLevelBlock& Block : Layout.Blocks)
	{
		for (const FLevelCell& Cell : Block.Cells)
		{
			if (Layout.IsRampCell(Cell) || Layout.IsStairCell(Cell))
			{
				Occupancy.Claim({Cell}, ELevelTileRole::Elevator);
			}
		}
	}
	return Occupancy;
}
