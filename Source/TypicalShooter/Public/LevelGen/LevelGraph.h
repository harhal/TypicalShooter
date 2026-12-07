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
	/** Opens Face of Tile to the outside (an entrance / exit gate); false if a graph tile is behind it. */
	bool OpenToOutside(const FHhAxialCoord& Tile, EHexFace Face);

	/** Closes the passage between two adjacent tiles (both sides). */
	void Disconnect(const FHhAxialCoord& A, const FHhAxialCoord& B);
	bool HasPassage(const FHhAxialCoord& Tile, EHexFace Face) const;
	int32 GetPassageMask(const FHhAxialCoord& Tile) const;

	/** Number of open faces, gates to the outside included (1 = dead end). */
	int32 GetDegree(const FHhAxialCoord& Tile) const;

	/** Graph tiles behind the open faces of Tile, in face order (gates to the outside are skipped). */
	TArray<FHhAxialCoord> GetLinkedTiles(const FHhAxialCoord& Tile) const;

	/** Tiles in insertion order (deterministic, unlike map iteration). */
	const TArray<FHhAxialCoord>& GetTiles() const { return Tiles; }

private:
	TArray<FHhAxialCoord> Tiles;
	TMap<FHhAxialCoord, int32> Passages;
};
