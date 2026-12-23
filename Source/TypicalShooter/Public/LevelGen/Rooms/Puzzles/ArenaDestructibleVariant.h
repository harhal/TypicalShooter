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

	/** None = the mesh of the trigger's blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** The mesh is scaled to it, standing on the floor, cm; zero = as in the blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	FVector Size = FVector::ZeroVector;

	/** 0 = as in the blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle", meta = (ClampMin = 0))
	float Durability = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle", meta = (ClampMin = 0))
	float Weight = 1.f;
};

namespace ArenaDestructibleVariants
{
	/** One of StyleList by weight, else of BiomeList; null if neither has one with a weight. */
	TYPICALSHOOTER_API const FArenaDestructibleVariant* Pick(const TArray<FArenaDestructibleVariant>& StyleList,
		const TArray<FArenaDestructibleVariant>& BiomeList, FRandomStream& Random);
}
