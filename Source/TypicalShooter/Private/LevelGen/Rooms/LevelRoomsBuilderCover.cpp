// ALevelRoomsBuilder: cover on the arenas (LevelStructures R3, R4).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "HhGridFunctions.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelRoomsBuilderCoverImpl
{
	/** A slab straddles its face (+X across it); a pillar stands in the middle of its cell (TileOccupancy R3a); a corner at
	 *  its cell's corner, +X out through it (R7). */
	FTransform GetCoverTransform(const FLevelRoomGeometry& Geometry, const FLevelCoverSpot& Spot)
	{
		if (Spot.IsCorner())
		{
			return Geometry.GetCornerTransform(Spot.Cell, static_cast<int32>(Spot.Dir));
		}
		return Spot.IsPillar() ? FTransform(Geometry.GetCellLocation(Spot.Cell)) : Geometry.GetFaceTransform(Spot.Cell, Spot.Dir);
	}
}

UClass* ALevelRoomsBuilder::GetCoverClass(const int32 Index) const
{
	const FLevelCoverSpot& Spot = Layout.Covers[Index];
	const int32 Block = Layout.GetBlockAt(Spot.Cell);
	FLevelTileQuery Query;
	Query.Role = Spot.IsPillar() ? ELevelTileRole::Pillar : ELevelTileRole::Cover;
	Query.RoomKind = Layout.Blocks.IsValidIndex(Block) ? Layout.Blocks[Block].Kind : ELevelRoomKind::Normal;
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
		Cover->Length = Geometry.TileSize / UE_SQRT_3 * GetDefault<ULevelGenSettings>()->CoverLengthShare;
		// Floor to ceiling: a tall room is two layers high (R3).
		const bool bTall = Layout.Blocks.IsValidIndex(Layout.GetBlockAt(Spot.Cell)) && Layout.Blocks[Layout.GetBlockAt(Spot.Cell)].IsTall();
		Cover->PillarHeight = Geometry.LayerHeight * (bTall ? 2.f : 1.f);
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
