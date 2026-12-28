// Grenade data (receiver abilities R13-R15): the receiver base (FGrenadeParams), what a thrown grenade remembers
// (FGrenadeSnapshot).

#pragma once

#include "CoreMinimal.h"
#include "Curses/ReceiverCurse.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotExplosion.h"
#include "Shooting/ShotPattern.h"
#include "StructUtils/InstancedStruct.h"
#include "GrenadeTypes.generated.h"

/** Base parameters of a grenade receiver (R13-R15). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FGrenadeParams
{
	GENERATED_BODY()

	FGrenadeParams();

	/** Launch speed along the aim, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade", meta = (ClampMin = 0, Units = "cm/s"))
	float ThrowSpeed = 0.f;

	/** Time from the throw to the explosion, seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade", meta = (ClampMin = 0, Units = "s"))
	float FuseTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade", meta = (ClampMin = 0, Units = "cm"))
	float Radius = 0.f;

	/** Explosion damage by type, before falloff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade")
	FShotDamage Damage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade", meta = (ExcludeBaseStruct))
	TInstancedStruct<FExplosionBehavior> Explosion;

	/** One grenade per point of a throw, offsets in degrees around the aim (R13). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw")
	FShotPattern Pattern;

	/** Throws in a series per button press (R13). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (ClampMin = 1))
	int32 ThrowsPerSeries = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (ClampMin = 0, Units = "s"))
	float ThrowInterval = 0.f;

	/** Time after the series before the next one, seconds (R16). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (ClampMin = 0, Units = "s"))
	float Cooldown = 0.f;

	/** Time from the first throw to the end of the series. */
	float GetSeriesDuration() const { return FMath::Max(ThrowsPerSeries - 1, 0) * ThrowInterval; }
};

/** Everything a thrown grenade's explosion needs, fixed at the throw (R14). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FGrenadeSnapshot
{
	GENERATED_BODY()

	/** With the grenade stats and the crit of the throw applied. */
	UPROPERTY(BlueprintReadOnly, Category = "Grenade")
	FShotDamage Damage;

	UPROPERTY(BlueprintReadOnly, Category = "Grenade")
	float Radius = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Grenade")
	float FuseTime = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Grenade")
	TInstancedStruct<FExplosionBehavior> Explosion;

	/** Curse of the grenade receiver (R14, R21, R22); empty = none. */
	UPROPERTY(BlueprintReadOnly, Category = "Grenade")
	TInstancedStruct<FReceiverCurse> Curse;

	FShotExplosion GetExplosion() const { return { Damage, Radius, Explosion }; }
};
