// Builds a generated layout in the world: tile prefabs and edge pieces (LevelGeneration R13).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelBuilder.generated.h"

class ULevelEdgeSet;
struct FLevelLayout;

UCLASS()
class TYPICALSHOOTER_API ALevelBuilder : public AActor
{
	GENERATED_BODY()

public:
	/** Tag on spawned tile prefabs / edge pieces. */
	static const FName TileTag;
	static const FName EdgeTag;

	ALevelBuilder();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	TObjectPtr<const ULevelEdgeSet> EdgeSet;

	/** Removes the previous build, then spawns every tile prefab and edge piece of Layout (local, not replicated). */
	void Build(const FLevelLayout& Layout);

	/** Destroys everything the last Build spawned. */
	UFUNCTION(BlueprintCallable, Category = "Level Generation")
	void Clear();

	const TArray<TObjectPtr<AActor>>& GetBuiltActors() const { return BuiltActors; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	AActor* SpawnPiece(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform, FName Tag);

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> BuiltActors;
};
