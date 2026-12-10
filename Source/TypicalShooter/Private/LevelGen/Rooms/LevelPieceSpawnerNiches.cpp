// ALevelRoomsBuilder: niches with wall decor in the chamfers of corridors (LevelStructures R1a, D5, D6).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/GreyBox/LevelGreyNiche.h"
#include "LevelGen/Rooms/LevelCorridorDecor.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Tiles/LevelTiles.h"

FLevelCorridorDecorRoll ALevelRoomsBuilder::MakeCorridorDecorRoll(const FLevelRoomsBiome& Set, const double Circumradius)
{
	FLevelCorridorDecorRoll Roll;
	Roll.Share = Set.CorridorDecorShare;
	Roll.PrefabCount = LevelRoomPiecePrefabs::CountNichePrefabs(Set);
	Roll.MinWidth = Set.CorridorDecorMinWidth / Circumradius;
	Roll.MaxWidth = FMath::Max(Set.CorridorDecorMinWidth, Set.CorridorDecorMaxWidth) / Circumradius;
	Roll.MinDepth = Set.CorridorDecorMinDepth / Circumradius;
	Roll.MaxDepth = FMath::Max(Set.CorridorDecorMinDepth, Set.CorridorDecorMaxDepth) / Circumradius;
	Roll.WallThickness = Set.CorridorDecorWallThickness / Circumradius;
	return Roll;
}

FTransform ALevelRoomsBuilder::GetNicheTransform(const FLevelRoomGeometry& Geometry, const FLevelRoomPiece& Piece,
	const FLevelCorridorDecorSlot& Slot)
{
	// The chamfer's placement (+X into the corridor), moved along it to the gap, without the scale.
	FTransform Transform = Geometry.GetChamferTransform(Piece.Cell, Piece.Chamfer, Piece.Layers);
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	const double Shift = (Slot.Center - 0.5) * (Piece.Chamfer.End - Piece.Chamfer.Start).Size() * Circumradius;
	// The chamfer's local +Y runs from its End to its Start.
	Transform.AddToTranslation(-Transform.GetUnitAxis(EAxis::Y) * Shift);
	Transform.SetScale3D(FVector::OneVector);
	return Transform;
}

TMap<int32, FLevelCorridorDecorSlot> ALevelRoomsBuilder::PickCorridorDecor(const TArray<FLevelRoomPiece>& Built) const
{
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	TMap<int32, FLevelCorridorDecorSlot> Niches;
	for (const FLevelCorridorDecorSlot& Slot : LevelCorridorDecor::PickSlots(Built, Layout.Seed, MakeCorridorDecorRoll(Biome->Rooms, Circumradius)))
	{
		Niches.Add(Slot.Piece, Slot);
	}
	return Niches;
}

void ALevelRoomsBuilder::SpawnChamferWithNiche(const FLevelRoomPiece& Piece, const FLevelCorridorDecorSlot& Slot, const int32 PieceSeed)
{
	const FLevelRoomsBiome& Set = Biome->Rooms;
	const FLevelVisualTheme Theme = GetPieceTheme(Piece);
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	for (const FLevelChamfer& Part : LevelCorridorDecor::SplitAroundNiche(Piece.Chamfer, Slot.Width, Slot.Center))
	{
		if (AActor* Wall = SpawnPiece(LevelRoomPiecePrefabs::GetPrefab(Set, Piece, PieceSeed), Geometry.GetChamferTransform(Piece.Cell, Part, Piece.Layers)))
		{
			ApplyTheme(*Wall, ELevelTileRole::Chamfer, Theme);
		}
	}
	if (AActor* Niche = SpawnPiece(LevelRoomPiecePrefabs::GetNichePrefab(Set, Piece, Slot.Prefab, LevelTiles::MakePieceSeed(PieceSeed, 1)), GetNicheTransform(Geometry, Piece, Slot)))
	{
		if (ALevelGreyNiche* Grey = Cast<ALevelGreyNiche>(Niche))
		{
			Grey->SetSize(Slot.Width * Circumradius, Slot.Depth * Circumradius);
		}
		ApplyTheme(*Niche, ELevelTileRole::Niche, Theme);
	}
}
