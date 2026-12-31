// What a portion of blood costs the player who loses it and gives the one who gets it back (BloodAndLeech R20): one's own blood
// is always at a loss, whatever way it goes round.

#pragma once

#include "CoreMinimal.h"
#include "BloodPrices.generated.h"

/** Health per portion of blood. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FBloodPrices
{
	GENERATED_BODY()

	/** Lost with a portion that a wound spills on the floor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lost", meta = (ClampMin = "0"))
	float Wound = 0.f;

	/** Lost with a portion that a leech bites out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lost", meta = (ClampMin = "0"))
	float Bite = 0.f;

	/** Lost with a portion given to a leech. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lost", meta = (ClampMin = "0"))
	float Donation = 0.f;

	/** Healed by a portion injected from a leech. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Healed", meta = (ClampMin = "0"))
	float Injection = 0.f;

	/** Healed by a portion from the healing station. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Healed", meta = (ClampMin = "0"))
	float Station = 0.f;

	/** Every price is set. */
	bool IsComplete() const;

	/** The dearest way back heals less than the cheapest way out takes. */
	bool IsAlwaysALoss() const;
};
