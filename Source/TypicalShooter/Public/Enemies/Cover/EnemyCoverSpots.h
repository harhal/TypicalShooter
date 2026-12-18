// Where an enemy can take cover next to an arena cover (enemy tactics R6): spots on both sides with the direction away
// from the cover, low (half cover: crouch) or high, and where to peek from - stand up behind a half cover, step past the
// edge of a full one. Pure geometry from the cover's shape; projection to the navmesh is the registry's job.

#pragma once

#include "CoreMinimal.h"
#include "EnemyCoverSpots.generated.h"

class ALevelCover;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyCoverSpotSettings
{
	GENERATED_BODY()

	/** Distance of a spot from the cover's face (room for the capsule). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0", Units = "cm"))
	float StandOff = 60.f;

	/** Spots along a half slab at least this far apart. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "10", Units = "cm"))
	float SpotSpacing = 120.f;

	/** A peek point beside a full cover lies this far past its edge. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "0", Units = "cm"))
	float PeekStep = 70.f;

	/** Walking to a cover spot or peek point ends this close to it (a stand point allows much more). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = "5", Units = "cm"))
	float AcceptanceRadius = 25.f;
};

/** Shape of a cover: transform on its floor; a slab is Thickness along local X and Length along local Y; a corner's two
 *  walls (Length each) run from the origin at +-120° (+X points out through the corner, TileOccupancy R7). */
struct FEnemyCoverShape
{
	FTransform Transform;
	bool bPillar = false;
	bool bCorner = false;
	/** Half height: hide crouching, shoot standing. */
	bool bLow = false;
	float Thickness = 40.f;
	float Length = 250.f;
	float PillarSize = 160.f;
};

struct FEnemyCoverSpot
{
	/** On the floor, next to the cover. */
	FVector Location = FVector::ZeroVector;
	/** Horizontal, away from the cover: the side the spot is on. */
	FVector Normal = FVector::ForwardVector;
	bool bLow = false;
	/** Where to step to shoot (Location itself for a low cover: stand up). */
	TArray<FVector, TInlineAllocator<2>> PeekPoints;
};

namespace EnemyCoverSpots
{
	TYPICALSHOOTER_API TArray<FEnemyCoverSpot> Build(const FEnemyCoverShape& Shape, const FEnemyCoverSpotSettings& Settings);

	TYPICALSHOOTER_API FEnemyCoverShape ShapeOf(const ALevelCover& Cover);

	/** Spots of a standing cover; none of a broken one. */
	TYPICALSHOOTER_API TArray<FEnemyCoverSpot> FromCover(const ALevelCover& Cover, const FEnemyCoverSpotSettings& Settings);
}
