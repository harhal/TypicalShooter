// Passage graph of a generated level: which faces between neighbouring tiles are open (LevelGeneration R7).

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "Hex/HexFaces.h"

/** Tiles of a level and their passage masks (bit per EHexFace). Not replicated: rebuilt from the seed. */
struct TYPICALSHOOTER_API FLevelGraph
{
	void AddTile(const FHhAxialCoord& Tile);
	bool Contains(const FHhAxialCoord& Tile) const { return Passages.Contains(Tile); }

	/** Opens the passage between two adjacent tiles of the graph (both sides); false if they are not adjacent or missing. */
	bool Connect(const FHhAxialCoord& A, const FHhAxialCoord& B);
	/** Closes the passage between two adjacent tiles (both sides). */
	void Disconnect(const FHhAxialCoord& A, const FHhAxialCoord& B);
	bool HasPassage(const FHhAxialCoord& Tile, EHexFace Face) const;
	int32 GetPassageMask(const FHhAxialCoord& Tile) const;

	/** Number of open faces (1 = dead end). */
	int32 GetDegree(const FHhAxialCoord& Tile) const;

	/** Tiles behind the open faces of Tile, in face order. */
	TArray<FHhAxialCoord> GetLinkedTiles(const FHhAxialCoord& Tile) const;

	/** Tiles in insertion order (deterministic, unlike map iteration). */
	const TArray<FHhAxialCoord>& GetTiles() const { return Tiles; }

private:
	TArray<FHhAxialCoord> Tiles;
	TMap<FHhAxialCoord, int32> Passages;
};
