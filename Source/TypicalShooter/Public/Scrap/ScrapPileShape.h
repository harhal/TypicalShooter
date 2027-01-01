// How a full pile of scrap lies (DeathEffects R7): its pieces in the order they came to lie, so that the first ones of them are a
// smaller pile. Baked in Blender.

#pragma once

#include "Engine/DataAsset.h"
#include "ScrapPileShape.generated.h"

class UStaticMesh;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FScrapPiece
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scrap")
	TObjectPtr<UStaticMesh> Mesh;

	/** In the pile, whose origin is on the floor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scrap")
	FTransform Lies;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API UScrapPileShape : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scrap", meta = (TitleProperty = "Mesh"))
	TArray<FScrapPiece> Pieces;

	/** How many of the pieces a pile with Amount (0-1) shows; any scrap at all is seen. */
	int32 CountPieces(float Amount) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
