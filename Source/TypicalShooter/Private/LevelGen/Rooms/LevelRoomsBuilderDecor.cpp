// ALevelRoomsBuilder: arena style decor (Run R14, PuzzleSlots R4) — decor tiles along the walls of the arena's cells, never at doorways, so
// the middle of the cells stays free for movement and spawns. Built on every machine with the pieces.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"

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
		// Nothing stands in front of a wall niche (PuzzleSlots R6), nor at its back when another arena is behind the wall.
		auto RemoveWall = [&Walls](const FLevelCell& Cell, const ELevelCellDir Dir)
		{
			if (TArray<ELevelCellDir>* CellWalls = Walls.Find(Cell))
			{
				CellWalls->Remove(Dir);
			}
		};
		for (const FLevelWallNiche& Niche : Niches)
		{
			RemoveWall(Niche.Cell, Niche.Dir);
			RemoveWall(LevelCells::GetNeighbor(Niche.Cell, Niche.Dir), LevelCells::Opposite(Niche.Dir));
		}
		return Walls;
	}

	/** A decor tile of the arena's style set, else the biome's (PuzzleSlots R4, R5). */
	const ULevelTile* PickDecor(const FLevelRoomsBiome& Rooms, const ULevelArenaStyle& Style, const ELevelRoomKind Kind, FRandomStream& Random)
	{
		FLevelTileQuery Query;
		Query.Role = ELevelTileRole::Decor;
		Query.RoomKind = Kind;
		return LevelRoomPiecePrefabs::PickTile(Rooms, LevelRoomStyles::GetTileSet(Rooms, &Style), Query, Random.RandHelper(MAX_int32));
	}
}

FTransform ALevelRoomsBuilder::GetWallSpotTransform(const FLevelCell& Cell, const ELevelCellDir Dir) const
{
	FTransform Transform = Geometry.GetFaceTransform(Cell, Dir);
	Transform.SetLocation(FMath::Lerp(Geometry.GetCellLocation(Cell), Transform.GetLocation(), DecorWallShare));
	return Transform;
}

void ALevelRoomsBuilder::PickArenaDecor(const TArray<FLevelRoomPiece>& Built)
{
	ArenaDecor.Reset();
	FreeArenaWalls.Reset();
	const TMap<FLevelCell, TArray<ELevelCellDir>> Walls = LevelRoomsBuilderDecor::CollectWalls(Layout, Built, WallNiches);
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomArenaDecor")))));
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		// An arena without a style has no decor: all its walls stay free (for puzzle triggers without slots).
		const ULevelArenaStyle* Style = RoomStyles.IsValidIndex(Block) ? RoomStyles[Block].Get() : nullptr;
		for (const FLevelCell& Cell : Layout.Blocks[Block].IsArena() ? Layout.Blocks[Block].Cells : TArray<FLevelCell>())
		{
			// A ramp's walls stay bare: decor and triggers would stand in its way (LevelGenerationRules A5).
			// A core's cells are its own (LevelGenerationRules B5).
			TArray<ELevelCellDir> Spots = Layout.IsRampCell(Cell) || IsCoreCell(Cell) ? TArray<ELevelCellDir>() : Walls.FindRef(Cell);
			const int32 Count = !Style ? 0 : FMath::Min(Random.RandRange(Style->MinDecorPerCell, FMath::Max(Style->MinDecorPerCell, Style->MaxDecorPerCell)), Spots.Num());
			int32 Placed = 0;
			for (; Style && Placed < Count; ++Placed)
			{
				Spots.Swap(Placed, Random.RandRange(Placed, Spots.Num() - 1));
				const ULevelTile* Tile = LevelRoomsBuilderDecor::PickDecor(Biome->Rooms, *Style, Layout.Blocks[Block].Kind, Random);
				if (!Tile || Tile->Prefab.IsNull())
				{
					break;
				}
				ArenaDecor.Add({Block, Cell, Spots[Placed], Tile});
			}
			for (int32 Index = Placed; Index < Spots.Num(); ++Index)
			{
				FreeArenaWalls.Add({Block, Cell, Spots[Index], nullptr});
			}
		}
	}
}

void ALevelRoomsBuilder::SpawnArenaDecor()
{
	for (const FArenaWallSpot& Spot : ArenaDecor)
	{
		if (!Spot.Tile)
		{
			continue;
		}
		const ULevelArenaStyle* Style = RoomStyles[Spot.Block];
		if (AActor* Decor = SpawnPiece(Spot.Tile->Prefab, GetWallSpotTransform(Spot.Cell, Spot.Dir)))
		{
			// In the arena's colours on the prefab's own materials.
			FLevelPieceSpawner::ApplyColors(*Decor, GetRoomTheme(Style));
		}
	}
}
