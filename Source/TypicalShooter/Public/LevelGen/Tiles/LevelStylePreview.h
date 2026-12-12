// A style on the tile workshop map (LevelTiles R8): builds the mini layout (LevelStylePreviewLayout) from a tile set and
// a style with the level builder's own piece spawner, on the preview's transform. The pieces are transient (not saved).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelStylePreview.generated.h"

class ULevelBiome;
class ULevelTileSet;
class ULevelTileStyle;

UCLASS(PrioritizeCategories = "Style Preview", HideCategories = (Rendering, Physics, Collision, Input, HLOD, Networking, Replication, Cooking, WorldPartition, DataLayers, LevelInstance, ChildActorComponent, Lighting, LOD))
class TYPICALSHOOTER_API ALevelStylePreview : public AActor
{
	GENERATED_BODY()

public:
	ALevelStylePreview();

	/** Biome whose rooms part supplies what the set lacks (its fields, niche settings) and the theme without a style. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style Preview")
	TObjectPtr<const ULevelBiome> Biome;

	/** Tiles to build with; none = the biome's set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style Preview")
	TObjectPtr<const ULevelTileSet> TileSet;

	/** Theme of the pieces; none = the biome's. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style Preview")
	TObjectPtr<const ULevelTileStyle> Style;

	/** Picks the tile variants and niches. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Style Preview")
	int32 Seed = 1;

	/** Builds the mini layout again. */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Style Preview")
	void Rebuild();

	const TArray<TObjectPtr<AActor>>& GetPieces() const { return Pieces; }

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Destroyed() override;

private:
	void ClearPieces();

	/** Transient: the pieces are not saved with the map. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> Pieces;
};
