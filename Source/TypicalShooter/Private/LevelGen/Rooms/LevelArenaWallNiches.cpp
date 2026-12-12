// Which arena walls are built as wall niches (PuzzleSlots R6).

#include "LevelGen/Rooms/LevelArenaWallNiches.h"

namespace LevelArenaWallNichesPrivate
{
	int32 GetArenaBlock(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		const int32 Block = Layout.GetBlockAt(Cell);
		return Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena() ? Block : INDEX_NONE;
	}
}

TArray<FLevelWallNiche> LevelArenaWallNiches::Pick(const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces,
	const TFunctionRef<float(int32 Block)> ChanceOf, const int32 Seed)
{
	using namespace LevelArenaWallNichesPrivate;
	TArray<FLevelWallNiche> Result;
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		const FLevelRoomPiece& Piece = Pieces[Index];
		if (Piece.Kind != ELevelRoomPieceKind::Wall || LevelCells::IsVertical(Piece.Dir))
		{
			continue;
		}
		FLevelWallNiche Niche;
		Niche.Piece = Index;
		Niche.Cell = Piece.Cell;
		Niche.Dir = Piece.Dir;
		Niche.Block = GetArenaBlock(Layout, Piece.Cell);
		if (Niche.Block == INDEX_NONE)
		{
			Niche.Cell = LevelCells::GetNeighbor(Piece.Cell, Piece.Dir);
			Niche.Dir = LevelCells::Opposite(Piece.Dir);
			Niche.Block = GetArenaBlock(Layout, Niche.Cell);
		}
		if (Niche.Block == INDEX_NONE)
		{
			continue;
		}
		FRandomStream Random(HashCombine(GetTypeHash(Seed), GetTypeHash(Index)));
		if (Random.FRand() < ChanceOf(Niche.Block))
		{
			Niche.RoomKind = Layout.Blocks[Niche.Block].Kind;
			Result.Add(Niche);
		}
	}
	return Result;
}
