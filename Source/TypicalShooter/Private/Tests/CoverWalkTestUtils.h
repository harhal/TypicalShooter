// Test-side check that cover walls cut no arena apart (TileOccupancy R8): every part of every arena cell (a cell with a
// slab or a corner is two parts, split at its walls) is reached from the arena's first cell through faces.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

namespace CoverWalkTest
{
	/** Face F lies between corners F - 1 and F: inside when both lie on the walk from FirstWall up to SecondWall. */
	inline bool IsFaceInside(const TArray<int32>& Walls, const int32 Face, const int32 FirstWall, const int32 SecondWall)
	{
		const int32 Span = (SecondWall - FirstWall + 6) % 6;
		const int32 Start = (Face - 1 - FirstWall + 6) % 6;
		return Start < Span;
	}

	/** Which part of its cell a face opens on, from the wall corners alone (independent of GetCoverSide). */
	inline int32 PartOf(const FLevelCoverSpot* Spot, const int32 Face)
	{
		if (!Spot)
		{
			return 0;
		}
		const TArray<int32> Walls = LevelRooms::GetCoverWallCorners(*Spot);
		return Walls.Num() == 2 && IsFaceInside(Walls, Face, Walls[0], Walls[1]) ? 1 : 0;
	}

	inline int32 PartCount(const FLevelCoverSpot* Spot)
	{
		return Spot && LevelRooms::GetCoverWallCorners(*Spot).Num() == 2 ? 2 : 1;
	}

	inline bool IsWalkable(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		const TArray<FLevelCell>& Cells = Layout.Blocks[Arena].Cells;
		TMap<FLevelCell, const FLevelCoverSpot*> CoverAt;
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			CoverAt.Add(Spot.Cell, &Spot);
		}
		auto Find = [&CoverAt](const FLevelCell& Cell) { const FLevelCoverSpot* const* Found = CoverAt.Find(Cell); return Found ? *Found : nullptr; };
		int32 Parts = 0;
		for (const FLevelCell& Cell : Cells)
		{
			Parts += PartCount(Find(Cell));
		}
		using FPart = TPair<FLevelCell, int32>;
		TSet<FPart> Reached{FPart(Cells[0], 0)};
		TArray<FPart> Open{FPart(Cells[0], 0)};
		auto Visit = [&](const FPart& Part) { if (!Reached.Contains(Part)) { Reached.Add(Part); Open.Add(Part); } };
		while (!Open.IsEmpty())
		{
			const FPart Part = Open.Pop();
			const FLevelCoverSpot* Spot = Find(Part.Key);
			for (int32 Face = 0; Face < 6; ++Face)
			{
				const FLevelCell Next = LevelCells::GetNeighbor(Part.Key, LevelCells::FromIndex(Face));
				if (PartOf(Spot, Face) == Part.Value && Layout.GetBlockAt(Next) == Arena)
				{
					Visit(FPart(Next, PartOf(Find(Next), (Face + 3) % 6)));
				}
			}
			for (const FLevelRamp& Ramp : Layout.Blocks[Arena].Ramps)
			{
				// Up or down a two layer arena's ramp (no cover on either end).
				if (Ramp.Cell == Part.Key)
				{
					Visit(FPart(LevelRooms::GetRampTop(Ramp), 0));
				}
				else if (LevelRooms::GetRampTop(Ramp) == Part.Key)
				{
					Visit(FPart(Ramp.Cell, 0));
				}
			}
		}
		return Reached.Num() == Parts;
	}
}
