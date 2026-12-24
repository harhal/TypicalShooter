// A chamfer with a niche (BiomeSettings R20, NoConstantsInCode R3). Its blueprint holds the parts: under Niche what keeps its
// size whatever the chamfer's length, under Plain the wall shown where the niche has no place; parts under the root stretch.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelChamferNiche.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API ALevelChamferNiche : public ALevelTilePrefabActor
{
	GENERATED_BODY()

public:
	ALevelChamferNiche();

	/** The niche is shown: the plain wall is at least as long as it and no higher (not the two layers over a ramp). */
	bool HasNiche() const { return bHasNiche; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	bool FitsNiche() const;

	UPROPERTY(VisibleAnywhere, Category = "Niche")
	TObjectPtr<USceneComponent> Niche;

	UPROPERTY(VisibleAnywhere, Category = "Niche")
	TObjectPtr<USceneComponent> Plain;

	bool bHasNiche = false;
};
