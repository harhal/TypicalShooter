#include "LevelGen/Rooms/LevelSideRoomNiches.h"

#include "HhGridFunctions.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"

namespace LevelSideRoomNichesPrivate
{
	bool IsSideHost(const FLevelRoomLayout& Layout, const int32 Block)
	{
		if (!Layout.Blocks.IsValidIndex(Block))
		{
			return false;
		}
		const ELevelRoomKind Kind = Layout.Blocks[Block].Kind;
		return Kind == ELevelRoomKind::Corridor || Kind == ELevelRoomKind::Normal;
	}

	/** The host's cell at the reward room's door; the reward cell itself if there is no door. */
	FLevelCell GetDoorCell(const FLevelRoomLayout& Layout, const FLevelArenaPuzzle& Puzzle)
	{
		const FLevelCell RewardCell = Layout.Rewards[Puzzle.Reward].Cell;
		const int32 Door = Layout.FindDoor(Layout.GetBlockAt(RewardCell), Puzzle.Block);
		if (!Layout.Doors.IsValidIndex(Door))
		{
			return RewardCell;
		}
		const FLevelDoor& Spot = Layout.Doors[Door];
		return Layout.GetBlockAt(Spot.Cell) == Puzzle.Block ? Spot.Cell : Spot.GetOtherCell();
	}

	int32 GetDistance(const FLevelCell& A, const FLevelCell& B)
	{
		return UHhGridFunctions::GetHexDistance(A.Hex, B.Hex) + FMath::Abs(A.Layer - B.Layer);
	}

	/** Horizontal walls with a cell of Block on a side, as niches opening into that cell; not in Taken. */
	TArray<FLevelWallNiche> CollectWalls(const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces, const int32 Block,
		const TSet<int32>& Taken)
	{
		TArray<FLevelWallNiche> Walls;
		for (int32 Index = 0; Index < Pieces.Num(); ++Index)
		{
			const FLevelRoomPiece& Piece = Pieces[Index];
			if (Piece.Kind != ELevelRoomPieceKind::Wall || LevelCells::IsVertical(Piece.Dir) || Taken.Contains(Index))
			{
				continue;
			}
			FLevelWallNiche Niche;
			Niche.Piece = Index;
			Niche.Block = Block;
			Niche.RoomKind = Layout.Blocks[Block].Kind;
			if (Layout.GetBlockAt(Piece.Cell) == Block)
			{
				Niche.Cell = Piece.Cell;
				Niche.Dir = Piece.Dir;
			}
			else if (Layout.GetBlockAt(LevelCells::GetNeighbor(Piece.Cell, Piece.Dir)) == Block)
			{
				Niche.Cell = LevelCells::GetNeighbor(Piece.Cell, Piece.Dir);
				Niche.Dir = LevelCells::Opposite(Piece.Dir);
			}
			else
			{
				continue;
			}
			Walls.Add(Niche);
		}
		return Walls;
	}
}

TArray<FLevelWallNiche> LevelSideRoomNiches::Pick(const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces,
	const TArray<FLevelWallNiche>& Taken)
{
	using namespace LevelSideRoomNichesPrivate;
	TSet<int32> TakenPieces;
	for (const FLevelWallNiche& Niche : Taken)
	{
		TakenPieces.Add(Niche.Piece);
	}
	TArray<FLevelWallNiche> Result;
	for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
	{
		if (!IsSideHost(Layout, Puzzle.Block) || ArenaPuzzles::GetTriggerKind(Puzzle.Spec.Kind) == EArenaTriggerKind::Mechanism)
		{
			continue;
		}
		const FLevelCell DoorCell = GetDoorCell(Layout, Puzzle);
		TArray<FLevelWallNiche> Walls = CollectWalls(Layout, Pieces, Puzzle.Block, TakenPieces);
		Walls.StableSort([&DoorCell](const FLevelWallNiche& A, const FLevelWallNiche& B)
		{
			return GetDistance(A.Cell, DoorCell) < GetDistance(B.Cell, DoorCell);
		});
		const int32 Count = FMath::Min(FMath::Max(1, Puzzle.Spec.TriggerCount), Walls.Num());
		for (int32 Index = 0; Index < Count; ++Index)
		{
			TakenPieces.Add(Walls[Index].Piece);
			Result.Add(Walls[Index]);
		}
	}
	return Result;
}
