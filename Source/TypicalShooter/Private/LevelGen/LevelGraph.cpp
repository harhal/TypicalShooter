#include "LevelGen/LevelGraph.h"

void FLevelGraph::AddTile(const FHhAxialCoord& Tile)
{
	if (!Passages.Contains(Tile))
	{
		Tiles.Add(Tile);
		Passages.Add(Tile, 0);
	}
}

bool FLevelGraph::Connect(const FHhAxialCoord& A, const FHhAxialCoord& B)
{
	EHexFace Face;
	if (!Contains(A) || !Contains(B) || !HexFaces::FaceTowards(A, B, Face))
	{
		return false;
	}
	Passages[A] |= HexFaces::Bit(Face);
	Passages[B] |= HexFaces::Bit(HexFaces::Opposite(Face));
	return true;
}

bool FLevelGraph::OpenToOutside(const FHhAxialCoord& Tile, const EHexFace Face)
{
	if (!Contains(Tile) || Contains(HexFaces::GetNeighbor(Tile, Face)))
	{
		return false;
	}
	Passages[Tile] |= HexFaces::Bit(Face);
	return true;
}

void FLevelGraph::Disconnect(const FHhAxialCoord& A, const FHhAxialCoord& B)
{
	EHexFace Face;
	if (Contains(A) && Contains(B) && HexFaces::FaceTowards(A, B, Face))
	{
		Passages[A] &= ~HexFaces::Bit(Face);
		Passages[B] &= ~HexFaces::Bit(HexFaces::Opposite(Face));
	}
}

bool FLevelGraph::HasPassage(const FHhAxialCoord& Tile, const EHexFace Face) const
{
	return HexFaces::IsOpen(GetPassageMask(Tile), Face);
}

int32 FLevelGraph::GetPassageMask(const FHhAxialCoord& Tile) const
{
	const int32* Mask = Passages.Find(Tile);
	return Mask ? *Mask : 0;
}

int32 FLevelGraph::GetDegree(const FHhAxialCoord& Tile) const
{
	return FMath::CountBits(static_cast<uint64>(GetPassageMask(Tile)));
}

TArray<FHhAxialCoord> FLevelGraph::GetLinkedTiles(const FHhAxialCoord& Tile) const
{
	TArray<FHhAxialCoord> Linked;
	for (int32 Index = 0; Index < HexFaces::Num; ++Index)
	{
		const EHexFace Face = HexFaces::FromIndex(Index);
		const FHhAxialCoord Neighbor = HexFaces::GetNeighbor(Tile, Face);
		if (HasPassage(Tile, Face) && Contains(Neighbor))
		{
			Linked.Add(Neighbor);
		}
	}
	return Linked;
}
