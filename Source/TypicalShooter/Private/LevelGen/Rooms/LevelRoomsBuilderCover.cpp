// ALevelRoomsBuilder: cover on the arenas (LevelStructures R3, R4).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "HhGridFunctions.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelRoomsBuilderCoverImpl
{
	/** A slab straddles its face (+X across it); a pillar stands in the middle of its cell (TileOccupancy R3a); a corner at
	 *  its cell's corner, +X out through it (R7). */
	FTransform GetCoverTransform(const FLevelRoomGeometry& Geometry, const FLevelCoverSpot& Spot)
	{
		// Every piece in the middle of its cell (TileOccupancy R8): a corner with +X towards the corner it opens on, a slab
		// with +X across it (LevelRooms::GetSlabFace), so that local Y runs to corners Dir and Dir + 3.
		const FVector Centre = Geometry.GetCellLocation(Spot.Cell);
		const int32 Dir = static_cast<int32>(Spot.Dir);
		if (Spot.IsPillar())
		{
			return FTransform(Centre);
		}
		const FTransform Edge = Spot.IsCorner() ? Geometry.GetCornerTransform(Spot.Cell, Dir) : Geometry.GetFaceTransform(Spot.Cell, LevelRooms::GetSlabFace(Spot));
		return FTransform(Edge.GetRotation(), Centre);
	}
}

UClass* ALevelRoomsBuilder::GetCoverClass(const int32 Index) const
{
	const FLevelCoverSpot& Spot = Layout.Covers[Index];
	const int32 Block = Layout.GetBlockAt(Spot.Cell);
	FLevelTileQuery Query;
	Query.Role = Spot.IsPillar() ? ELevelTileRole::Pillar : ELevelTileRole::Cover;
	Query.RoomKind = Layout.Blocks.IsValidIndex(Block) ? Layout.Blocks[Block].Kind : ELevelRoomKind::Corridor;
	return LevelRoomPiecePrefabs::PickActorClass(GetRoomStyle(Block), Query, LevelTiles::MakePieceSeed(Layout.Seed, -1 - Index));
}

FTransform ALevelRoomsBuilder::GetCoverTransform(const int32 Index) const
{
	return LevelRoomsBuilderCoverImpl::GetCoverTransform(Geometry, Layout.Covers[Index]);
}

void ALevelRoomsBuilder::SetUpCover()
{
	for (int32 Index = 0; Index < Layout.Covers.Num(); ++Index)
	{
		const FLevelCoverSpot& Spot = Layout.Covers[Index];
		const FTransform Transform = GetCoverTransform(Index);
		UClass* Class = GetCoverClass(Index);
		if (!Class)
		{
			ReportMissingTile(Spot.IsPillar() ? ELevelTileRole::Pillar : ELevelTileRole::Cover, GetRoomStyle(Layout.GetBlockAt(Spot.Cell)));
			Covers.Add(nullptr);
			continue;
		}
		ALevelCover* Cover = GetWorld()->SpawnActorDeferred<ALevelCover>(Class, Transform, this);
		// Corner to opposite corner of its cell (TileOccupancy R8).
		Cover->Length = 2.f * Geometry.TileSize / UE_SQRT_3;
		// Floor to ceiling: a tall room is two layers high (R3).
		const bool bTall = Layout.Blocks.IsValidIndex(Layout.GetBlockAt(Spot.Cell)) && Layout.Blocks[Layout.GetBlockAt(Spot.Cell)].IsTall();
		Cover->PillarHeight = Geometry.LayerHeight + (bTall ? Geometry.LayerHeight : 0.f);
		Cover->SetKind(Spot.Kind);
		Cover->FinishSpawning(Transform);
		Covers.Add(Cover);
	}
	MagnetPillars();
}

TArray<const ALevelCover*> ALevelRoomsBuilder::GetCoversBeside(const FLevelCell& Cell) const
{
	TArray<const ALevelCover*> Beside;
	for (int32 Index = 0; Index < Layout.Covers.Num() && Index < Covers.Num(); ++Index)
	{
		const bool bNext = LevelRooms::GetCoverCells(Layout.Covers[Index]).ContainsByPredicate([&Cell](const FLevelCell& Other)
		{
			return Other.Layer == Cell.Layer && UHhGridFunctions::GetHexDistance(Other.Hex, Cell.Hex) == 1;
		});
		if (bNext && IsValid(Covers[Index]))
		{
			Beside.Add(Covers[Index]);
		}
	}
	return Beside;
}

void ALevelRoomsBuilder::MagnetPillars()
{
	for (int32 Index = 0; Index < Layout.Covers.Num() && Index < Covers.Num(); ++Index)
	{
		if (Layout.Covers[Index].IsPillar() && IsValid(Covers[Index]))
		{
			// Within its cell: from the middle to the inner circle, less the pillar's half (TileOccupancy R3b).
			const float MaxShift = Geometry.TileSize * 0.5f - Covers[Index]->PillarSize * 0.5f;
			Covers[Index]->MagnetTo(GetCoversBeside(Layout.Covers[Index].Cell), MaxShift);
		}
	}
}
