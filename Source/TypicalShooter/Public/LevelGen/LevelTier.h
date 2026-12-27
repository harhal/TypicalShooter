// Tier (BossArena R6): what the biomes of one stretch of the run share: the boss on their boss arenas.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelTier.generated.h"

class AEnemyCharacter;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelTier : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The boss of every level of the tier, required. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tier")
	TSoftClassPtr<AEnemyCharacter> BossClass;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
