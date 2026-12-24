// Where the cells of a layered level stand in the world (LevelRooms R1, R20).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelCell.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"

/** World placement of layered cells: tile size and layer height, cm. Faces map to yaw 60 * face index (as FLevelGeometry). */
struct TYPICALSHOOTER_API FLevelRoomGeometry
{
	float TileSize = 0.f;
	float LayerHeight = 0.f;
	/** World location of hex (0, 0) on layer 0: levels after the first are built around the exit cab (LevelGenerationRules A4a). */
	FVector Origin = FVector::ZeroVector;

	/** Geometry from the project's level generation settings. */
	static FLevelRoomGeometry FromSettings();

	/** Centre of Cell's floor. */
	FVector GetCellLocation(const FLevelCell& Cell) const;

	/** Middle of a face of Cell on its floor, +X pointing out of Cell. */
	FTransform GetFaceTransform(const FLevelCell& Cell, ELevelCellDir Face) const;

	/** Corner Corner of Cell on its floor (between faces Corner and Corner + 1), +X pointing out of Cell. */
	FTransform GetCornerTransform(const FLevelCell& Cell, int32 Corner) const;

	/** Edge (a face or corner transform of Cell) moved towards the cell's centre: Share of the way out from it (wall decor). */
	FTransform PullTowardsCentre(const FLevelCell& Cell, const FTransform& Edge, double Share) const;

	/**
	 * A chamfer wall of Cell (LevelStructures R1): origin = the wall's middle on the floor of its layer Layer (0 = the
	 * cell's own, a stack of chamfers goes up a layer at a time), +X towards the walkable side, Y along the wall. Never
	 * scaled: a prefab of the chamfer's kind is as long as the chamfer and one layer high (ChamferKinds R3, R4).
	 */
	FTransform GetChamferTransform(const FLevelCell& Cell, const FLevelChamfer& Chamfer, int32 Layer) const;

	/** Cell whose space holds Location (its floor at or below, less than a layer down). */
	FLevelCell FindCell(const FVector& Location) const;
};
