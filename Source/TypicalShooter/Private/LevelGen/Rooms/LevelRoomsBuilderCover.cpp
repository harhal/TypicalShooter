// ALevelRoomsBuilder: cover on the arenas (LevelStructures R3, R4).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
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

	/** A pillar's class: a pillar tile of the arena style's set, else the biome's, if it is a cover (PuzzleSlots R4). */
	UClass* GetPillarClass(const FLevelRoomsBiome& Rooms, const ULevelArenaStyle* Style, const ELevelRoomKind Kind, const int32 Seed)
	{
		FLevelTileQuery Query;
		Query.Role = ELevelTileRole::Pillar;
		Query.RoomKind = Kind;
		const ULevelTile* Tile = LevelRoomPiecePrefabs::PickTile(Rooms, LevelRoomStyles::GetTileSet(Rooms, Style), Query, Seed);
		UClass* Class = Tile ? Tile->Prefab.LoadSynchronous() : nullptr;
		return Class && Class->IsChildOf<ALevelCover>() ? Class : nullptr;
	}
}

UClass* ALevelRoomsBuilder::GetCoverClass(const int32 Index) const
{
	const FLevelCoverSpot& Spot = Layout.Covers[Index];
	const int32 Block = Layout.GetBlockAt(Spot.Cell);
	UClass* Pillar = Spot.IsPillar() ? LevelRoomsBuilderCoverImpl::GetPillarClass(Biome->Rooms,
		RoomStyles.IsValidIndex(Block) ? RoomStyles[Block].Get() : nullptr,
		Layout.Blocks.IsValidIndex(Block) ? Layout.Blocks[Block].Kind : ELevelRoomKind::Normal,
		LevelTiles::MakePieceSeed(Layout.Seed, -1 - Index)) : nullptr;
	UClass* Class = Pillar ? Pillar : Biome->Rooms.CoverClass.LoadSynchronous();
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
		Cover->Length = Geometry.TileSize / UE_SQRT_3 * Biome->Rooms.CoverLengthShare;
		// Floor to ceiling: a tall room is two layers high (R3).
		const bool bTall = Layout.Blocks.IsValidIndex(Layout.GetBlockAt(Spot.Cell)) && Layout.Blocks[Layout.GetBlockAt(Spot.Cell)].IsTall();
		Cover->PillarHeight = Geometry.LayerHeight * (bTall ? 2.f : 1.f);
		Cover->SetKind(Spot.Kind);
		Cover->FinishSpawning(Transform);
		Covers.Add(Cover);
	}
}
