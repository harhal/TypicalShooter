#include "LevelGen/Rooms/LevelRoomCoverArrangement.h"

#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"

namespace LevelCoverArrangementImpl
{
	constexpr int32 FaceCount = 6;
	/** |cos| between a slab's across direction and the way to the middle that counts as facing it. */
	constexpr double FacingCos = 0.75;

	FVector2D FaceDirection(const int32 Face)
	{
		const double Yaw = FMath::DegreesToRadians(60.0 * Face);
		return FVector2D(FMath::Cos(Yaw), FMath::Sin(Yaw));
	}

	/** The two ends of the slab's face; false when its cell is not in the frame. */
	bool GetEnds(const FLevelCoverArenaFrame& Frame, const FLevelCoverSpot& Slab, FVector2D& OutA, FVector2D& OutB)
	{
		const FVector2D* Centre = Frame.Positions.Find(Slab.Cell);
		if (!Centre)
		{
			return false;
		}
		const int32 Face = static_cast<int32>(Slab.Dir);
		OutA = *Centre + LevelCorridorOutline::GetCorner(Face - 1);
		OutB = *Centre + LevelCorridorOutline::GetCorner(Face);
		return true;
	}

	/** A cell of Spot shares a face with a cell of a piece in Placed (TileOccupancy R3a: no piece shares a cell). */
	bool IsChained(const FLevelCoverSpot& Spot, const TArray<FLevelCoverSpot>& Placed)
	{
		TSet<FLevelCell> Next;
		for (const FLevelCell& Cell : LevelRooms::GetCoverCells(Spot))
		{
			for (int32 Face = 0; Face < FaceCount; ++Face)
			{
				Next.Add(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face)));
			}
		}
		return Placed.ContainsByPredicate([&Next](const FLevelCoverSpot& Other)
		{
			return LevelRooms::GetCoverCells(Other).ContainsByPredicate([&Next](const FLevelCell& Cell) { return Next.Contains(Cell); });
		});
	}

	/** All six neighbours of Cell are cells of the arena: away from its walls. */
	bool IsInner(const FLevelCoverArenaFrame& Frame, const FLevelCell& Cell)
	{
		for (int32 Face = 0; Face < FaceCount; ++Face)
		{
			if (!Frame.Positions.Contains(LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face))))
			{
				return false;
			}
		}
		return true;
	}

	bool IsFacingMiddle(const FLevelCoverArenaFrame& Frame, const FLevelCoverSpot& Slab)
	{
		FVector2D A, B;
		if (!GetEnds(Frame, Slab, A, B))
		{
			return false;
		}
		const FVector2D ToMiddle = Frame.Middle - (A + B) * 0.5;
		return ToMiddle.Size() > 0.1
			&& FMath::Abs(FVector2D::DotProduct(FaceDirection(static_cast<int32>(Slab.Dir)), ToMiddle.GetSafeNormal())) >= FacingCos;
	}

	/** The corner's point turned to the arena's middle: it covers its inside from the middle (R7). */
	bool IsCornerFacingMiddle(const FLevelCoverArenaFrame& Frame, const FLevelCoverSpot& Corner)
	{
		const FVector2D* Centre = Frame.Positions.Find(Corner.Cell);
		if (!Centre)
		{
			return false;
		}
		const FVector2D ToMiddle = Frame.Middle - *Centre;
		return ToMiddle.Size() > 0.1
			&& FVector2D::DotProduct(LevelCorridorOutline::GetCorner(static_cast<int32>(Corner.Dir)).GetSafeNormal(), ToMiddle.GetSafeNormal()) >= FacingCos;
	}

	TSet<FLevelCell> FindEntrance(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		TSet<FLevelCell> DoorCells;
		for (const FLevelDoor& Door : Layout.Doors)
		{
			for (const FLevelCell& Cell : {Door.Cell, Door.GetOtherCell()})
			{
				if (Layout.GetBlockAt(Cell) == Arena)
				{
					DoorCells.Add(Cell);
				}
			}
		}
		TSet<FLevelCell> Entrance;
		for (const FLevelCell& Cell : DoorCells)
		{
			for (int32 Face = 0; Face < FaceCount; ++Face)
			{
				const FLevelCell Next = LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face));
				if (Layout.GetBlockAt(Next) == Arena && !DoorCells.Contains(Next))
				{
					Entrance.Add(Next);
				}
			}
		}
		return Entrance;
	}
}

namespace LevelCoverArrangement
{
	FLevelCoverArenaFrame MakeFrame(const FLevelRoomLayout& Layout, const int32 Arena)
	{
		FLevelCoverArenaFrame Frame;
		const TArray<FLevelCell>& Cells = Layout.Blocks[Arena].Cells;
		if (Cells.IsEmpty())
		{
			return Frame;
		}
		// Walk the arena from its first cell: a step through face F moves sqrt(3) along yaw 60 F.
		Frame.Positions.Add(Cells[0], FVector2D::ZeroVector);
		TArray<FLevelCell> Open{Cells[0]};
		while (!Open.IsEmpty())
		{
			const FLevelCell Cell = Open.Pop();
			const FVector2D Position = Frame.Positions[Cell];
			for (int32 Face = 0; Face < LevelCoverArrangementImpl::FaceCount; ++Face)
			{
				const FLevelCell Next = LevelCells::GetNeighbor(Cell, LevelCells::FromIndex(Face));
				if (Layout.GetBlockAt(Next) == Arena && !Frame.Positions.Contains(Next))
				{
					Frame.Positions.Add(Next, Position + LevelCoverArrangementImpl::FaceDirection(Face) * UE_SQRT_3);
					Open.Add(Next);
				}
			}
		}
		for (const TPair<FLevelCell, FVector2D>& Position : Frame.Positions)
		{
			Frame.Middle += Position.Value / Frame.Positions.Num();
		}
		Frame.Entrance = LevelCoverArrangementImpl::FindEntrance(Layout, Arena);
		return Frame;
	}

	double GetWeight(const FLevelCoverArenaFrame& Frame, const FLevelCoverSpot& Spot, const TArray<FLevelCoverSpot>& Placed,
		const FLevelCoverParams& Params)
	{
		double Weight = 1.0;
		Weight += LevelCoverArrangementImpl::IsChained(Spot, Placed) ? FMath::Max(0.f, Params.ChainWeight) : 0.0;
		if (Spot.IsPillar())
		{
			// Pillars towards the middle (R3).
			return Weight + (LevelCoverArrangementImpl::IsInner(Frame, Spot.Cell) ? FMath::Max(0.f, Params.FacingMiddleWeight) : 0.0);
		}
		if (Spot.IsCorner())
		{
			Weight += LevelCoverArrangementImpl::IsCornerFacingMiddle(Frame, Spot) ? FMath::Max(0.f, Params.FacingMiddleWeight) : 0.0;
			return Weight + (Frame.Entrance.Contains(Spot.Cell) ? FMath::Max(0.f, Params.EntranceWeight) : 0.0);
		}
		Weight += LevelCoverArrangementImpl::IsFacingMiddle(Frame, Spot) ? FMath::Max(0.f, Params.FacingMiddleWeight) : 0.0;
		const bool bEntrance = Frame.Entrance.Contains(Spot.Cell) || Frame.Entrance.Contains(LevelCells::GetNeighbor(Spot.Cell, Spot.Dir));
		Weight += bEntrance ? FMath::Max(0.f, Params.EntranceWeight) : 0.0;
		return Weight;
	}
}
