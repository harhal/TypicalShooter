// Curses (ItemUpgrades R4): an extra behaviour of a base's shots, explosions and stopped hits with fixed parameters. An instanced
// struct given by an item (FItemCurse); the abilities hand it to what they create, which calls the curse's hook for its event.

#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "CurseBehavior.generated.h"

/** Someone hit by a cursed projectile or explosion. */
struct FCurseHit
{
	AActor* Target = nullptr;
	/** Unit direction away from the source (the shooter for a projectile, the centre for an explosion). */
	FVector Direction = FVector::ForwardVector;
	AActor* Instigator = nullptr;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FCurseBehavior
{
	GENERATED_BODY()

	virtual ~FCurseBehavior() = default;

	/** A weapon projectile hit something (server). */
	virtual void OnProjectileHit(const FCurseHit& Hit) const {}
	/** An explosion hit a damage receiver (server). */
	virtual void OnExplosionHit(const FCurseHit& Hit) const {}
	/** The shield of Owner stopped a hit (server). */
	virtual void OnShieldBlock(AActor& Owner) const {}

	/** Projectiles / grenades stick to the first thing they hit and move with it: their damage gets the tag for it. */
	virtual bool IsSticky() const { return false; }
};

/** Sticky: a weapon projectile sticks into its first hit (no piercing), a grenade sticks to the first thing it
 *  touches - an enemy or a surface - stops bouncing and explodes there when its fuse ends, following what it stuck to. */
USTRUCT(BlueprintType, meta = (DisplayName = "Sticky"))
struct TYPICALSHOOTER_API FStickyCurse : public FCurseBehavior
{
	GENERATED_BODY()

	virtual bool IsSticky() const override { return true; }
};

/** Knockback: pushes away whoever the weapon or grenade hits; a shield block pushes enemies around its owner. */
USTRUCT(BlueprintType, meta = (DisplayName = "Knockback"))
struct TYPICALSHOOTER_API FKnockbackCurse : public FCurseBehavior
{
	GENERATED_BODY()

	/** Strength of the push: horizontal speed it wants to give, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Curse", meta = (ClampMin = 0, Units = "cm/s"))
	float Speed = 0.f;

	/** Upward speed added so the pushed leave the ground, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Curse", meta = (ClampMin = 0, Units = "cm/s"))
	float Lift = 0.f;

	/** A shield block pushes pawns within this radius around the owner, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Curse", meta = (ClampMin = 0, Units = "cm"))
	float ShieldRadius = 0.f;

	virtual void OnProjectileHit(const FCurseHit& Hit) const override;
	virtual void OnExplosionHit(const FCurseHit& Hit) const override;
	virtual void OnShieldBlock(AActor& Owner) const override;

	/** Pushes Target along Direction: FPush decides how much of it reaches whom. */
	void Push(AActor& Target, const FVector& Direction) const;
};
