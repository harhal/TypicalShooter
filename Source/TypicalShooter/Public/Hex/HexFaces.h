// The six faces of a hex cell (pointy-top grid) and face masks with clockwise rotation; shared by the ports of items and level generation.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "HexFaces.generated.h"

/** Hex face, listed clockwise on screen starting from the right. Bit N of a face mask = face with index N. */
UENUM(BlueprintType, meta = (Bitflags))
enum class EHexFace : uint8
{
	Right,
	BottomRight,
	BottomLeft,
	Left,
	TopLeft,
	TopRight,
	Count UMETA(Hidden),
};

namespace HexFaces
{
	constexpr int32 Num = static_cast<int32>(EHexFace::Count);
	constexpr int32 AllFaces = (1 << Num) - 1;
	/** Faces to the opposite one. */
	constexpr int32 Half = Num / 2;
	/** Yaw between two neighbouring faces. */
	constexpr double StepDegrees = 360.0 / Num;

	inline EHexFace FromIndex(const int32 Index) { return static_cast<EHexFace>(((Index % Num) + Num) % Num); }
	/** Index of a face or corner counted round the cell, wrapped into 0 .. Num - 1. */
	inline int32 Wrap(const int32 Index) { return static_cast<int32>(FromIndex(Index)); }
	inline int32 Bit(const EHexFace Face) { return 1 << static_cast<int32>(Face); }
	inline bool IsOpen(const int32 Mask, const EHexFace Face) { return (Mask & Bit(Face)) != 0; }
	inline EHexFace Opposite(const EHexFace Face) { return FromIndex(static_cast<int32>(Face) + Half); }

	/** Axial offset of the neighbour behind Face. */
	TYPICALSHOOTER_API FHhAxialCoord GetNeighborOffset(EHexFace Face);

	/** The tile behind Face of Tile. */
	TYPICALSHOOTER_API FHhAxialCoord GetNeighbor(const FHhAxialCoord& Tile, EHexFace Face);

	/** Face of From that touches To; false if the cells are not adjacent. */
	TYPICALSHOOTER_API bool FaceTowards(const FHhAxialCoord& From, const FHhAxialCoord& To, EHexFace& OutFace);

	/** Mask rotated clockwise by Steps * 60 degrees (negative = counter-clockwise); bits above the six faces drop. */
	TYPICALSHOOTER_API int32 RotateMask(int32 Mask, int32 Steps);
}
