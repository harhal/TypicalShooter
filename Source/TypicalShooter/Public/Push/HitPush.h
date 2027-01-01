// What a hit carries besides its damage (push and stun R14, R15): a push and a stun, from the item that fired it. A crit does not
// multiply them, a piercing shot loses the same share of them as of the damage.

#pragma once

#include "CoreMinimal.h"
#include "HitPush.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FHitPush
{
	GENERATED_BODY()

	/** Speed it wants to give, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Push and Stun", meta = (ClampMin = 0, Units = "cm/s"))
	float Push = 0.f;

	/** Added to the stun built up by whom it hits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Push and Stun", meta = (ClampMin = 0))
	float Stun = 0.f;

	bool IsSet() const { return Push > 0.f || Stun > 0.f; }

	void Scale(float Factor);

	/** Server: gives it to Target, away along Direction; nothing if it is not set. */
	void ApplyTo(AActor& Target, const FVector& Direction) const;
};
