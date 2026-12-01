// Curses of receivers (receiver abilities R20-R23): an extra behavior of one receiver, fixed parameters (no stats).
// A curse is an instanced struct on the receiver; each ability hands it to what it creates (projectile, grenade
// snapshot, raised shield), which calls the curse's hook for its event. v1: knockback (and sticky, iteration 14).

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/ReceiverSlots.h"
#include "StructUtils/InstancedStruct.h"
#include "ReceiverCurse.generated.h"

/** Someone hit by a cursed projectile or explosion. */
struct FCurseHit
{
	AActor* Target = nullptr;
	/** Unit direction away from the source (the shooter for a projectile, the centre for an explosion). */
	FVector Direction = FVector::ForwardVector;
	AActor* Instigator = nullptr;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FReceiverCurse
{
	GENERATED_BODY()

	virtual ~FReceiverCurse() = default;

	/** Receiver types this curse can be on (R23). */
	virtual bool AllowsType(EReceiverSlot Type) const { return true; }

	/** A weapon projectile hit something (server). */
	virtual void OnProjectileHit(const FCurseHit& Hit) const {}
	/** A grenade explosion hit a damage receiver (server). */
	virtual void OnExplosionHit(const FCurseHit& Hit) const {}
	/** The raised shield of Owner stopped a hit (server). */
	virtual void OnShieldBlock(AActor& Owner) const {}

	/** Projectiles / grenades stick to the first thing they hit and move with it (R22). */
	virtual bool IsSticky() const { return false; }

	/** Shown in the info panel (R20). */
	virtual FText GetDisplayName() const { return FText::GetEmpty(); }
	virtual FText GetDescription(EReceiverSlot Type) const { return FText::GetEmpty(); }
};

/** Sticky (R22): a weapon projectile sticks into its first hit (no piercing), a grenade sticks to the first thing it
 *  touches - an enemy or a surface - stops bouncing and explodes there when its fuse ends, following what it stuck to. */
USTRUCT(BlueprintType, meta = (DisplayName = "Sticky"))
struct TYPICALSHOOTER_API FStickyCurse : public FReceiverCurse
{
	GENERATED_BODY()

	virtual bool AllowsType(EReceiverSlot Type) const override { return Type != EReceiverSlot::Shield; }
	virtual bool IsSticky() const override { return true; }
	virtual FText GetDisplayName() const override;
	virtual FText GetDescription(EReceiverSlot Type) const override;
};

namespace ReceiverCurse
{
	/** The curse in Curse is sticky. */
	TYPICALSHOOTER_API bool IsSticky(const TInstancedStruct<FReceiverCurse>& Curse);
}

/** Knockback (R21): pushes away whoever the weapon or grenade hits; a shield block pushes enemies around its owner. */
USTRUCT(BlueprintType, meta = (DisplayName = "Knockback"))
struct TYPICALSHOOTER_API FKnockbackCurse : public FReceiverCurse
{
	GENERATED_BODY()

	/** Horizontal speed given to the pushed, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Curse", meta = (ClampMin = 0, Units = "cm/s"))
	float Speed = 900.f;

	/** Upward speed added so the pushed leave the ground, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Curse", meta = (ClampMin = 0, Units = "cm/s"))
	float Lift = 250.f;

	/** A shield block pushes pawns within this radius around the owner, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Curse", meta = (ClampMin = 0, Units = "cm"))
	float ShieldRadius = 400.f;

	virtual void OnProjectileHit(const FCurseHit& Hit) const override;
	virtual void OnExplosionHit(const FCurseHit& Hit) const override;
	virtual void OnShieldBlock(AActor& Owner) const override;
	virtual FText GetDisplayName() const override;
	virtual FText GetDescription(EReceiverSlot Type) const override;

	/** Pushes Target along Direction (characters are launched; simulating bodies get an impulse). */
	void Push(AActor& Target, const FVector& Direction) const;
};
