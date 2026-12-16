#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

#include "Algo/AllOf.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"

namespace LevelRoomTwoLayerArenasImpl
{
	/** The terrace takes at least one cell, the floor keeps at least two: smaller floors have no room for both. */
	constexpr int32 SmallestFloor = 3;

	/** How far Cell lies along face Dir (cube coordinates dotted with the face's step). */
	int32 Along(const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const FLevelCell Origin(0, 0, Cell.Layer);
		const FIntVector2 Step = LevelCells::GetNeighbor(Origin, Dir).Hex.CellCoord;
		const FIntVector2 At = Cell.Hex.CellCoord;
		return At.X * Step.X + At.Y * Step.Y + (-At.X - At.Y) * (-Step.X - Step.Y);
	}

	bool IsJoined(const TArray<FLevelCell>& Cells)
	{
		TSet<FLevelCell> Reached{Cells[0]};
		TArray<FLevelCell> Open{Cells[0]};
		while (!Open.IsEmpty())
		{
			const FLevelCell Cell = Open.Pop();
			for (int32 Face = 0; Face < HexFaces::Num; ++Face)
			{
				const FLevelCell Next = LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face));
				if (Cells.Contains(Next) && !Reached.Contains(Next))
				{
					Reached.Add(Next);
					Open.Add(Next);
				}
			}
		}
		return Reached.Num() == Cells.Num();
	}

	/** Floor cells under the terrace: the ones farthest along face Dir; empty if they are not joined. */
	TArray<FLevelCell> PickTerraceColumns(const TArray<FLevelCell>& Floor, const ELevelCellDir Dir, const float TerraceShare)
	{
		TArray<FLevelCell> Sorted = Floor;
		Sorted.StableSort([Dir](const FLevelCell& A, const FLevelCell& B) { return Along(A, Dir) > Along(B, Dir); });
		const int32 Count = FMath::Clamp(FMath::FloorToInt32(Floor.Num() * TerraceShare), 1, Floor.Num() - 2);
		Sorted.SetNum(Count);
		return IsJoined(Sorted) ? Sorted : TArray<FLevelCell>();
	}

	/** A ramp from a floor cell not under the terrace up onto it, walked onto from the floor, not at a door. */
	TArray<FLevelRamp> FindRamps(const FLevelRoomLayout& Layout, const TArray<FLevelCell>& Floor, const TArray<FLevelCell>& Columns)
	{
		TArray<FLevelRamp> Ramps;
		for (const FLevelCell& Cell : Floor)
		{
			if (Columns.Contains(Cell) || Layout.HasDoorAt(Cell))
			{
				continue;
			}
			for (int32 Face = 0; Face < HexFaces::Num; ++Face)
			{
				const ELevelCellDir Uphill = LevelCells::FromIndex(Face);
				const FLevelCell Low = LevelCells::GetNeighbor(Cell, LevelCells::Opposite(Uphill));
				if (Columns.Contains(LevelCells::GetNeighbor(Cell, Uphill)) && Floor.Contains(Low) && !Columns.Contains(Low))
				{
					Ramps.Add({Cell, Uphill});
				}
			}
		}
		return Ramps;
	}

	TArray<FLevelCell> Above(const TArray<FLevelCell>& Cells)
	{
		TArray<FLevelCell> Result;
		for (const FLevelCell& Cell : Cells)
		{
			Result.Add(LevelCells::GetNeighbor(Cell, ELevelCellDir::Up));
		}
		return Result;
	}
}

namespace LevelRooms
{
	FLevelCell GetRampTop(const FLevelRamp& Ramp)
	{
		return LevelCells::GetNeighbor(LevelCells::GetNeighbor(Ramp.Cell, ELevelCellDir::Up), Ramp.Uphill);
	}

	bool RaiseArena(FLevelRoomLayout& Layout, const int32 Arena, const FLevelTwoLayerParams& Params, FRandomStream& Random)
	{
		using namespace LevelRoomTwoLayerArenasImpl;
		const TArray<FLevelCell> Floor = Layout.Blocks[Arena].Cells;
		const TArray<FLevelCell> Up = Above(Floor);
		if (Floor.Num() < FMath::Max(Params.MinFloorCells, SmallestFloor)
			|| !Algo::AllOf(Up, [&Layout](const FLevelCell& Cell) { return Layout.IsFree(Cell); }))
		{
			return false;
		}
		// The terrace towards a random face; the next faces in turn while none fits.
		const int32 FirstFace = Random.RandRange(0, HexFaces::Num - 1);
		for (int32 Step = 0; Step < HexFaces::Num; ++Step)
		{
			const TArray<FLevelCell> Columns = PickTerraceColumns(Floor, LevelCells::FromIndex((FirstFace + Step) % HexFaces::Num), Params.TerraceShare);
			const TArray<FLevelRamp> Ramps = Columns.IsEmpty() ? TArray<FLevelRamp>() : FindRamps(Layout, Floor, Columns);
			if (!Ramps.IsEmpty())
			{
				Layout.AddCells(Arena, Above(Columns));
				Layout.Blocks[Arena].Ramps.Add(Ramps[Random.RandRange(0, Ramps.Num() - 1)]);
				Layout.AddAir(Arena, Up);
				return true;
			}
		}
		return false;
	}
}
