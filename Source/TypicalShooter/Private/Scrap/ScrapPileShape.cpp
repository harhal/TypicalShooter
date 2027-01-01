#include "Scrap/ScrapPileShape.h"

#include "Engine/StaticMesh.h"
#include "Misc/DataValidation.h"

int32 UScrapPileShape::CountPieces(const float Amount) const
{
	return Amount <= 0.f ? 0 : FMath::Clamp(FMath::RoundToInt32(Amount * Pieces.Num()), FMath::Min(1, Pieces.Num()), Pieces.Num());
}

#if WITH_EDITOR
EDataValidationResult UScrapPileShape::IsDataValid(FDataValidationContext& Context) const
{
	if (Pieces.IsEmpty() || Pieces.ContainsByPredicate([](const FScrapPiece& Piece) { return !Piece.Mesh; }))
	{
		Context.AddError(INVTEXT("The pile has no pieces, or one of them is not seen: Pieces -> Mesh."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
