// A cell of a layered level: a hex tile on one of the stacked layers (LevelRooms R1).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "Hex/HexFaces.h"

/** Directions from a cell: the six hex faces (same index as EHexFace), then up and down. */
enum class ELevelCellDir : uint8
{
	Right,
	BottomRight,
	BottomLeft,
	Left,
	TopLeft,
	TopRight,
	Up,
	Down,
	Count,
};

struct TYPICALSHOOTER_API FLevelCell
{
	FHhAxialCoord Hex;
	int32 Layer = 0;

	FLevelCell() = default;
	FLevelCell(const FHhAxialCoord& InHex, const int32 InLayer) : Hex(InHex), Layer(InLayer) {}
	FLevelCell(const int32 Q, const int32 R, const int32 InLayer) : Hex(Q, R), Layer(InLayer) {}

	friend bool operator==(const FLevelCell& Lhs, const FLevelCell& Rhs) { return Lhs.Hex == Rhs.Hex && Lhs.Layer == Rhs.Layer; }
	friend bool operator!=(const FLevelCell& Lhs, const FLevelCell& Rhs) { return !(Lhs == Rhs); }
	friend uint32 GetTypeHash(const FLevelCell& Cell) { return HashCombine(GetTypeHash(Cell.Hex), ::GetTypeHash(Cell.Layer)); }

	FString ToString() const;
};

namespace LevelCells
{
	constexpr int32 NumDirs = static_cast<int32>(ELevelCellDir::Count);

	inline ELevelCellDir FromFace(const EHexFace Face) { return static_cast<ELevelCellDir>(Face); }
	inline ELevelCellDir FromIndex(const int32 Index) { return static_cast<ELevelCellDir>(Index); }
	inline bool IsVertical(const ELevelCellDir Dir) { return Dir == ELevelCellDir::Up || Dir == ELevelCellDir::Down; }
	/** The horizontal direction Steps faces clockwise from Dir. */
	inline ELevelCellDir Turn(const ELevelCellDir Dir, const int32 Steps) { return FromIndex(HexFaces::Wrap(static_cast<int32>(Dir) + Steps)); }
	/** The hex face of a horizontal direction (Right for Up / Down). */
	inline EHexFace ToFace(const ELevelCellDir Dir) { return IsVertical(Dir) ? EHexFace::Right : static_cast<EHexFace>(Dir); }

	TYPICALSHOOTER_API ELevelCellDir Opposite(ELevelCellDir Dir);
	TYPICALSHOOTER_API FLevelCell GetNeighbor(const FLevelCell& Cell, ELevelCellDir Dir);

	/** Direction from From to an adjacent To (faces of one layer, or straight up / down); false if not adjacent. */
	TYPICALSHOOTER_API bool DirTowards(const FLevelCell& From, const FLevelCell& To, ELevelCellDir& OutDir);

	/** The six neighbours on the same layer, in face order. */
	TYPICALSHOOTER_API TArray<FLevelCell> GetFaceNeighbors(const FLevelCell& Cell);
}

/** All cells a level may use: LayerCount layers (0 = lowest), each a hex of Radius around the origin. */
struct TYPICALSHOOTER_API FLevelCellSpace
{
	int32 Radius = 0;
	int32 LayerCount = 1;
	/** Cells past the edge that may be taken now: a part of the level found no room inside (ArenaCores R15). */
	int32 Overflow = 0;

	bool Contains(const FLevelCell& Cell) const;

	/** Every cell inside the edge, layer by layer, each layer in spiral order (deterministic). */
	TArray<FLevelCell> GetCells() const;

	/** Neighbours inside the space: faces in order, then up, then down. */
	TArray<FLevelCell> GetNeighbors(const FLevelCell& Cell) const;
};
