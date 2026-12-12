// FLevelPieceSpawner: niches with wall decor in the chamfers of corridors (LevelStructures R1a, D5, D6).

#include "LevelGen/Rooms/LevelPieceSpawner.h"

#include "LevelGen/GreyBox/LevelGreyNiche.h"
#include "LevelGen/Rooms/LevelCorridorDecor.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"
#include "LevelGen/Tiles/LevelTiles.h"

FLevelCorridorDecorRoll FLevelPieceSpawner::MakeCorridorDecorRoll(const FLevelRoomsBiome& Rooms, const double Circumradius)
{
	FLevelCorridorDecorRoll Roll;
	Roll.Share = Rooms.CorridorDecorShare;
	Roll.PrefabCount = LevelRoomPiecePrefabs::CountNichePrefabs(Rooms);
	Roll.MinWidth = Rooms.CorridorDecorMinWidth / Circumradius;
	Roll.MaxWidth = FMath::Max(Rooms.CorridorDecorMinWidth, Rooms.CorridorDecorMaxWidth) / Circumradius;
	Roll.MinDepth = Rooms.CorridorDecorMinDepth / Circumradius;
	Roll.MaxDepth = FMath::Max(Rooms.CorridorDecorMinDepth, Rooms.CorridorDecorMaxDepth) / Circumradius;
	Roll.WallThickness = Rooms.CorridorDecorWallThickness / Circumradius;
	return Roll;
}

FTransform FLevelPieceSpawner::GetNicheTransform(const FLevelRoomGeometry& Placement, const FLevelRoomPiece& Piece,
	const FLevelCorridorDecorSlot& Slot)
{
	// The chamfer's placement (+X into the corridor), moved along it to the gap, without the scale.
	FTransform Transform = Placement.GetChamferTransform(Piece.Cell, Piece.Chamfer, Piece.Layers);
	const double Circumradius = Placement.TileSize / UE_SQRT_3;
	const double Shift = (Slot.Center - 0.5) * (Piece.Chamfer.End - Piece.Chamfer.Start).Size() * Circumradius;
	// The chamfer's local +Y runs from its End to its Start.
	Transform.AddToTranslation(-Transform.GetUnitAxis(EAxis::Y) * Shift);
	Transform.SetScale3D(FVector::OneVector);
	return Transform;
}

TMap<int32, FLevelCorridorDecorSlot> FLevelPieceSpawner::PickNiches(const TArray<FLevelRoomPiece>& Pieces, const int32 Seed) const
{
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	TMap<int32, FLevelCorridorDecorSlot> Niches;
	for (const FLevelCorridorDecorSlot& Slot : LevelCorridorDecor::PickSlots(Pieces, Seed, MakeCorridorDecorRoll(Set, Circumradius)))
	{
		Niches.Add(Slot.Piece, Slot);
	}
	return Niches;
}

void FLevelPieceSpawner::SpawnChamferWithNiche(const FLevelRoomPiece& Piece, const FLevelCorridorDecorSlot& Slot, const int32 PieceSeed)
{
	const FLevelVisualTheme Theme = GetPieceTheme(Piece);
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	for (const FLevelChamfer& Part : LevelCorridorDecor::SplitAroundNiche(Piece.Chamfer, Slot.Width, Slot.Center))
	{
		if (AActor* Wall = Spawn(LevelRoomPiecePrefabs::GetPrefab(Set, Piece, PieceSeed), Geometry.GetChamferTransform(Piece.Cell, Part, Piece.Layers)))
		{
			ApplyTheme(*Wall, ELevelTileRole::Chamfer, Theme);
		}
	}
	if (AActor* Niche = Spawn(LevelRoomPiecePrefabs::GetNichePrefab(Set, Piece, Slot.Prefab, LevelTiles::MakePieceSeed(PieceSeed, 1)), GetNicheTransform(Geometry, Piece, Slot)))
	{
		if (ALevelGreyNiche* Grey = Cast<ALevelGreyNiche>(Niche))
		{
			Grey->SetSize(Slot.Width * Circumradius, Slot.Depth * Circumradius);
		}
		ApplyTheme(*Niche, ELevelTileRole::Niche, Theme);
	}
}
