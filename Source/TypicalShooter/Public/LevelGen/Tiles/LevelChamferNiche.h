// A chamfer with a niche (BiomeSettings R20, NoConstantsInCode R3). Its blueprint holds the parts: under Niche the niche, under
// Plain the wall shown where the niche has no place (a layer of a stack over a ramp). The actor is never scaled (ChamferKinds R8).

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

	/** The niche is shown: the plain wall is at least as long as it and no higher, and it is alone, not a layer of a stack. */
	bool HasNiche() const { return bHasNiche; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void HandleTileContext() override;

private:
	bool FitsNiche() const;
	void ShowNicheOrWall();

	UPROPERTY(VisibleAnywhere, Category = "Niche")
	TObjectPtr<USceneComponent> Niche;

	UPROPERTY(VisibleAnywhere, Category = "Niche")
	TObjectPtr<USceneComponent> Plain;

	bool bHasNiche = false;
};
