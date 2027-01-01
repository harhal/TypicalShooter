// Projectile of a shot: flies along its spawn forward, damages receivers it hits and can pierce them,
// losing a share of its damage on every hit; expires after a travel distance.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Curses/CurseBehavior.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotEvent.h"
#include "Shooting/ShotExplosion.h"
#include "ShotProjectile.generated.h"

class UShotProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/** Everything a projectile needs from the attack that fired it. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FProjectileShotParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	FShotDamage Damage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot", meta = (ClampMin = 1, Units = "cm/s"))
	float Speed = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	float GravityScale = 0.f;

	/** Path length after which the projectile is destroyed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot", meta = (ClampMin = 0, Units = "cm"))
	float MaxTravelDistance = 0.f;

	/** Share of the remaining damage a piercing shot (Damage.Trait.Piercing) loses on every hit; 1 = stops at the first one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot", meta = (ClampMin = 0, ClampMax = 1))
	float DamageLossPerHit = 1.f;

	/** Given to everybody it hits, in the direction it flies. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	FHitPush Push;

	/** Every hit explodes; a grenade does when its fuse ends (ItemUpgrades R4, R11). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	FShotExplosion Explosion;

	/** Seconds from the shot to the explosion of a grenade; other projectiles have no fuse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot", meta = (ClampMin = 0, Units = "s"))
	float FuseTime = 0.f;

	/** Curse of the weapon that fired the shot; empty = none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot", meta = (ExcludeBaseStruct))
	TInstancedStruct<FCurseBehavior> Curse;

	/** Never hit by this shot: a shot that starts at somebody flies away from them (ItemUpgrades R43). */
	UPROPERTY(BlueprintReadWrite, Category = "Shot")
	TObjectPtr<AActor> Ignored;

	/** The crit rolled at the shot (already in Damage); shown on the shooter's hit marker (enemy tactics R26). */
	UPROPERTY(BlueprintReadWrite, Category = "Shot")
	bool bCrit = false;
};

UCLASS()
class TYPICALSHOOTER_API AShotProjectile : public AActor
{
	GENERATED_BODY()

public:
	AShotProjectile();

	/** Seconds a projectile stuck by the sticky curse stays before it is removed (R22). */
	UPROPERTY(EditDefaultsOnly, Category = "Shot", meta = (ClampMin = 0, Units = "s"))
	float StuckLifetime = 0.f;

	/** Spawns a projectile flying along SpawnTransform's forward axis. Call on the server. */
	static AShotProjectile* SpawnShot(UWorld* World, TSubclassOf<AShotProjectile> Class, const FTransform& SpawnTransform,
		const FProjectileShotParams& Params, AActor* Owner = nullptr, APawn* Instigator = nullptr);

	/** Called on every blocking hit: applies damage and explodes (server), loses a share of the damage. True = keep flying through. */
	virtual bool HandleShotHit(const FHitResult& Hit);

	/** Server. Of one hit: the hit itself after its damage, a kill, the explosion, its kills; only then the shot loses its share. */
	FShotEventDelegate& GetEventDelegate() { return EventDelegate; }

	const FProjectileShotParams& GetShot() const { return Params; }
	const FShotDamage& GetRemainingDamage() const { return Params.Damage; }
	float GetTraveledDistance() const { return TraveledDistance; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PostNetReceiveVelocity(const FVector& NewVelocity) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Gives the movement the shot's speed and gravity (every machine). */
	virtual void ApplyParams();

	/** The movement came to an end at Hit. */
	UFUNCTION()
	virtual void OnStopped(const FHitResult& Hit);

	/** Attached to Parent, moves with it from now on and hits nothing. */
	void AttachTo(USceneComponent& Parent);

	/** Explodes here with the weapon's curse, if the shot can (server). Normal and Target are of the hit that set it off. */
	void ExplodeAt(const FVector& Center, const FVector& Normal = FVector::ZeroVector, AActor* Target = nullptr);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UShotProjectileMovementComponent> Movement;

	/** Server-side shot; remaining damage lives in Params.Damage. */
	UPROPERTY()
	FProjectileShotParams Params;

private:
	/** The weak spot of the hit actor on the shot's path through it, or null for the body. */
	class UEnemyWeakSpotComponent* FindWeakSpot(const FHitResult& Hit) const;

	void DealHit(const FHitResult& Hit);
	/** Of the shot as it flies now. */
	FShotEvent MakeEvent(EShotEvent Kind, const FVector& Location) const;
	void TellHit(const FHitResult& Hit, AActor* Target) const;
	void TellKill(AActor& Killed, const FVector& Direction, float Damage) const;
	void Expire();

	UFUNCTION()
	void OnRep_Flight();

	/** Flight parameters replicated once, so clients simulate the same trajectory (x = speed, y = gravity scale). */
	UPROPERTY(ReplicatedUsing = OnRep_Flight)
	FVector2D Flight = FVector2D::ZeroVector;

	UFUNCTION()
	void OnRep_Ignored() { ApplyIgnored(); }
	void ApplyIgnored() const;

	/** Params.Ignored for the clients, who fly the same shot. */
	UPROPERTY(ReplicatedUsing = OnRep_Ignored)
	TObjectPtr<AActor> IgnoredActor;

	FVector LastLocation = FVector::ZeroVector;
	float TraveledDistance = 0.f;
	/** Somebody who takes damage. */
	bool bHitTarget = false;
	FShotEventDelegate EventDelegate;
};
