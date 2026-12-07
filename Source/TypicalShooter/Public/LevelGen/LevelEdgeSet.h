// Edge set: the prefab put on each kind of face between tiles (LevelGeneration R2).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/LevelLayout.h"
#include "LevelEdgeSet.generated.h"

/**
 * A piece for faces of one kind and floor difference. The builder puts its origin at the middle of the face on the
 * lower floor, local +X pointing away from the higher side (ledges: the drop direction; level faces: out of the tile
 * the face is listed from).
 */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelEdgePiece
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edge")
	ELevelEdgeKind Kind = ELevelEdgeKind::Wall;

	/** Floor difference across the face, in height steps (walls between levels need taller pieces). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edge", meta = (ClampMin = 0))
	int32 HeightDifference = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edge")
	TSoftClassPtr<AActor> Prefab;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelEdgeSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Edge")
	TArray<FLevelEdgePiece> Pieces;

	/** The piece for Kind and HeightDifference; nullptr if the set has none (nothing is built on such faces). */
	const FLevelEdgePiece* FindPiece(ELevelEdgeKind Kind, int32 HeightDifference) const;
};
