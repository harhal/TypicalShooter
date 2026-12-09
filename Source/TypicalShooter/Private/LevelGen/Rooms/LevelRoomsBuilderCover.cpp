// ALevelRoomsBuilder: cover on the arenas (LevelStructures R3, R4).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelCover.h"

namespace LevelRoomsBuilderCoverImpl
{
	/** A slab straddles its face (+X across it); a pillar stands at its corner (between faces Dir and Dir + 1) or in the
	 *  middle of its cell (D7). */
	FTransform GetCoverTransform(const FLevelRoomGeometry& Geometry, const FLevelCoverSpot& Spot)
	{
		if (!Spot.IsPillar())
		{
			return Geometry.GetFaceTransform(Spot.Cell, Spot.Dir);
		}
		if (Spot.bCentre)
		{
			return FTransform(Geometry.GetCellLocation(Spot.Cell));
		}
		const FRotator Yaw(0.f, 60.f * static_cast<int32>(Spot.Dir) + 30.f, 0.f);
		return FTransform(Yaw, Geometry.GetCellLocation(Spot.Cell) + Yaw.Vector() * (Geometry.TileSize / UE_SQRT_3));
	}
}

void ALevelRoomsBuilder::SetUpCover()
{
	UClass* Class = Biome->Rooms.CoverClass.LoadSynchronous();
	Class = Class ? Class : ALevelCover::StaticClass();
	for (const FLevelCoverSpot& Spot : Layout.Covers)
	{
		const FTransform Transform = LevelRoomsBuilderCoverImpl::GetCoverTransform(Geometry, Spot);
		ALevelCover* Cover = GetWorld()->SpawnActorDeferred<ALevelCover>(Class, Transform, this);
		Cover->Length = Geometry.TileSize / UE_SQRT_3 * Biome->Rooms.CoverLengthShare;
		// Floor to ceiling: a tall room is two layers high (R3).
		const bool bTall = Layout.Blocks.IsValidIndex(Layout.GetBlockAt(Spot.Cell)) && Layout.Blocks[Layout.GetBlockAt(Spot.Cell)].IsTall();
		Cover->PillarHeight = Geometry.LayerHeight * (bTall ? 2.f : 1.f);
		Cover->SetKind(Spot.Kind);
		Cover->FinishSpawning(Transform);
		Covers.Add(Cover);
	}
}
