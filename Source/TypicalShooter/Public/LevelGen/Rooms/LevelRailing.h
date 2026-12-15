// A grey box railing on an overlook face (LevelStructures R12): two low bars along the face with a gap in the middle -
// one sees and shoots over it and can step through the gap to jump down. Placed like a wall (face middle, +X out).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelRailing.generated.h"

class UStaticMeshComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelRailing : public ALevelTilePrefabActor
{
	GENERATED_BODY()

public:
	ALevelRailing();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Height of the bars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Railing")
	float Height = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Railing")
	float Thickness = 15.f;

	/** Share of the face left open in the middle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Railing", meta = (ClampMin = 0, ClampMax = 0.9))
	float GapShare = 0.35f;

	UStaticMeshComponent* GetBar(const int32 Index) const { return Bars[Index]; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Railing")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Railing")
	TObjectPtr<UStaticMeshComponent> Bars[2];
};
