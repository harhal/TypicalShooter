// Damage carried by one projectile hit: an amount per damage type tag.
// Replicates through its own NetSerialize: the generic net serialization does not support TMap (it logs
// "Replicated TMaps are not supported." and drops the map), and FShotDamage sits in replicated item fragments.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ShotDamage.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FShotDamage
{
	GENERATED_BODY()

	/** Damage per type (keys under Damage.Type). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (Categories = "Damage.Type"))
	TMap<FGameplayTag, float> Amounts;

	/** What the damage does besides its amounts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (Categories = "Damage.Trait"))
	FGameplayTagContainer Tags;

	/** Who fired the shot (may be null). */
	UPROPERTY(BlueprintReadWrite, Category = "Damage")
	TWeakObjectPtr<AActor> Instigator;

	/** Amount of one damage type, 0 if absent. */
	float Get(const FGameplayTag& Type) const;

	/** Sum over all types. */
	float GetTotal() const;

	bool HasTrait(const FGameplayTag& Trait) const { return Tags.HasTag(Trait); }

	/** True if any type deals positive damage. */
	bool HasDamage() const;

	/** Multiplies every amount by Factor (clamped to >= 0). */
	void Scale(float Factor);

	/** Takes up to Room off the total, every type loses the same share. Returns how much. */
	float TakeOff(float Room);

	/** Amounts as {tag, value} pairs, Tags, then Instigator (only with a package map). */
	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);
};

template<>
struct TStructOpsTypeTraits<FShotDamage> : public TStructOpsTypeTraitsBase2<FShotDamage>
{
	enum
	{
		WithNetSerializer = true,
	};
};
