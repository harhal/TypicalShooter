// A tile style: materials per tile role and colours, shared by biomes and arena styles (LevelTiles R4).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/LevelVisualTheme.h"
#include "LevelTileStyle.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelTileStyle : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style")
	FLevelVisualTheme Theme;
};
