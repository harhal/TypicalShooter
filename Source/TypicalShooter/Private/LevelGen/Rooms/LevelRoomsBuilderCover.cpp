// ALevelRoomsBuilder: cover on the arenas (LevelStructures R3, R4).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTiles.h"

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

	/** A cover or pillar tile from the room style's set. */
	UClass* GetPillarClass(const ULevelRoomStyle* Style, const ELevelRoomKind Kind, const ELevelTileRole Role, const int32 Seed)
	{
		FLevelTileQuery Query;
		Query.Role = Role;
		Query.RoomKind = Kind;
		const ULevelTile* Tile = LevelRoomPiecePrefabs::PickTile(LevelRoomStyles::GetTileSet(Style), Query, Seed);
		UClass* Class = Tile ? Tile->Prefab.LoadSynchronous() : nullptr;
		return Class && Class->IsChildOf<ALevelCover>() ? Class : nullptr;
	}
}

UClass* ALevelRoomsBuilder::GetCoverClass(const int32 Index) const
{
	const FLevelCoverSpot& Spot = Layout.Covers[Index];
	const int32 Block = Layout.GetBlockAt(Spot.Cell);
	const ULevelRoomStyle* RoomStyle = GetRoomStyle(Block);
	const ELevelRoomKind RoomKind = Layout.Blocks.IsValidIndex(Block) ? Layout.Blocks[Block].Kind : ELevelRoomKind::Normal;
	const ELevelTileRole TileRole = Spot.IsPillar() ? ELevelTileRole::Pillar : ELevelTileRole::Cover;
	UClass* TileCover = LevelRoomsBuilderCoverImpl::GetPillarClass(RoomStyle, RoomKind, TileRole,
		LevelTiles::MakePieceSeed(Layout.Seed, -1 - Index));
	const ULevelArenaStyle* Style = GetArenaStyle(Block);
	UClass* Class = TileCover ? TileCover : Style ? Style->CoverClass.LoadSynchronous() : nullptr;
	return Class ? Class : ALevelCover::StaticClass();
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
		ALevelCover* Cover = GetWorld()->SpawnActorDeferred<ALevelCover>(GetCoverClass(Index), Transform, this);
		Cover->Length = Geometry.TileSize / UE_SQRT_3 * GetDefault<ULevelGenSettings>()->CoverLengthShare;
		// Floor to ceiling: a tall room is two layers high (R3).
		const bool bTall = Layout.Blocks.IsValidIndex(Layout.GetBlockAt(Spot.Cell)) && Layout.Blocks[Layout.GetBlockAt(Spot.Cell)].IsTall();
		Cover->PillarHeight = Geometry.LayerHeight * (bTall ? 2.f : 1.f);
		Cover->SetKind(Spot.Kind);
		Cover->FinishSpawning(Transform);
		Covers.Add(Cover);
	}
}
