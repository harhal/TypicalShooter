// The explosion of a projectile (ItemUpgrades R4, R11): what it deals, how far, and its behaviour, an
// instanced struct like a shot pattern.

#pragma once

#include "CoreMinimal.h"
#include "Curses/CurseBehavior.h"
#include "Push/HitPush.h"
#include "Shooting/ShotDamage.h"
#include "StructUtils/InstancedStruct.h"
#include "ShotExplosion.generated.h"

struct FShotExplosion;

/** Where and with what a projectile explodes. */
struct FShotExplosionContext
{
	UWorld& World;
	FVector Center = FVector::ZeroVector;
	const FShotExplosion& Explosion;
	/** Of the weapon; may be null. */
	const FCurseBehavior* Curse = nullptr;
	/** What explodes (ignored by traces); may be null. */
	const AActor* Source = nullptr;
};

/** What happens at the explosion (R15). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FExplosionBehavior
{
	GENERATED_BODY()

	virtual ~FExplosionBehavior() = default;

	/** Server only. Returns whom it has killed. */
	virtual TArray<AActor*> Explode(const FShotExplosionContext& Context) const { return {}; }
};

/** Damage by type and a push away from the centre to every damage receiver within the radius, falling off towards the edge; walls (Visibility) stop it. */
USTRUCT(BlueprintType, meta = (DisplayName = "Radial Damage"))
struct TYPICALSHOOTER_API FRadialDamageExplosion : public FExplosionBehavior
{
	GENERATED_BODY()

	/** Share of the damage a target at the very edge of the radius takes; 1 = no falloff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ClampMin = 0, ClampMax = 1))
	float EdgeDamageShare = 0.f;

	virtual TArray<AActor*> Explode(const FShotExplosionContext& Context) const override;

	/** Damage share at Distance from the centre: 1 at the centre, EdgeDamageShare at Radius, 0 beyond. */
	float GetShare(float Distance, float Radius) const;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FShotExplosion
{
	GENERATED_BODY()

	/** By type, before the falloff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion")
	FShotDamage Damage;

	/** 0 = does not explode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ClampMin = 0, Units = "cm"))
	float Radius = 0.f;

	/** In the centre, before the same falloff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion")
	FHitPush Push;

	/** Empty = does not explode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ExcludeBaseStruct))
	TInstancedStruct<FExplosionBehavior> Behavior;

	bool CanExplode() const { return Radius > 0.f && Behavior.IsValid(); }

	/** Server only; nothing if it can not explode. Returns whom it has killed. */
	TArray<AActor*> Explode(UWorld& World, const FVector& Center, const FCurseBehavior* Curse = nullptr, const AActor* Source = nullptr) const;
};
