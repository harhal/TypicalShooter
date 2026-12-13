// ALevelRoomsBuilder: decor tiles along the walls of every room's and corridor's cells (Run R14, PuzzleSlots R4,
// LevelGenerationRules B11), never at doorways, so the middle of the cells stays free for movement and spawns. Built on
// every machine with the pieces.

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
	/**
	 * The walls of every cell that may hold decor, seen from inside the cell, in piece order: not in a shaft (its cab), not
	 * on stairs, not in a corridor cell cut by a chamfer (the decor would stand behind it).
	 */
	TMap<FLevelCell, TArray<ELevelCellDir>> CollectWalls(const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces,
		const TArray<FLevelWallNiche>& Niches)
	{
		TSet<FLevelCell> Chamfered;
		for (const FLevelRoomPiece& Piece : Pieces)
		{
			if (Piece.Kind == ELevelRoomPieceKind::Chamfer)
			{
				Chamfered.Add(Piece.Cell);
			}
		}
		TMap<FLevelCell, TArray<ELevelCellDir>> Walls;
		auto AddIfDecorated = [&Layout, &Walls, &Chamfered](const FLevelCell& Cell, const ELevelCellDir Dir)
		{
			const int32 Block = Layout.GetBlockAt(Cell);
			if (Layout.Blocks.IsValidIndex(Block) && !Layout.Blocks[Block].IsShaft() && !Layout.IsStairCell(Cell) && !Chamfered.Contains(Cell))
			{
				Walls.FindOrAdd(Cell).Add(Dir);
			}
		};
		for (const FLevelRoomPiece& Piece : Pieces)
		{
			if (Piece.Kind == ELevelRoomPieceKind::Wall && !LevelCells::IsVertical(Piece.Dir))
			{
				AddIfDecorated(Piece.Cell, Piece.Dir);
				AddIfDecorated(LevelCells::GetNeighbor(Piece.Cell, Piece.Dir), LevelCells::Opposite(Piece.Dir));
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

	/** A decor tile (Role: Decor / CornerDecor) of the room's style set, else the biome's (PuzzleSlots R4, R5). */
	const ULevelTile* PickDecor(const FLevelRoomsBiome& Rooms, const ULevelArenaStyle* Style, const ELevelRoomKind Kind, FRandomStream& Random,
		const ELevelTileRole Role = ELevelTileRole::Decor)
	{
		FLevelTileQuery Query;
		Query.Role = Role;
		Query.RoomKind = Kind;
		return LevelRoomPiecePrefabs::PickTile(Rooms, LevelRoomStyles::GetTileSet(Rooms, Style), Query, Random.RandHelper(MAX_int32));
	}

	/** Corners (between faces F and F + 1) whose two walls are both in Free. */
	TArray<int32> GetFreeCorners(const TArray<ELevelCellDir>& Free)
	{
		TArray<int32> Faces;
		for (const ELevelCellDir Dir : Free)
		{
			Faces.Add(static_cast<int32>(LevelCells::ToFace(Dir)));
		}
		TArray<int32> Corners;
		for (int32 Corner = 0; Corner < 6; ++Corner)
		{
			if (Faces.Contains(Corner) && Faces.Contains((Corner + 1) % 6))
			{
				Corners.Add(Corner);
			}
		}
		return Corners;
	}

	/** Decor per cell: the style's range, else the one of unstyled blocks (LevelGenerationRules B11). */
	FLevelSizeRange GetDecorPerCell(const ULevelArenaStyle* Style, const FLevelRoomsParams& Params)
	{
		return Style ? FLevelSizeRange(Style->MinDecorPerCell, Style->MaxDecorPerCell) : Params.UnstyledDecorPerCell;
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
	CornerDecor.Reset();
	const TMap<FLevelCell, TArray<ELevelCellDir>> Walls = LevelRoomsBuilderDecor::CollectWalls(Layout, Built, WallNiches);
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomArenaDecor")))));
	// Its own stream: corner tiles do not change the wall decor of a seed.
	FRandomStream CornerRandom(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomCornerDecor")))));
	for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
	{
		const ULevelArenaStyle* Style = RoomStyles.IsValidIndex(Block) ? RoomStyles[Block].Get() : nullptr;
		const FLevelSizeRange PerCell = LevelRoomsBuilderDecor::GetDecorPerCell(Style, Rooms);
		for (const FLevelCell& Cell : Layout.Blocks[Block].Cells)
		{
			// A ramp's walls stay bare: decor and triggers would stand in its way (LevelGenerationRules A5).
			// A core's cells are its own (LevelGenerationRules B5).
			TArray<ELevelCellDir> Spots = Layout.IsRampCell(Cell) || IsCoreCell(Cell) ? TArray<ELevelCellDir>() : Walls.FindRef(Cell);
			const int32 Count = FMath::Min(PerCell.Roll(Random), Spots.Num());
			int32 Placed = 0;
			for (; Placed < Count; ++Placed)
			{
				Spots.Swap(Placed, Random.RandRange(Placed, Spots.Num() - 1));
				const ULevelTile* Tile = LevelRoomsBuilderDecor::PickDecor(Biome->Rooms, Style, Layout.Blocks[Block].Kind, Random);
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
			// Corners between two walls no decor took (LevelGenerationRules B11).
			for (const int32 Corner : LevelRoomsBuilderDecor::GetFreeCorners(TArray<ELevelCellDir>(Spots.GetData() + Placed, Spots.Num() - Placed)))
			{
				if (CornerRandom.FRand() < Rooms.CornerDecorChance)
				{
					const ULevelTile* Tile = LevelRoomsBuilderDecor::PickDecor(Biome->Rooms, Style, Layout.Blocks[Block].Kind, CornerRandom, ELevelTileRole::CornerDecor);
					if (Tile && !Tile->Prefab.IsNull())
					{
						CornerDecor.Add({Block, Cell, Corner, Tile});
					}
				}
			}
		}
	}
}

void ALevelRoomsBuilder::SpawnArenaDecor()
{
	for (const FCornerDecorSpot& Spot : CornerDecor)
	{
		FTransform Transform = Geometry.GetCornerTransform(Spot.Cell, Spot.Corner);
		Transform.SetLocation(FMath::Lerp(Geometry.GetCellLocation(Spot.Cell), Transform.GetLocation(), DecorWallShare));
		if (AActor* Decor = SpawnPiece(Spot.Tile->Prefab, Transform))
		{
			FLevelPieceSpawner::ApplyColors(*Decor, GetRoomTheme(RoomStyles.IsValidIndex(Spot.Block) ? RoomStyles[Spot.Block].Get() : nullptr));
		}
	}
	for (const FArenaWallSpot& Spot : ArenaDecor)
	{
		if (!Spot.Tile)
		{
			continue;
		}
		const ULevelArenaStyle* Style = RoomStyles.IsValidIndex(Spot.Block) ? RoomStyles[Spot.Block].Get() : nullptr;
		if (AActor* Decor = SpawnPiece(Spot.Tile->Prefab, GetWallSpotTransform(Spot.Cell, Spot.Dir)))
		{
			// In the arena's colours on the prefab's own materials.
			FLevelPieceSpawner::ApplyColors(*Decor, GetRoomTheme(Style));
		}
	}
}
