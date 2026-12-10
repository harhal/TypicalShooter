// ALevelRoomsBuilder: arena style decor (Run R14) — prefabs along the walls of the arena's cells, never at doorways, so
// the middle of the cells stays free for movement and spawns. Built on every machine with the pieces.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/Rooms/LevelPieceSpawner.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "Loot/LootRandom.h"

namespace LevelRoomsBuilderDecor
{
	/** The walls of every arena cell, seen from inside the cell, in piece order. */
	TMap<FLevelCell, TArray<ELevelCellDir>> CollectWalls(const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces)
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

	const TSoftClassPtr<AActor>* PickPrefab(const ULevelArenaStyle& Style, FRandomStream& Random)
	{
		TArray<float> Weights;
		for (const FLevelArenaDecor& Decor : Style.Decor)
		{
			Weights.Add(Decor.Prefab.IsNull() ? 0.f : Decor.Weight);
		}
		const int32 Index = LootRandom::PickWeightedIndex(Random, Weights);
		return Index == INDEX_NONE ? nullptr : &Style.Decor[Index].Prefab;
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
	const TMap<FLevelCell, TArray<ELevelCellDir>> Walls = LevelRoomsBuilderDecor::CollectWalls(Layout, Built);
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomArenaDecor")))));
	for (int32 Block = 0; Block < ArenaStyles.Num(); ++Block)
	{
		const ULevelArenaStyle* Style = ArenaStyles[Block];
		if (!Style || Style->Decor.IsEmpty())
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
				const TSoftClassPtr<AActor>* Prefab = LevelRoomsBuilderDecor::PickPrefab(*Style, Random);
				if (!Prefab)
				{
					break;
				}
				if (AActor* Decor = SpawnPiece(*Prefab, GetWallSpotTransform(Cell, Dir)))
				{
					// In the arena's colours on the prefab's own materials.
					FLevelPieceSpawner::ApplyColors(*Decor, LevelVisualTheme::Blend(Biome->GetTheme(), Style->GetTheme(), Style->BlendWeight));
				}
			}
		}
	}
}
