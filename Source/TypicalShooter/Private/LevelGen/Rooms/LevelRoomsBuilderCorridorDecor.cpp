// ALevelRoomsBuilder: niches with wall decor in the chamfers of corridors (LevelStructures R1a).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelCorridorDecor.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"

TMap<int32, int32> ALevelRoomsBuilder::PickCorridorDecor(const TArray<FLevelRoomPiece>& Built) const
{
	const FLevelRoomsBiome& Set = Biome->Rooms;
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	TMap<int32, int32> Niches;
	for (const FLevelCorridorDecorSlot& Slot : LevelCorridorDecor::PickSlots(Built, Layout.Seed, Set.CorridorDecorShare,
		Set.CorridorWallDecor.Num(), GetCorridorDecorMinLength(Set.CorridorDecorWidth, Circumradius)))
	{
		Niches.Add(Slot.Piece, Slot.Prefab);
	}
	return Niches;
}

void ALevelRoomsBuilder::SpawnChamferWithNiche(const FLevelRoomPiece& Piece, const int32 Prefab)
{
	const FLevelRoomsBiome& Set = Biome->Rooms;
	const FLevelVisualTheme Theme = GetPieceTheme(Piece);
	const double Circumradius = Geometry.TileSize / UE_SQRT_3;
	for (const FLevelChamfer& Part : LevelCorridorDecor::SplitAroundNiche(Piece.Chamfer, Set.CorridorDecorWidth / Circumradius))
	{
		if (AActor* Wall = SpawnPiece(Set.Chamfer, Geometry.GetChamferTransform(Piece.Cell, Part, Piece.Layers)))
		{
			ApplyTheme(*Wall, Piece.Kind, Theme);
		}
	}
	// The niche keeps its own size: the chamfer's placement without the scale.
	FTransform Transform = Geometry.GetChamferTransform(Piece.Cell, Piece.Chamfer, Piece.Layers);
	Transform.SetScale3D(FVector::OneVector);
	if (AActor* Niche = SpawnPiece(Set.CorridorWallDecor[Prefab], Transform))
	{
		ApplyColors(*Niche, Theme);
	}
}
