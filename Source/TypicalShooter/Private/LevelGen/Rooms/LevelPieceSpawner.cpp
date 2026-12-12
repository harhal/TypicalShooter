// Spawns the static pieces of a layered level (LevelRooms R20, LevelTiles R3).

#include "LevelGen/Rooms/LevelPieceSpawner.h"

#include "Engine/World.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelCorridorDecor.h"
#include "LevelGen/Rooms/LevelRoomPiecePrefabs.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Rooms/LevelArenaWallNiches.h"

FLevelPieceSpawner::FLevelPieceSpawner(UWorld& InWorld, const FLevelRoomsBiome& InSet, const FLevelRoomGeometry& InGeometry)
	: World(InWorld), Set(InSet), Geometry(InGeometry)
{
}

void FLevelPieceSpawner::SpawnAll(const TArray<FLevelRoomPiece>& Pieces, const int32 Seed)
{
	const TMap<int32, FLevelCorridorDecorSlot> Niches = PickNiches(Pieces, Seed);
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		const int32 PieceSeed = LevelTiles::MakePieceSeed(Seed, Index);
		if (const FLevelCorridorDecorSlot* Niche = Niches.Find(Index))
		{
			SpawnChamferWithNiche(Pieces[Index], *Niche, PieceSeed);
		}
		else
		{
			const FLevelWallNiche* WallNiche = WallNiches.Find(Index);
			if (!WallNiche || !SpawnWallNiche(Pieces[Index], *WallNiche, PieceSeed))
			{
				SpawnPiece(Pieces[Index], PieceSeed);
			}
		}
	}
}

AActor* FLevelPieceSpawner::SpawnPiece(const FLevelRoomPiece& Piece, const int32 PieceSeed)
{
	const ULevelTileSet* Override = GetTileSet ? GetTileSet(Piece) : nullptr;
	AActor* Actor = Spawn(LevelRoomPiecePrefabs::GetPrefab(Set, Piece, PieceSeed, Override), GetPieceTransform(Geometry, Piece));
	if (Actor)
	{
		ApplyTheme(*Actor, LevelTiles::GetRole(Piece), GetPieceTheme(Piece));
	}
	return Actor;
}

const ULevelTile* FLevelPieceSpawner::PickWallNicheTile(const FLevelRoomPiece& Piece, const FLevelWallNiche& Niche, const int32 PieceSeed) const
{
	FLevelTileQuery Query;
	Query.Role = ELevelTileRole::WallNiche;
	Query.RoomKind = Niche.RoomKind;
	const ULevelTile* Tile = LevelRoomPiecePrefabs::PickTile(Set, GetTileSet ? GetTileSet(Piece) : nullptr, Query, PieceSeed);
	return Tile && !Tile->Prefab.IsNull() ? Tile : nullptr;
}

AActor* FLevelPieceSpawner::SpawnWallNiche(const FLevelRoomPiece& Piece, const FLevelWallNiche& Niche, const int32 PieceSeed)
{
	const ULevelTile* Tile = PickWallNicheTile(Piece, Niche, PieceSeed);
	AActor* Actor = Tile ? Spawn(Tile->Prefab, Geometry.GetFaceTransform(Niche.Cell, Niche.Dir)) : nullptr;
	if (Actor)
	{
		ApplyTheme(*Actor, ELevelTileRole::WallNiche, GetPieceTheme(Piece));
	}
	return Actor;
}

AActor* FLevelPieceSpawner::Spawn(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform)
{
	UClass* Class = Prefab.LoadSynchronous();
	if (!Class)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.Owner = Owner;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (bTransient)
	{
		Params.ObjectFlags |= RF_Transient;
		Params.bAllowDuringConstructionScript = true;
	}
	AActor* Actor = World.SpawnActor<AActor>(Class, Transform * Origin, Params);
	if (Actor)
	{
		if (!Tag.IsNone())
		{
			Actor->Tags.Add(Tag);
		}
		Spawned.Add(Actor);
	}
	return Actor;
}

FTransform FLevelPieceSpawner::GetPieceTransform(const FLevelRoomGeometry& Placement, const FLevelRoomPiece& Piece)
{
	switch (Piece.Kind)
	{
	case ELevelRoomPieceKind::Floor:
	case ELevelRoomPieceKind::Grate:
		return FTransform(Placement.GetCellLocation(Piece.Cell));
	case ELevelRoomPieceKind::Chamfer:
		return Placement.GetChamferTransform(Piece.Cell, Piece.Chamfer, Piece.Layers);
	case ELevelRoomPieceKind::Ramp:
	case ELevelRoomPieceKind::Stripe:
		return FTransform(FRotator(0.f, FLevelGeometry::GetFaceYaw(LevelCells::ToFace(Piece.Dir)), 0.f), Placement.GetCellLocation(Piece.Cell));
	default:
		return Placement.GetFaceTransform(Piece.Cell, Piece.Dir);
	}
}

FLevelVisualTheme FLevelPieceSpawner::GetPieceTheme(const FLevelRoomPiece& Piece) const
{
	return GetTheme ? GetTheme(Piece) : FLevelVisualTheme();
}
