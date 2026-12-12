// ALevelRoomsBuilder: arena style decor (Run R14, PuzzleSlots R4) — decor tiles along the walls of the arena's cells, never at doorways, so
// the middle of the cells stays free for movement and spawns. Built on every machine with the pieces.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/Rooms/LevelPieceSpawner.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Rooms/LevelArenaWallNiches.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelRoomsBuilderDecor
{
	/** The walls of every arena cell, seen from inside the cell, in piece order. */
	TMap<FLevelCell, TArray<ELevelCellDir>> CollectWalls(const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces,
		const TArray<FLevelWallNiche>& Niches)
	{
		TMap<FLevelCell, TArray<ELevelCellDir>> Walls;
		auto AddIfArena = [&Layout, &Walls](const FLevelCell& Cell, const ELevelCellDir Dir)
		{
			const int32 Block = Layout.GetBlockAt(Cell);
			if (Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena())
			{
				Walls.FindOrAdd(Cell).Add(Dir);
			}
		};
		for (const FLevelRoomPiece& Piece : Pieces)
		{
			if (Piece.Kind == ELevelRoomPieceKind::Wall && !LevelCells::IsVertical(Piece.Dir))
			{
				AddIfArena(Piece.Cell, Piece.Dir);
				AddIfArena(LevelCells::GetNeighbor(Piece.Cell, Piece.Dir), LevelCells::Opposite(Piece.Dir));
			}
		}
		// Nothing stands in front of a wall niche (PuzzleSlots R6).
		for (const FLevelWallNiche& Niche : Niches)
		{
			if (TArray<ELevelCellDir>* CellWalls = Walls.Find(Niche.Cell))
			{
				CellWalls->Remove(Niche.Dir);
			}
		}
		// Trigger slots are taken by the puzzles (ArenaPuzzles R1).
		for (const FLevelArenaPuzzle& Puzzle : Layout.Puzzles)
		{
			for (const FLevelTriggerSlot& Slot : Puzzle.Triggers)
			{
				if (TArray<ELevelCellDir>* CellWalls = Walls.Find(Slot.Cell))
				{
					CellWalls->Remove(Slot.Dir);
				}
			}
		}
		return Walls;
	}

	/** A decor tile of the arena's style set, else the biome's (PuzzleSlots R4, R5). */
	const ULevelTile* PickDecor(const FLevelRoomsBiome& Rooms, const ULevelArenaStyle& Style, const ELevelRoomKind Kind, FRandomStream& Random)
	{
		FLevelTileQuery Query;
		Query.Role = ELevelTileRole::Decor;
		Query.RoomKind = Kind;
		return LevelRoomPiecePrefabs::PickTile(Rooms, Style.TileSet, Query, Random.RandHelper(MAX_int32));
	}
}

FTransform ALevelRoomsBuilder::GetWallSpotTransform(const FLevelCell& Cell, const ELevelCellDir Dir) const
{
	FTransform Transform = Geometry.GetFaceTransform(Cell, Dir);
	Transform.SetLocation(FMath::Lerp(Geometry.GetCellLocation(Cell), Transform.GetLocation(), DecorWallShare));
	return Transform;
}

void ALevelRoomsBuilder::SpawnArenaDecor(const TArray<FLevelRoomPiece>& Built)
{
	const TMap<FLevelCell, TArray<ELevelCellDir>> Walls = LevelRoomsBuilderDecor::CollectWalls(Layout, Built, WallNiches);
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomArenaDecor")))));
	for (int32 Block = 0; Block < ArenaStyles.Num(); ++Block)
	{
		const ULevelArenaStyle* Style = ArenaStyles[Block];
		if (!Style)
		{
			continue;
		}
		for (const FLevelCell& Cell : Layout.Blocks[Block].Cells)
		{
			TArray<ELevelCellDir> Spots = Walls.FindRef(Cell);
			const int32 Count = FMath::Min(Random.RandRange(Style->MinDecorPerCell, FMath::Max(Style->MinDecorPerCell, Style->MaxDecorPerCell)), Spots.Num());
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Spots.Swap(Index, Random.RandRange(Index, Spots.Num() - 1));
				const ELevelCellDir Dir = Spots[Index];
				const ULevelTile* Tile = LevelRoomsBuilderDecor::PickDecor(Biome->Rooms, *Style, Layout.Blocks[Block].Kind, Random);
				if (!Tile || Tile->Prefab.IsNull())
				{
					break;
				}
				if (AActor* Decor = SpawnPiece(Tile->Prefab, GetWallSpotTransform(Cell, Dir)))
				{
					// In the arena's colours on the prefab's own materials.
					FLevelPieceSpawner::ApplyColors(*Decor, LevelVisualTheme::Blend(Biome->GetTheme(), Style->GetTheme(), Style->BlendWeight));
				}
			}
		}
	}
}
