#include "LevelGen/LevelEdgeSet.h"

const FLevelEdgePiece* ULevelEdgeSet::FindPiece(const ELevelEdgeKind Kind, const int32 HeightDifference) const
{
	return Pieces.FindByPredicate([Kind, HeightDifference](const FLevelEdgePiece& Piece)
	{
		return Piece.Kind == Kind && Piece.HeightDifference == HeightDifference;
	});
}
