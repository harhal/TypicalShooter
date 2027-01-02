// A kind of recycling station (ServiceRobots R1): the shape of its bay, what it makes of what, and how long and how often. A new
// kind is a new asset.

#pragma once

#include "Engine/DataAsset.h"
#include "Recycling/RecyclingRules.h"
#include "RecyclingStationType.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API URecyclingStationType : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Who fits in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recycling", meta = (Categories = "Bay"))
	FGameplayTag BayShape;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recycling", meta = (TitleProperty = "Cargo"))
	TArray<FRecyclingOutput> Outputs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recycling", meta = (ClampMin = "0", Units = "s"))
	float ProcessingTime = 0.f;

	/** After so many robots no new one can be called at the station until the level ends (R5a). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recycling", meta = (ClampMin = "0"))
	int32 RunsUntilLocked = 0;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
