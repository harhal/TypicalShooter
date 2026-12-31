// A weak spot of an enemy (enemy tactics R23): a sphere on a bone, socket or the capsule with a kind and a damage
// multiplier. It has no collision of its own: a projectile that hits the enemy checks which zones its straight path
// crosses (FindHit), so the capsule hit and the zone are one hit (R24). A contrasting marker cube shows it on the grey
// box; a hit (NotifyHit, server) lets the owner react (R25) and, on every machine, flashes the marker, throws sparks,
// plays HitSound and fires the hit event (R26).

#pragma once

#include "Components/SphereComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpots.h"
#include "UI/Style/HudStyleSettings.h"
#include "EnemyWeakSpotComponent.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class USoundBase;
class UEnemyWeakSpotComponent;

DECLARE_MULTICAST_DELEGATE_TwoParams(FEnemyWeakSpotHitNative, const UEnemyWeakSpotComponent& /*Spot*/, const FVector& /*Location*/);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEnemyWeakSpotHitDynamic, UEnemyWeakSpotComponent*, Spot, FVector, Location);

UCLASS(ClassGroup = (Enemies), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyWeakSpotComponent : public USphereComponent
{
	GENERATED_BODY()

public:
	UEnemyWeakSpotComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weak Spot")
	EEnemyWeakSpotKind Kind = EEnemyWeakSpotKind::Head;

	/** Damage multiplier; 0 = the kind's own (UEnemyWeakSpotSettings). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weak Spot", meta = (ClampMin = "0"))
	float DamageMultiplier = 0.f;

	/** Nothing in the world shows the zone or a hit on it (no marker, flash or sparks): only the shooter's crosshair
	 *  reacts. For bodies whose head is plain to see. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weak Spot|Look")
	bool bCrosshairOnly = false;

	/** The zone moves with this bone of the owner's body; its place is still set relative to the capsule, on the
	 *  reference pose. None: it stays on the capsule. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weak Spot")
	FName BodyBone;

	/** Marker colour (HUD palette); its size and glow are UEnemyWeakSpotSettings. */
	UPROPERTY(EditAnywhere, Category = "Weak Spot|Look")
	EHudColor MarkerColor = EHudColor::Interactive;

	/** Played at the hit on every machine; empty for now (sound comes later). */
	UPROPERTY(EditAnywhere, Category = "Weak Spot|Look")
	TObjectPtr<USoundBase> HitSound;

	/** Fires on every machine when this zone takes a hit (BP: sounds, effects). */
	UPROPERTY(BlueprintAssignable, Category = "Weak Spot")
	FEnemyWeakSpotHitDynamic OnHit;

	FEnemyWeakSpotHitNative& GetHitDelegate() { return HitNative; }

	UFUNCTION(BlueprintPure, Category = "Weak Spot")
	float GetMultiplier() const;

	UFUNCTION(BlueprintPure, Category = "Weak Spot")
	bool IsFlashing() const;

	UStaticMeshComponent* GetMarker() const { return Marker; }

	/** Server: a shot hit this zone at Location; the owner reacts, every machine shows it. */
	void NotifyHit(const FVector& Location);

	/** The zone of Actor that a shot flying from Start along Direction (radius ShotRadius) crosses with the highest
	 *  multiplier, or null for the body. A zone attached to a body part (UEnemyBodyPartComponent) counts exactly when the shot
	 *  hit that part: HitPart. */
	static UEnemyWeakSpotComponent* FindHit(const AActor& Actor, const FVector& Start, const FVector& Direction, float ShotRadius,
		const UPrimitiveComponent* HitPart = nullptr);

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastShowHit(FVector_NetQuantize Location);

	void BuildMarker();
	void ApplyMarkerColor(bool bFlash) const;

	FEnemyWeakSpotHitNative HitNative;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Marker;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MarkerMaterial;

	double FlashUntil = -1.0;
};
