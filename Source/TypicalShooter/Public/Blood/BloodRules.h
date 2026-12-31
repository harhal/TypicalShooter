// All numbers of blood in one asset (BloodAndLeech R20), so that its validation sees them together.

#pragma once

#include "Blood/BloodPrices.h"
#include "Engine/DataAsset.h"
#include "BloodRules.generated.h"

class ABloodPuddle;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API UBloodRules : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blood")
	FBloodPrices Prices;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puddles")
	TSubclassOf<ABloodPuddle> PuddleClass;

	/** Small wounds add up to this much of a portion before a puddle shows (R1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puddles", meta = (ClampMin = "0", ClampMax = "1"))
	float SmallestSpill = 0.f;

	/** Blood spilled this close to a puddle runs into it (R3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puddles", meta = (ClampMin = "0", Units = "cm"))
	float MergeDistance = 0.f;

	/** What does not fit the puddles there makes a new one at most this far away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puddles", meta = (ClampMin = "0", Units = "cm"))
	float ScatterDistance = 0.f;

	/** The floor is looked for this far under the wounded one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puddles", meta = (ClampMin = "0", Units = "cm"))
	float FloorReach = 0.f;

	/** The oldest puddle over this number goes away (R3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puddles", meta = (ClampMin = "0"))
	int32 MaxPuddles = 0;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
