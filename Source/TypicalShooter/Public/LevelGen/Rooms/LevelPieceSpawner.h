// Spawns the static pieces of a layered level: each piece from the biome's tiles / fields where the builder puts it,
// corridor niches in their chamfers, a theme per piece (LevelRooms R20, LevelStructures R1a, LevelTiles R3, R4, R7, R8).
// Used by ALevelRoomsBuilder and the tile / style previews.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelVisualTheme.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelArenaWallNiches.h"

struct FLevelCorridorDecorRoll;
struct FLevelCorridorDecorSlot;
struct FLevelRoomsBiome;

class TYPICALSHOOTER_API FLevelPieceSpawner
{
public:
	FLevelPieceSpawner(UWorld& InWorld, const FLevelRoomsBiome& InSet, const FLevelRoomGeometry& InGeometry);

	/** Owner of the spawned actors. */
	AActor* Owner = nullptr;
	/** Added to every spawned actor's tags, if set. */
	FName Tag;
	/** Where cell (0, 0) of layer 0 stands: every transform is relative to it. */
	FTransform Origin = FTransform::Identity;
	/** Previews: the actors are not saved with the map and may be spawned from a construction script. */
	bool bTransient = false;
	/** Tile set of a piece over the biome's (an arena style's); unset / null = the biome's (PuzzleSlots R5). */
	TFunction<const class ULevelTileSet*(const FLevelRoomPiece&)> GetTileSet;
	/** Wall pieces built as wall niches, by piece index (PuzzleSlots R6); a niche without a tile stays a wall. */
	TMap<int32, FLevelWallNiche> WallNiches;
	/** Theme of a piece; unset = no theme. */
	TFunction<FLevelVisualTheme(const FLevelRoomPiece&)> GetTheme;

	/** Every piece, chamfers with a niche split around it (slots picked from Seed); a piece's tile from Seed and its index. */
	void SpawnAll(const TArray<FLevelRoomPiece>& Pieces, int32 Seed);
	/** One piece with its tile picked from PieceSeed, themed. */
	AActor* SpawnPiece(const FLevelRoomPiece& Piece, int32 PieceSeed);
	AActor* Spawn(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform);
	/** Actors spawned so far. */
	const TArray<AActor*>& GetSpawned() const { return Spawned; }

	/** Where the builder puts a piece's prefab. */
	static FTransform GetPieceTransform(const FLevelRoomGeometry& Placement, const FLevelRoomPiece& Piece);

	/** The biome's niche settings in cell units (hex circumradius 1) (R1a, D6). */
	static FLevelCorridorDecorRoll MakeCorridorDecorRoll(const FLevelRoomsBiome& Rooms, double Circumradius);
	/** Where a slot's niche stands: the middle of its gap on the floor, +X into the corridor, not scaled. */
	static FTransform GetNicheTransform(const FLevelRoomGeometry& Placement, const FLevelRoomPiece& Piece, const FLevelCorridorDecorSlot& Slot);
	/** Replaces the actor's materials by the theme's for the role, hands its colours to dynamic instances of them. */
	static void ApplyTheme(AActor& Actor, ELevelTileRole Role, const FLevelVisualTheme& Theme);
	/** Hands the theme's colours to dynamic instances of the actor's own materials (decor). */
	static void ApplyColors(AActor& Actor, const FLevelVisualTheme& Theme);

	/** The wall niche tile of a wall piece built as a niche (the same on every call); null if there is none. */
	const class ULevelTile* PickWallNicheTile(const FLevelRoomPiece& Piece, const FLevelWallNiche& Niche, int32 PieceSeed) const;

private:
	/** Chamfer pieces that get a niche with wall decor, by piece index. */
	TMap<int32, FLevelCorridorDecorSlot> PickNiches(const TArray<FLevelRoomPiece>& Pieces, int32 Seed) const;
	/** A chamfer split around the slot's niche; the niche takes the theme's colours. PieceSeed picks their tiles. */
	void SpawnChamferWithNiche(const FLevelRoomPiece& Piece, const FLevelCorridorDecorSlot& Slot, int32 PieceSeed);
	FLevelVisualTheme GetPieceTheme(const FLevelRoomPiece& Piece) const;
	/** A wall niche tile facing into the wall from its arena cell; null if there is none. */
	AActor* SpawnWallNiche(const FLevelRoomPiece& Piece, const FLevelWallNiche& Niche, int32 PieceSeed);

	UWorld& World;
	const FLevelRoomsBiome& Set;
	FLevelRoomGeometry Geometry;
	TArray<AActor*> Spawned;
};
