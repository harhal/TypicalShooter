#include "LevelGen/LevelLayoutEdges.h"

namespace LevelLayoutEdges
{
	int32 GetFloor(const FLevelLayout& Layout, const FHhAxialCoord& Tile, const EHexFace Face)
	{
		return LevelLayout::GetFloorHeight(Layout.Placements.FindRef(Tile), Layout.Heights.FindRef(Tile), Face);
	}

	ELevelEdgeKind ClassifyOuter(const FLevelPoints& Points, const FHhAxialCoord& Tile, const EHexFace Face)
	{
		if (Points.Entrance == Tile && Points.EntranceFace == Face)
		{
			return ELevelEdgeKind::EntranceGate;
		}
		for (int32 Index = 0; Index < Points.Exits.Num() && Index < Points.ExitFaces.Num(); ++Index)
		{
			if (Points.Exits[Index] == Tile && Points.ExitFaces[Index] == Face)
			{
				return ELevelEdgeKind::ExitGate;
			}
		}
		return ELevelEdgeKind::Border;
	}

	ELevelEdgeKind ClassifyInner(const FLevelEdge& Edge, const bool bPassage)
	{
		const int32 Step = FMath::Abs(Edge.FloorHere - Edge.FloorThere);
		if (!bPassage || Step > 1)
		{
			return ELevelEdgeKind::Wall;
		}
		return Step == 0 ? ELevelEdgeKind::Passage : ELevelEdgeKind::Ledge;
	}
}

namespace LevelLayout
{
	FLevelEdge ClassifyEdge(const FLevelLayout& Layout, const FHhAxialCoord& Tile, const EHexFace Face)
	{
		using namespace LevelLayoutEdges;
		FLevelEdge Edge;
		Edge.Tile = Tile;
		Edge.Face = Face;
		Edge.FloorHere = GetFloor(Layout, Tile, Face);
		const FHhAxialCoord Neighbor = HexFaces::GetNeighbor(Tile, Face);
		if (!Layout.Graph.Contains(Neighbor))
		{
			Edge.FloorThere = Edge.FloorHere;
			Edge.Kind = ClassifyOuter(Layout.Points, Tile, Face);
			return Edge;
		}
		Edge.FloorThere = GetFloor(Layout, Neighbor, HexFaces::Opposite(Face));
		Edge.Kind = ClassifyInner(Edge, Layout.Graph.HasPassage(Tile, Face));
		return Edge;
	}

	void BuildEdges(FLevelLayout& Layout)
	{
		Layout.Edges.Reset();
		for (const FHhAxialCoord& Tile : Layout.Graph.GetTiles())
		{
			for (int32 Index = 0; Index < HexFaces::Num; ++Index)
			{
				const EHexFace Face = HexFaces::FromIndex(Index);
				// A face shared by two tiles is listed from the side where it is Right, BottomRight or BottomLeft.
				const bool bShared = Layout.Graph.Contains(HexFaces::GetNeighbor(Tile, Face));
				if (!bShared || Index < HexFaces::Num / 2)
				{
					Layout.Edges.Add(ClassifyEdge(Layout, Tile, Face));
				}
			}
		}
	}
}
