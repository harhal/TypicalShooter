#include "LevelGen/Tiles/LevelCoreFootprint.h"

#include "Hex/HexFaces.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"

namespace LevelCoreFootprint
{
	FHhAxialCoord Rotate(const FHhAxialCoord& Offset, const int32 Steps)
	{
		int32 Q = Offset.CellCoord.X;
		int32 R = Offset.CellCoord.Y;
		for (int32 Step = 0; Step < ((Steps % HexFaces::Num) + HexFaces::Num) % HexFaces::Num; ++Step)
		{
			// Clockwise: Right (1, 0) -> BottomRight (0, 1).
			const int32 NewQ = -R;
			R = Q + R;
			Q = NewQ;
		}
		return FHhAxialCoord(Q, R);
	}

	TArray<FLevelCell> GetCells(const TArray<FHhAxialCoord>& Footprint, const FLevelCell& Anchor, const int32 Steps)
	{
		TArray<FLevelCell> Cells;
		if (Footprint.IsEmpty())
		{
			Cells.Add(Anchor);
			return Cells;
		}
		for (const FHhAxialCoord& Offset : Footprint)
		{
			const FHhAxialCoord Rotated = Rotate(Offset, Steps);
			Cells.AddUnique(FLevelCell(Anchor.Hex.CellCoord.X + Rotated.CellCoord.X, Anchor.Hex.CellCoord.Y + Rotated.CellCoord.Y, Anchor.Layer));
		}
		return Cells;
	}

	FHhAxialCoord FindOffset(const FVector& Local, const FLevelRoomGeometry& Geometry)
	{
		FLevelRoomGeometry AtOrigin = Geometry;
		AtOrigin.Origin = FVector::ZeroVector;
		return AtOrigin.FindCell(Local + AtOrigin.GetCellLocation(FLevelCell(0, 0, 0))).Hex;
	}
}
