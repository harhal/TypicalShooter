// The blast of NeoPlasma, one for everybody who carries it (NeoPlasma R1, R4, R4a): radial damage, stopped by walls, then a pool of
// plasma on the floor below.

#pragma once

#include "CoreMinimal.h"
#include "Push/HitPush.h"
#include "Templates/SubclassOf.h"
#include "NeoPlasmaBlast.generated.h"

class AActor;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FNeoPlasmaBlast
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blast", meta = (ClampMin = "0", Units = "cm"))
	float Radius = 0.f;

	/** Physical damage in the middle at level 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blast", meta = (ClampMin = "0"))
	float Damage = 0.f;

	/** In the middle too, and it falls off the same way. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blast")
	FHitPush Push;

	/** Share of the damage and the push at the edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blast", meta = (ClampMin = "0", ClampMax = "1"))
	float EdgeShare = 0.f;

	/** An INeoPlasmaPool; its size, time and damage are its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blast", meta = (MustImplement = "/Script/TypicalShooter.NeoPlasmaPool"))
	TSubclassOf<AActor> PoolClass;

	/** The floor for the pool is looked for this far down; without a floor there is no pool. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blast", meta = (ClampMin = "0", Units = "cm"))
	float FloorProbe = 0.f;

	/** Server: goes off at Center, DamageScale times its damage. Holder is neither hurt nor in the way; Source is credited. */
	void Explode(AActor& Holder, const FVector& Center, float DamageScale, AActor* Source) const;

	/** It hurts somebody and leaves a pool. */
	bool IsComplete() const { return Radius > 0.f && Damage > 0.f && PoolClass && FloorProbe > 0.f; }
};
