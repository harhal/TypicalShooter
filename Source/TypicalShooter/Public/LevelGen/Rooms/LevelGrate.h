// A grey box grated floor (LevelStructures R13): a cell's floor of thin bars one sees through, with an invisible slab
// pawns stand on; sight (Visibility, Camera) and shots (Projectile) pass. Placed like a floor (cell centre, top at 0).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelGrate.generated.h"

class UStaticMeshComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelGrate : public ALevelTilePrefabActor
{
	GENERATED_BODY()

public:
	ALevelGrate();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Distance between the bars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grate", meta = (ClampMin = 10))
	float BarSpacing = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grate", meta = (ClampMin = 1))
	float BarWidth = 10.f;

private:
	UPROPERTY(VisibleAnywhere, Category = "Grate")
	TObjectPtr<USceneComponent> Root;

	/** The invisible walkable hex: three boxes. */
	UPROPERTY(VisibleAnywhere, Category = "Grate")
	TArray<TObjectPtr<UStaticMeshComponent>> Slabs;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Bars;
};
