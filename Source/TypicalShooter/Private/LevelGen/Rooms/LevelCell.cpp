#include "LevelGen/Rooms/LevelCell.h"

#include "HhGridFunctions.h"

FString FLevelCell::ToString() const
{
	return FString::Printf(TEXT("(%d, %d, L%d)"), Hex.CellCoord.X, Hex.CellCoord.Y, Layer);
}

namespace LevelCells
{
	ELevelCellDir Opposite(const ELevelCellDir Dir)
	{
		switch (Dir)
		{
		case ELevelCellDir::Up: return ELevelCellDir::Down;
		case ELevelCellDir::Down: return ELevelCellDir::Up;
		default: return FromFace(HexFaces::Opposite(ToFace(Dir)));
		}
	}

	FLevelCell GetNeighbor(const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		switch (Dir)
		{
		case ELevelCellDir::Up: return FLevelCell(Cell.Hex, Cell.Layer + 1);
		case ELevelCellDir::Down: return FLevelCell(Cell.Hex, Cell.Layer - 1);
		default: return FLevelCell(HexFaces::GetNeighbor(Cell.Hex, ToFace(Dir)), Cell.Layer);
		}
	}

	bool DirTowards(const FLevelCell& From, const FLevelCell& To, ELevelCellDir& OutDir)
	{
		if (From.Hex == To.Hex)
		{
			const int32 Delta = To.Layer - From.Layer;
			OutDir = Delta > 0 ? ELevelCellDir::Up : ELevelCellDir::Down;
			return FMath::Abs(Delta) == 1;
		}
		EHexFace Face;
		if (From.Layer != To.Layer || !HexFaces::FaceTowards(From.Hex, To.Hex, Face))
		{
			return false;
		}
		OutDir = FromFace(Face);
		return true;
	}

	TArray<FLevelCell> GetFaceNeighbors(const FLevelCell& Cell)
	{
		TArray<FLevelCell> Neighbors;
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			Neighbors.Add(GetNeighbor(Cell, FromIndex(Index)));
		}
		return Neighbors;
	}
}

bool FLevelCellSpace::Contains(const FLevelCell& Cell) const
{
	return Cell.Layer >= 0 && Cell.Layer < LayerCount && UHhGridFunctions::GetHexDistance(Cell.Hex, FHhAxialCoord(0, 0)) <= Radius;
}

TArray<FLevelCell> FLevelCellSpace::GetCells() const
{
	TArray<FHhAxialCoord> Region;
	const int32 Count = UHhGridFunctions::GetHexSpiralLength(FMath::Max(Radius, 0));
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Region.Add(UHhGridFunctions::MakeHexAxialCoordFromSpiral(Index));
	}
	TArray<FLevelCell> Cells;
	Cells.Reserve(Region.Num() * LayerCount);
	for (int32 Layer = 0; Layer < LayerCount; ++Layer)
	{
		for (const FHhAxialCoord& Hex : Region)
		{
			Cells.Emplace(Hex, Layer);
		}
	}
	return Cells;
}

TArray<FLevelCell> FLevelCellSpace::GetNeighbors(const FLevelCell& Cell) const
{
	TArray<FLevelCell> Neighbors;
	for (int32 Index = 0; Index < LevelCells::NumDirs; ++Index)
	{
		const FLevelCell Neighbor = LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Index));
		if (Contains(Neighbor))
		{
			Neighbors.Add(Neighbor);
		}
	}
	return Neighbors;
}
