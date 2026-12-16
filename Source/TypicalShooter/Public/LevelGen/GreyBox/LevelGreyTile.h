// Grey box tile prefab: a hex floor slab, plus a ramp up to every raised face (LevelGeneration, iteration 11).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreyTile.generated.h"

UCLASS()
class TYPICALSHOOTER_API ALevelGreyTile : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	ALevelGreyTile();

	/** Height steps by which each face (EHexFace order, unrotated) is above the tile floor: a ramp from the centre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box", EditFixedSize)
	TArray<int32> FaceRise;

	/** Depth of the floor slab below the floor, so cliffs between levels are solid. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float SlabDepth = 1000.f;

protected:
	virtual void BuildGeometry() override;

private:
	/** The Grate variant: an invisible walkable hex sight and shots pass, bars across it (LevelStructures R13). */
	void BuildGrate();
};
