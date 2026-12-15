// Spawns the static pieces of a layered level: each piece from its room style's tiles where the builder puts it, corridor
// niches in their chamfers, the theme's look per piece (LevelRooms R20, LevelStructures R1a, LevelTiles R3, R4, R7, R8,
// BiomeSettings R4, R7). Used by ALevelRoomsBuilder and the tile / style previews.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/LevelThemeColors.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Tiles/LevelTile.h"

class ULevelRoomStyle;
class ULevelTheme;
class ULevelTileSet;
class UMaterialInterface;

class TYPICALSHOOTER_API FLevelPieceSpawner
{
public:
	FLevelPieceSpawner(UWorld& InWorld, const FLevelRoomGeometry& InGeometry);

	/** Owner of the spawned actors. */
	AActor* Owner = nullptr;
	/** Added to every spawned actor's tags, if set. */
	FName Tag;
	/** Where cell (0, 0) of layer 0 stands: every transform is relative to it. */
	FTransform Origin = FTransform::Identity;
	/** Previews: the actors are not saved with the map and may be spawned from a construction script. */
	bool bTransient = false;
	/** The level's theme: its master material and colours on every piece; null = the pieces keep their looks. */
	const ULevelTheme* Theme = nullptr;
	/** Style of a piece's room: its tiles and material overrides; unset / null = TileSet without overrides. */
	TFunction<const ULevelRoomStyle*(const FLevelRoomPiece&)> GetStyle;
	/** Tiles of pieces whose room style has none (previews). */
	const ULevelTileSet* TileSet = nullptr;
	/** Run level number for prefab context and level-specific variation. */
	int32 LevelNumber = 0;

	/** Every piece, chamfers with a niche split around it (slots picked from Seed); a piece's tile from Seed and its index. */
	void SpawnAll(const TArray<FLevelRoomPiece>& Pieces, int32 Seed);
	/** One piece with its tile picked from PieceSeed, themed. */
	AActor* SpawnPiece(const FLevelRoomPiece& Piece, int32 PieceSeed);
	AActor* Spawn(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform);
	/** Actors spawned so far. */
	const TArray<AActor*>& GetSpawned() const { return Spawned; }
	/** The tiles a piece is built from. */
	const ULevelTileSet* GetPieceTileSet(const FLevelRoomPiece& Piece) const;

	/** Where the builder puts a piece's prefab. */
	static FTransform GetPieceTransform(const FLevelRoomGeometry& Placement, const FLevelRoomPiece& Piece);

	/** The project's niche settings in cell units (hex circumradius 1) (R1a, D6). */
	/** Where a slot's niche stands: the middle of its gap on the floor, +X into the corridor, not scaled. */
	/** Replaces the actor's materials by the role's (LevelRoomStyles::GetMaterial), hands the theme's colours to them. */
	static void ApplyLook(AActor& Actor, ELevelTileRole Role, const ULevelTheme* Theme, const ULevelRoomStyle* Style);
	/** Hands the colours to dynamic instances of the actor's own materials (decor). */
	static void ApplyColors(AActor& Actor, const FLevelThemeColors& Colors);
	/** Lights the actor's lamp markers (ULevelLampComponent) with the theme's light of their kind (BiomeSettings R4a);
	 *  replaces the lights of an earlier call, no theme = none. */
	static void ApplyLamps(AActor& Actor, const ULevelTheme* Theme);
	/** The theme's colours; none without a theme. */
	static FLevelThemeColors GetColors(const ULevelTheme* Theme);


private:
	/** Chamfer pieces that get a niche with wall decor, by piece index. */
	/** A chamfer split around the slot's niche; false (nothing spawned) if the piece's tiles have no niche. */
	const ULevelRoomStyle* GetPieceStyle(const FLevelRoomPiece& Piece) const;

	UWorld& World;
	FLevelRoomGeometry Geometry;
	TArray<AActor*> Spawned;
	TArray<FLevelRoomPiece> CurrentPieces;
	int32 CurrentSeed = 0;
	/** Roles already reported as having no tile (BiomeSettings R8): one warning per role and spawner. */
	TSet<ELevelTileRole> ReportedMissing;
};
