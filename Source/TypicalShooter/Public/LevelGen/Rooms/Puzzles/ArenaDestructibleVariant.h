// Looks of the destructible puzzle trigger (PuzzleSlots R11): crate, barrel, crystal, urn... as grey primitives, each with
// its weight and durability; listed in an arena style, else in the biome.

#pragma once

#include "CoreMinimal.h"
#include "ArenaDestructibleVariant.generated.h"

class UStaticMesh;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FArenaDestructibleVariant
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	FName Name;

	/** None = the engine cube. Scaled to Size as if it were a 100 cm cube standing on its origin's floor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	TSoftObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	FVector Size = FVector(60.0, 60.0, 60.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle", meta = (ClampMin = 0.01))
	float Durability = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle", meta = (ClampMin = 0))
	float Weight = 1.f;
};

namespace ArenaDestructibleVariants
{
	/** One of StyleList by weight, else of BiomeList; null if neither has one with a weight. */
	TYPICALSHOOTER_API const FArenaDestructibleVariant* Pick(const TArray<FArenaDestructibleVariant>& StyleList,
		const TArray<FArenaDestructibleVariant>& BiomeList, FRandomStream& Random);
}
