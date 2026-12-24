// A group of a tile prefab's parts for one variant (NoConstantsInCode R3): a wall and its railing, a floor and its grate hang
// under their groups in the blueprint, the tile shows the group its place asks for. Parts outside the groups always show.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelTileVariantComponent.generated.h"

UCLASS(ClassGroup = (LevelGen), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULevelTileVariantComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile")
	ELevelTileVariant Variant = ELevelTileVariant::Default;

	/** Shows Actor's group of Variant (none: the default one) and hides the others. */
	static void Show(const AActor& Actor, ELevelTileVariant Variant);
};
