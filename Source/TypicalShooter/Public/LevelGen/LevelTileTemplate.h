// Level tile template: a prefab for one hex tile of a generated level plus how its faces join neighbours (LevelGeneration R1).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Hex/HexFaces.h"
#include "LevelTileTemplate.generated.h"

/** One face of an unrotated tile template. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelTileFace
{
	GENERATED_BODY()

	/** Floor height at this face, in height steps above the tile's base level (a ramp: 0 on one side, 1 on the other). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile", meta = (ClampMin = 0))
	int32 HeightOffset = 0;

	/** The generator may put a passage on this face; otherwise the face is always a wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile")
	bool bCanBePassage = true;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelTileTemplate : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	ULevelTileTemplate();

	/** Floor and content of the tile (a Blueprint or Packed Level Actor); walls between tiles come from the edge set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile")
	TSoftClassPtr<AActor> Prefab;

	/** Faces of the unrotated tile, indexed by EHexFace (Right, BottomRight, BottomLeft, Left, TopLeft, TopRight). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, EditFixedSize, Category = "Tile")
	TArray<FLevelTileFace> Faces;

	/** Rotations the generator may use: bit N = N * 60 degrees clockwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile", meta = (ClampMin = 1, ClampMax = 63))
	int32 AllowedRotations = 63;

	/** Role and biome tags (LevelGen.Tile.*). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile")
	FGameplayTagContainer Tags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile", meta = (ClampMin = 0))
	float Weight = 1.f;

	/** Face of the unrotated template that lands on Face after Rotation * 60 degrees clockwise. */
	static EHexFace ToTemplateFace(EHexFace Face, int32 Rotation);

	/** Floor height offset at Face of the tile placed with Rotation. */
	int32 GetFaceHeight(EHexFace Face, int32 Rotation) const;

	/** Faces that may be passages, for the tile placed with Rotation (bit per EHexFace). */
	int32 GetPassageMask(int32 Rotation) const;

	bool IsRotationAllowed(int32 Rotation) const;

private:
	const FLevelTileFace& GetTemplateFace(EHexFace TemplateFace) const;
};
