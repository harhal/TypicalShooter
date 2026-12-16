// Layout profile (BiomeSettings R12): the shape of a run level as an asset — counts, sizes, chances, puzzles, rarity steps.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelLayoutProfile.generated.h"

/** Referenced by the run's levels (FRunLevel::LayoutProfile), so a level's shape does not depend on its biome. */
UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelLayoutProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ShowOnlyInnerProperties))
	FLevelRoomsParams Rooms;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

namespace LevelLayoutProfiles
{
	/** Generates levels of the profile on a few seeds, big arenas of every height; a line per seed without a layout. */
	TYPICALSHOOTER_API TArray<FString> Check(const ULevelLayoutProfile& Profile);
}
