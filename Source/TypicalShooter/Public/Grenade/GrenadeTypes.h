// Grenade data (receiver abilities R13-R15): the receiver base (FGrenadeParams), what a thrown grenade remembers
// (FGrenadeSnapshot) and explosion behaviors (instanced structs, like a shot pattern; v1: radial damage).

#pragma once

#include "CoreMinimal.h"
#include "Curses/ReceiverCurse.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotPattern.h"
#include "StructUtils/InstancedStruct.h"
#include "GrenadeTypes.generated.h"

struct FGrenadeSnapshot;

/** Where and with what a grenade explodes. */
struct FGrenadeExplosionContext
{
	UWorld* World = nullptr;
	FVector Center = FVector::ZeroVector;
	const FGrenadeSnapshot& Snapshot;
	/** The exploding grenade (ignored by traces); may be null. */
	AActor* Grenade = nullptr;
};

/** Explosion behavior of a grenade receiver: what happens when the fuse ends (R15). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FGrenadeExplosion
{
	GENERATED_BODY()

	virtual ~FGrenadeExplosion() = default;

	/** Server only. */
	virtual void Explode(const FGrenadeExplosionContext& Context) const {}
};

/** Damage by type to every damage receiver within the radius, falling off towards the edge; walls (Visibility) stop it. */
USTRUCT(BlueprintType, meta = (DisplayName = "Radial Damage"))
struct TYPICALSHOOTER_API FRadialDamageExplosion : public FGrenadeExplosion
{
	GENERATED_BODY()

	/** Share of the damage a target at the very edge of the radius takes; 1 = no falloff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ClampMin = 0, ClampMax = 1))
	float EdgeDamageShare = 0.25f;

	virtual void Explode(const FGrenadeExplosionContext& Context) const override;

	/** Damage share at Distance from the centre: 1 at the centre, EdgeDamageShare at Radius, 0 beyond. */
	float GetShare(float Distance, float Radius) const;
};

/** Base parameters of a grenade receiver (R13-R15). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FGrenadeParams
{
	GENERATED_BODY()

	FGrenadeParams();

	/** Launch speed along the aim, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade", meta = (ClampMin = 0, Units = "cm/s"))
	float ThrowSpeed = 1500.f;

	/** Time from the throw to the explosion, seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade", meta = (ClampMin = 0, Units = "s"))
	float FuseTime = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade", meta = (ClampMin = 0, Units = "cm"))
	float Radius = 400.f;

	/** Explosion damage by type, before falloff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade")
	FShotDamage Damage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grenade", meta = (ExcludeBaseStruct))
	TInstancedStruct<FGrenadeExplosion> Explosion;

	/** One grenade per point of a throw, offsets in degrees around the aim (R13). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw")
	FShotPattern Pattern;

	/** Throws in a series per button press (R13). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (ClampMin = 1))
	int32 ThrowsPerSeries = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (ClampMin = 0, Units = "s"))
	float ThrowInterval = 0.2f;

	/** Time after the series before the next one, seconds (R16). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw", meta = (ClampMin = 0, Units = "s"))
	float Cooldown = 6.f;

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
	TInstancedStruct<FGrenadeExplosion> Explosion;

	/** Curse of the grenade receiver (R14, R21, R22); empty = none. */
	UPROPERTY(BlueprintReadOnly, Category = "Grenade")
	TInstancedStruct<FReceiverCurse> Curse;
};
