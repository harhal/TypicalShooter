#include "LevelGen/Rooms/LevelRoomShafts.h"

#include "Algo/AllOf.h"

namespace LevelRoomShaftsImpl
{
	struct FShaftSpot
	{
		FLevelCell Cell;
		ELevelCellDir Dir;
	};

	TArray<FShaftSpot> FindSpots(const FLevelRoomLayout& Layout, const int32 Anchor, FRandomStream& Random)
	{
		TArray<FShaftSpot> Spots;
		for (const FLevelCell& Cell : Layout.Blocks[Anchor].Cells)
		{
			for (int32 Face = 0; Face < HexFaces::Num && !Layout.IsStairCell(Cell); ++Face)
			{
				const ELevelCellDir Dir = LevelCells::FromIndex(Face);
				const TArray<FLevelCell> Column = LevelRooms::MakeShaftColumn(Layout, LevelCells::GetNeighbor(Cell, Dir).Hex);
				if (Algo::AllOf(Column, [&Layout](const FLevelCell& Free) { return Layout.IsFree(Free); }))
				{
					Spots.Add({Cell, Dir});
				}
			}
		}
		for (int32 Index = Spots.Num() - 1; Index > 0; --Index)
		{
			Spots.Swap(Index, Random.RandRange(0, Index));
		}
		return Spots;
	}
}

namespace LevelRooms
{
	TArray<FLevelCell> MakeShaftColumn(const FLevelRoomLayout& Layout, const FHhAxialCoord& Hex)
	{
		TArray<FLevelCell> Column;
		for (int32 Layer = 0; Layer < Layout.Space.LayerCount; ++Layer)
		{
			Column.Add({Hex, Layer});
		}
		return Column;
	}

	int32 GetCabArrivalLayer(const FLevelRoomLayout& Layout, const int32 Shaft)
	{
		const int32 DoorLayer = Layout.GetElevatorCell(Shaft).Layer;
		int32 Best = DoorLayer;
		for (const FLevelCell& Cell : Layout.Blocks[Shaft].Cells)
		{
			const int32 Distance = FMath::Abs(Cell.Layer - DoorLayer);
			const int32 BestDistance = FMath::Abs(Best - DoorLayer);
			if (Distance > BestDistance || (Distance == BestDistance && Cell.Layer < Best))
			{
				Best = Cell.Layer;
			}
		}
		return Best;
	}

	int32 AttachShaft(FLevelRoomLayout& Layout, const int32 Anchor, const ELevelRoomKind Kind, const int32 Zone, const ELevelDoorState State,
		FRandomStream& Random)
	{
		for (const LevelRoomShaftsImpl::FShaftSpot& Spot : LevelRoomShaftsImpl::FindSpots(Layout, Anchor, Random))
		{
			const int32 Block = Layout.AddBlock(Kind, MakeShaftColumn(Layout, LevelCells::GetNeighbor(Spot.Cell, Spot.Dir).Hex), Zone);
			if (AddDoor(Layout, Spot.Cell, Spot.Dir, State) != INDEX_NONE)
			{
				return Block;
			}
			Layout.RemoveLastBlock();
		}
		return INDEX_NONE;
	}
}
